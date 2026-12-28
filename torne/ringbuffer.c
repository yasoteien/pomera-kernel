// SPDX-License-Identifier: GPL-2.0-only
/*
 * Ringbuffer implementation (ringbuffer.c)
 *
 * Copyright (c) 2018-2021 nns779
 * Modified 2026-12-28 by yasoteien for the Pomera DM250; see README.md.
 */

#include "ringbuffer.h"

#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/uaccess.h>

static void ringbuffer_free_nolock(struct ringbuffer *ringbuf);
static void ringbuffer_lock(struct ringbuffer *ringbuf);

int ringbuffer_create(struct ringbuffer **ringbuf)
{
	struct ringbuffer *p;

	p = kzalloc(sizeof(*p), GFP_KERNEL);
	if (!p)
		return -ENOMEM;

	mutex_init(&p->read_lock);
	atomic_set(&p->state, 0);
	atomic_set(&p->rw_count, 0);
	atomic_set(&p->wait_count, 0);
	init_waitqueue_head(&p->wait);
	p->buf = NULL;
	p->size = 0;
	atomic_set(&p->actual_size, 0);
	atomic_set(&p->head, 0);
	atomic_set(&p->tail, 0);

	*ringbuf = p;

	return 0;
}

int ringbuffer_destroy(struct ringbuffer *ringbuf)
{
	ringbuffer_stop(ringbuf);

	ringbuffer_lock(ringbuf);
	ringbuffer_free_nolock(ringbuf);
	kfree(ringbuf);

	return 0;
}

static void ringbuffer_free_nolock(struct ringbuffer *ringbuf)
{
	kvfree(ringbuf->buf);

	ringbuf->buf = NULL;
	ringbuf->size = 0;

	return;
}

static void ringbuffer_reset_nolock(struct ringbuffer *ringbuf)
{
	atomic_set(&ringbuf->actual_size, 0);
	atomic_set(&ringbuf->head, 0);
	atomic_set(&ringbuf->tail, 0);

	return;
}

static void ringbuffer_lock(struct ringbuffer *ringbuf)
{
	atomic_add_return(1, &ringbuf->wait_count);
	wait_event(ringbuf->wait, !atomic_read(&ringbuf->rw_count));

	return;
}

static void ringbuffer_unlock(struct ringbuffer *ringbuf)
{
	if (atomic_sub_return(1, &ringbuf->wait_count))
		wake_up(&ringbuf->wait);

	return;
}

int ringbuffer_alloc(struct ringbuffer *ringbuf, size_t size)
{
	int ret = 0;

	if (size > INT_MAX)
		return -EINVAL;

	if (atomic_read_acquire(&ringbuf->state))
		return -EBUSY;

	ringbuffer_lock(ringbuf);

	if (ringbuf->buf && ringbuf->size != size)
		ringbuffer_free_nolock(ringbuf);

	ringbuf->size = 0;
	ringbuffer_reset_nolock(ringbuf);

	if (!ringbuf->buf) {
		ringbuf->buf = kvmalloc(size, GFP_KERNEL);
		if (!ringbuf->buf)
			ret = -ENOMEM;
		else
			ringbuf->size = size;
	}

	ringbuffer_unlock(ringbuf);

	return ret;
}

int ringbuffer_free(struct ringbuffer *ringbuf)
{
	if (atomic_read_acquire(&ringbuf->state))
		return -EBUSY;

	ringbuffer_lock(ringbuf);
	ringbuffer_reset_nolock(ringbuf);
	ringbuffer_free_nolock(ringbuf);
	ringbuffer_unlock(ringbuf);

	return 0;
}

int ringbuffer_reset(struct ringbuffer *ringbuf)
{
	if (atomic_read_acquire(&ringbuf->state))
		return -EBUSY;

	mutex_lock(&ringbuf->read_lock);
	ringbuffer_lock(ringbuf);
	ringbuffer_reset_nolock(ringbuf);
	ringbuffer_unlock(ringbuf);
	mutex_unlock(&ringbuf->read_lock);

	return 0;
}

int ringbuffer_start(struct ringbuffer *ringbuf)
{
	if (atomic_cmpxchg(&ringbuf->state, 0, 1))
		return -EALREADY;

	return 0;
}

int ringbuffer_stop(struct ringbuffer *ringbuf)
{
	if (!atomic_xchg(&ringbuf->state, 0))
		return -EALREADY;

	return 0;
}

int ringbuffer_ready_read(struct ringbuffer *ringbuf)
{
	if (!atomic_cmpxchg(&ringbuf->state, 1, 2))
		return -EINVAL;

	return 0;
}

/*
 * The head and the fill level are read here and updated after the copy, so two readers (threads that share the file, or
 * a dup()ed descriptor) must not run at once: both would take the same data off the fill level, which would then wrap
 * around and let a read run past the buffer. A copy that faults takes nothing.
 */
int ringbuffer_read_user(struct ringbuffer *ringbuf,
			 void __user *buf, size_t *len)
{
	int ret = 0;
	u8 *p;
	size_t buf_size, actual_size, head, read_size;

	mutex_lock(&ringbuf->read_lock);

	p = ringbuf->buf;
	buf_size = ringbuf->size;
	actual_size = atomic_read_acquire(&ringbuf->actual_size);
	head = atomic_read(&ringbuf->head);

	read_size = (*len <= actual_size) ? *len : actual_size;
	if (likely(read_size)) {
		size_t first = min(read_size, buf_size - head);

		if (copy_to_user(buf, p + head, first) ||
		    copy_to_user(((u8 __user *)buf) + first, p, read_size - first)) {
			read_size = 0;
			ret = -EFAULT;
		} else {
			head += read_size;
			if (head >= buf_size)
				head -= buf_size;

			atomic_set(&ringbuf->head, head);
			atomic_sub_return_release(read_size,
						  &ringbuf->actual_size);
		}
	}

	mutex_unlock(&ringbuf->read_lock);

	*len = read_size;

	return ret;
}

int ringbuffer_write_atomic(struct ringbuffer *ringbuf,
			    const void *buf, size_t *len)
{
	int ret = 0;
	u8 *p;
	size_t buf_size, actual_size, tail, write_size;

	if (unlikely(atomic_read(&ringbuf->state) != 2))
		return -EINVAL;

	atomic_add_return_acquire(1, &ringbuf->rw_count);

	p = ringbuf->buf;
	buf_size = ringbuf->size;
	actual_size = atomic_read_acquire(&ringbuf->actual_size);
	tail = atomic_read(&ringbuf->tail);

	write_size = likely(actual_size + *len <= buf_size) ? *len
							    : (buf_size - actual_size);
	if (likely(write_size)) {
		if (likely(tail + write_size <= buf_size)) {
			memcpy(p + tail, buf, write_size);
			tail = unlikely(tail + write_size == buf_size) ? 0
								       : (tail + write_size);
		} else {
			size_t tmp = buf_size - tail;

			memcpy(p + tail, buf, tmp);
			memcpy(p, ((u8 *)buf) + tmp, write_size - tmp);
			tail = write_size - tmp;
		}

		atomic_xchg(&ringbuf->tail, tail);
		atomic_add_return_release(write_size,
					  &ringbuf->actual_size);
	}

	if (unlikely(!atomic_sub_return(1, &ringbuf->rw_count) &&
	    atomic_read(&ringbuf->wait_count)))
		wake_up(&ringbuf->wait);

	if (unlikely(*len != write_size))
		ret = -EOVERFLOW;

	*len = write_size;

	return ret;
}

bool ringbuffer_is_running(struct ringbuffer *ringbuf)
{
	return !!atomic_read_acquire(&ringbuf->state);
}

bool ringbuffer_is_readable(struct ringbuffer *ringbuf)
{
	return !!atomic_read_acquire(&ringbuf->actual_size);
}
