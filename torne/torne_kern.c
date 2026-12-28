// SPDX-License-Identifier: GPL-2.0-only
/*
 * torne_kern.c - Linux driver for the Sony CECH-ZD1 J ("torne", PS3 terrestrial tuner)
 *
 * The device appears as /dev/tornevideoN and speaks the same ioctl and read() interface as px4_drv's
 * /dev/px4video* (ptx_chrdev.c is taken from px4_drv, Copyright (c) 2018-2021 nns779), so recisdb, recpt1 and
 * Mirakurun use it like a PLEX tuner. The chip handling is in torne_bridge.c / torne_dib.c (user-space tested).
 *
 * ISDB-T (terrestrial) only. The tuner's card slot is left out of this copy: 1seg is not scrambled and needs no card.
 *
 * Modified 2026-12-28 by yasoteien for the Pomera DM250; see README.md.
 */
#include "print_format.h"

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mm.h>
#include <linux/slab.h>
#include <linux/usb.h>
#include <linux/delay.h>
#include <linux/kref.h>
#include <linux/atomic.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/spinlock.h>
#include <linux/mutex.h>
#include <linux/workqueue.h>
#include <linux/jiffies.h>

#include "ptx_chrdev.h"
#include "torne_core.h"
#include "torne_dib.h"

#define TORNE_MAX_DEVICE 16
#define TORNE_LED_PIN 1 /* DiB8096 GPIO wired to the front LED: low or input = green, high = red */

#define TORNE_URB_NUM 8
#define TORNE_URB_UNIT 1536 /* whole 192-byte units and whole 512-byte USB packets */
#define TORNE_URB_UNITS 32
#define TORNE_URB_SIZE (TORNE_URB_UNIT * TORNE_URB_UNITS)
#define TORNE_GAP_MAX_US 20000
#define TORNE_RETRY_US 10000 /* pause after a transfer that failed */
#define TORNE_STREAM_EP 0x81
#define TORNE_RINGBUF_PACKETS 4096

static int log_level = TORNE_LOG_ERR;
module_param(log_level, int, 0644);
MODULE_PARM_DESC(log_level, "driver core log level (0 error, 1 info, 2 debug)");

/*
 * The host controller of the RK3128 (dwc2) keeps asking a bulk endpoint that has nothing to send, over and over, and
 * the isochronous transfers of a USB audio interface on the same bus then come too late. So only one small transfer is
 * kept in flight, and it is asked for again after a pause, when about the next 6 KB have arrived (the stream is 17-18
 * Mbit/s). urb_num=8 urb_packets=32 gap_us=0 is what the driver did originally.
 */
static unsigned int urb_num = 1;
module_param(urb_num, uint, 0644);
MODULE_PARM_DESC(urb_num, "bulk transfers kept in flight (1-8, default 1; used from the next start of the stream)");
static unsigned int urb_packets = 4;
module_param(urb_packets, uint, 0644);
MODULE_PARM_DESC(urb_packets, "size of one transfer in 1536-byte units (1-32, default 4; from the next start)");
static unsigned int gap_us = 2000;
module_param(gap_us, uint, 0644);
MODULE_PARM_DESC(gap_us, "pause in microseconds before a finished transfer is asked for again (0-20000, default 2000; from the next start)");

/*
 * While capturing, if no TS data comes for this many ms (no signal, or tuned to an empty channel), null packets are fed to the
 * reader so that read() returns. The PLEX tuners keep delivering data without a signal; some programs depend on it:
 * BonDriver_LinuxPTX waits for its read thread to fill a whole buffer before it can stop it. 0 turns this off.
 */
static unsigned int idle_fill_ms = 100;
module_param(idle_fill_ms, uint, 0644);
MODULE_PARM_DESC(idle_fill_ms, "feed null TS packets after this many ms without data while capturing (0: off)");

#define TORNE_IDLE_PERIOD_MS 20
#define TORNE_IDLE_PACKETS 64 /* per period: about 4.8 Mbit/s of null packets */

struct torne_urb {
	struct torne_device *dev;
	struct urb *urb;
	u8 *buf;
	dma_addr_t dma;
	struct hrtimer gap; /* submits the URB again after a pause */
};

struct torne_device {
	struct kref kref;
	atomic_t available;
	struct usb_device *udev;
	struct device *dev;
	struct ptx_chrdev_group *chrdev_group;
	struct ptx_chrdev *chrdev;

	struct mutex lock; /* serializes all access to the bridge and the demodulator */
	u8 *ctrl_buf;
	struct torne_bridge bridge;
	struct torne_dib dib;
	bool bridge_up; /* bridge started */
	bool ready;	/* demodulator initialized */

	/* streaming */
	struct torne_urb urbs[TORNE_URB_NUM];
	unsigned int urb_size; /* the parameters, as they were when the stream started */
	unsigned int urb_gap_us;
	bool resume_stream; /* the stream ran when the system went to sleep */
	atomic_t stream_stop;
	spinlock_t stream_lock;
	struct torne_framer *framer;
	u8 *ts_out;
	bool urbs_running;
	struct delayed_work idle_work; /* feeds null packets while no data arrives */
	unsigned long last_data;       /* jiffies of the last real TS data, under stream_lock */
};

static struct ptx_chrdev_context *torne_chrdev_ctx;

/* ---- core callbacks ---- */

static int torne_k_control(void *priv, u8 request_type, u16 value, u16 index, void *buf, u16 len)
{
	struct torne_device *t = priv;
	bool in = request_type & USB_DIR_IN;
	int pipe = in ? usb_rcvctrlpipe(t->udev, 0) : usb_sndctrlpipe(t->udev, 0);
	int ret;

	if (!atomic_read(&t->available))
		return -ENODEV;
	if (len > 64)
		return -EINVAL;
	if (!in)
		memcpy(t->ctrl_buf, buf, len);
	ret = usb_control_msg(t->udev, pipe, 0xbc, request_type, value, index, t->ctrl_buf, len, 1000);
	if (in && ret > 0)
		memcpy(buf, t->ctrl_buf, ret);
	return ret;
}

static int torne_k_bulk(void *priv, u8 endpoint, void *buf, int len, unsigned int timeout_ms)
{
	return -ENOSYS; /* the core does not use bulk transfers outside of streaming */
}

static void torne_k_msleep(void *priv, unsigned int ms)
{
	msleep(ms);
}

static u64 torne_k_now_ms(void *priv)
{
	return ktime_to_ms(ktime_get());
}

static void torne_k_log(void *priv, int level, const char *fmt, ...)
{
	struct torne_device *t = priv;
	struct va_format vaf;
	va_list args;

	va_start(args, fmt);
	vaf.fmt = fmt;
	vaf.va = &args;
	if (level <= TORNE_LOG_ERR)
		dev_err_ratelimited(t->dev, "%pV\n", &vaf);
	else
		dev_info(t->dev, "%pV\n", &vaf);
	va_end(args);
}

static const struct torne_ops torne_kops = {
	.control = torne_k_control,
	.bulk = torne_k_bulk,
	.msleep = torne_k_msleep,
	.now_ms = torne_k_now_ms,
	.log = torne_k_log,
};

/* ---- hardware bring-up ---- */

/* starts the bridge (once). t->lock held */
static int torne_bridge_ensure(struct torne_device *t)
{
	int ret;

	if (t->bridge_up)
		return 0;
	if (!atomic_read(&t->available))
		return -ENODEV;
	ret = usb_set_interface(t->udev, 0, 0);
	if (ret)
		dev_warn(t->dev, "usb_set_interface: %d\n", ret);
	ret = torne_bridge_start(&t->bridge);
	if (ret) {
		dev_err(t->dev, "bridge start failed: %d\n", ret);
		return ret;
	}
	t->bridge_up = true;
	return 0;
}

/* brings the bridge up and initializes the demodulator, once; later calls only wake what slept. t->lock held */
static int torne_hw_up(struct torne_device *t)
{
	int ret;

	if (t->ready)
		return 0;

	dev_dbg(t->dev, "torne_hw_up\n");
	ret = torne_bridge_ensure(t);
	if (ret)
		return ret;
	ret = torne_bridge_reset_demodulator(&t->bridge);
	if (ret) {
		dev_err(t->dev, "demodulator reset failed: %d\n", ret);
		return ret;
	}
	torne_dib_setup(&t->dib, &t->bridge);
	ret = torne_dib_init(&t->dib);
	if (ret) {
		dev_err(t->dev, "demodulator init failed: %d\n", ret);
		return ret;
	}
	t->ready = true;
	return 0;
}

/* ---- stream ---- */

/*
 * The way a transfer comes back: completion -> (timer ->) submit. torne_free_urbs() ends it: it poisons the URB, after
 * which no submit can succeed and no completion runs, and then cancels the timer, which only a completion or the timer
 * itself starts.
 */
static void torne_urb_submit(struct torne_urb *tu)
{
	int ret;

	if (atomic_read(&tu->dev->stream_stop))
		return;
	ret = usb_submit_urb(tu->urb, GFP_ATOMIC);
	switch (ret) {
	case 0:
	case -ENODEV:	    /* unplugged */
	case -ENOENT:
	case -ESHUTDOWN:
	case -EHOSTUNREACH: /* asleep */
	case -EPERM:	    /* poisoned */
		return;
	default:
		dev_err_ratelimited(tu->dev->dev, "usb_submit_urb: %d\n", ret);
		hrtimer_start(&tu->gap, us_to_ktime(TORNE_RETRY_US), HRTIMER_MODE_REL);
	}
}

static enum hrtimer_restart torne_urb_gap(struct hrtimer *timer)
{
	torne_urb_submit(container_of(timer, struct torne_urb, gap));
	return HRTIMER_NORESTART;
}

static void torne_urb_complete(struct urb *urb)
{
	struct torne_urb *tu = urb->context;
	struct torne_device *t = tu->dev;
	unsigned int pause = t->urb_gap_us;

	switch (urb->status) {
	case 0:
		break;
	case -ENOENT:
	case -ECONNRESET:
	case -ESHUTDOWN:
	case -ENODEV:
		return;
	default:
		dev_dbg(t->dev, "stream urb status %d\n", urb->status);
		pause = max_t(unsigned int, pause, TORNE_RETRY_US);
		break;
	}

	if (urb->status == 0 && urb->actual_length > 0) {
		unsigned long flags;
		size_t n;

		spin_lock_irqsave(&t->stream_lock, flags);
		n = torne_framer_feed(t->framer, tu->buf, urb->actual_length, t->ts_out);
		if (n) {
			ptx_chrdev_put_stream(t->chrdev, t->ts_out, n);
			t->last_data = jiffies;
		}
		spin_unlock_irqrestore(&t->stream_lock, flags);
	}

	if (atomic_read(&t->stream_stop))
		return;
	if (pause)
		hrtimer_start(&tu->gap, us_to_ktime(pause), HRTIMER_MODE_REL);
	else
		torne_urb_submit(tu);
}

/* feeds null packets (PID 0x1fff) while the stream is idle; see idle_fill_ms */
static void torne_idle_work(struct work_struct *work)
{
	struct torne_device *t = container_of(to_delayed_work(work), struct torne_device, idle_work);
	unsigned int fill_ms = READ_ONCE(idle_fill_ms);
	unsigned long flags;
	int i;

	if (atomic_read(&t->stream_stop))
		return;

	spin_lock_irqsave(&t->stream_lock, flags);
	if (fill_ms && time_after(jiffies, t->last_data + msecs_to_jiffies(fill_ms))) {
		for (i = 0; i < TORNE_IDLE_PACKETS; i++) {
			u8 *p = t->ts_out + i * TORNE_TS_PACKET_SIZE;

			p[0] = 0x47;
			p[1] = 0x1f;
			p[2] = 0xff;
			p[3] = 0x10;
			memset(p + 4, 0xff, TORNE_TS_PACKET_SIZE - 4);
		}
		ptx_chrdev_put_stream(t->chrdev, t->ts_out, TORNE_IDLE_PACKETS * TORNE_TS_PACKET_SIZE);
	}
	spin_unlock_irqrestore(&t->stream_lock, flags);

	if (!atomic_read(&t->stream_stop))
		schedule_delayed_work(&t->idle_work, msecs_to_jiffies(TORNE_IDLE_PERIOD_MS));
}

static void torne_free_urbs(struct torne_device *t)
{
	int i;

	for (i = 0; i < TORNE_URB_NUM; i++) {
		struct torne_urb *tu = &t->urbs[i];

		if (!tu->urb)
			continue;
		usb_poison_urb(tu->urb);
		hrtimer_cancel(&tu->gap);
		if (tu->buf)
			usb_free_coherent(t->udev, t->urb_size, tu->buf, tu->dma);
		tu->buf = NULL;
		usb_free_urb(tu->urb);
		tu->urb = NULL;
	}
}

static int torne_start_urbs(struct torne_device *t)
{
	int i, ret, num = clamp(READ_ONCE(urb_num), 1u, (unsigned int)TORNE_URB_NUM);

	if (!t->framer) {
		t->framer = kvzalloc(sizeof(*t->framer), GFP_KERNEL);
		t->ts_out = kvmalloc(TORNE_URB_SIZE / TORNE_SOURCE_PACKET_SIZE * TORNE_TS_PACKET_SIZE +
					     TORNE_FRAMER_CAP / TORNE_SOURCE_PACKET_SIZE * TORNE_TS_PACKET_SIZE + 4096,
				     GFP_KERNEL);
		if (!t->framer || !t->ts_out) {
			kvfree(t->framer);
			kvfree(t->ts_out);
			t->framer = NULL;
			t->ts_out = NULL;
			return -ENOMEM;
		}
	}
	torne_framer_reset(t->framer);
	t->urb_size = TORNE_URB_UNIT * clamp(READ_ONCE(urb_packets), 1u, (unsigned int)TORNE_URB_UNITS);
	t->urb_gap_us = min_t(unsigned int, READ_ONCE(gap_us), TORNE_GAP_MAX_US);
	atomic_set(&t->stream_stop, 0);

	for (i = 0; i < num; i++) {
		struct torne_urb *tu = &t->urbs[i];

		tu->dev = t;
		tu->urb = usb_alloc_urb(0, GFP_KERNEL);
		if (!tu->urb) {
			ret = -ENOMEM;
			goto fail;
		}
		hrtimer_setup(&tu->gap, torne_urb_gap, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
		tu->buf = usb_alloc_coherent(t->udev, t->urb_size, GFP_KERNEL, &tu->dma);
		if (!tu->buf) {
			ret = -ENOMEM;
			goto fail;
		}
		usb_fill_bulk_urb(tu->urb, t->udev, usb_rcvbulkpipe(t->udev, TORNE_STREAM_EP & 0x0f), tu->buf, t->urb_size,
				  torne_urb_complete, tu);
		tu->urb->transfer_dma = tu->dma;
		tu->urb->transfer_flags |= URB_NO_TRANSFER_DMA_MAP;
	}
	for (i = 0; i < num; i++) {
		ret = usb_submit_urb(t->urbs[i].urb, GFP_KERNEL);
		if (ret) {
			dev_err(t->dev, "usb_submit_urb: %d\n", ret);
			goto fail;
		}
	}
	t->urbs_running = true;
	t->last_data = jiffies;
	if (idle_fill_ms)
		schedule_delayed_work(&t->idle_work, msecs_to_jiffies(TORNE_IDLE_PERIOD_MS));
	return 0;

fail:
	atomic_set(&t->stream_stop, 1);
	torne_free_urbs(t);
	return ret;
}

static void torne_stop_urbs(struct torne_device *t)
{
	if (!t->urbs_running)
		return;
	atomic_set(&t->stream_stop, 1);
	cancel_delayed_work_sync(&t->idle_work);
	torne_free_urbs(t);
	t->urbs_running = false;
}

/* ---- ptx_chrdev operations ---- */

static void torne_device_release(struct kref *kref);

static struct torne_device *chrdev_to_torne(struct ptx_chrdev *chrdev)
{
	return chrdev->priv;
}

static int torne_chrdev_init(struct ptx_chrdev *chrdev)
{
	chrdev->params.system = PTX_ISDB_T_SYSTEM;
	return 0;
}

static int torne_chrdev_term(struct ptx_chrdev *chrdev)
{
	return 0;
}

static int torne_chrdev_open(struct ptx_chrdev *chrdev)
{
	struct torne_device *t = chrdev_to_torne(chrdev);
	int ret;

	mutex_lock(&t->lock);
	ret = torne_hw_up(t);
	if (!ret)
		ret = torne_dib_set_gpio(&t->dib, TORNE_LED_PIN, true);
	mutex_unlock(&t->lock);
	if (ret)
		return ret;

	kref_get(&t->kref);
	return 0;
}

static int torne_chrdev_release(struct ptx_chrdev *chrdev)
{
	struct torne_device *t = chrdev_to_torne(chrdev);

	mutex_lock(&t->lock);
	if (atomic_read(&t->available) && t->ready) {
		torne_dib_set_gpio(&t->dib, TORNE_LED_PIN, false);
		torne_dib_sleep(&t->dib);
	}
	mutex_unlock(&t->lock);

	kref_put(&t->kref, torne_device_release);
	return 0;
}

/* stops the stream: the URBs, the bridge's stream and the demodulator output. t->lock held */
static void torne_stream_halt(struct torne_device *t)
{
	torne_stop_urbs(t);
	if (atomic_read(&t->available) && t->ready) {
		torne_bridge_stop_stream(&t->bridge);
		torne_dib_set_output(&t->dib, TORNE_OUT_HIGHZ);
	}
}

/* starts the stream, after torne_bridge_prepare_stream. t->lock held */
static int torne_stream_run(struct torne_device *t)
{
	int ret;

	ret = torne_dib_set_output(&t->dib, TORNE_OUT_PARALLEL_GATED);
	if (ret)
		return ret;
	ret = torne_bridge_start_stream(&t->bridge);
	if (ret)
		return ret;
	ret = torne_start_urbs(t);
	if (ret)
		torne_bridge_stop_stream(&t->bridge);
	return ret;
}

static int torne_chrdev_tune(struct ptx_chrdev *chrdev, struct ptx_tune_params *params)
{
	struct torne_device *t = chrdev_to_torne(chrdev);
	bool resume;
	int ret;

	if (params->system != PTX_ISDB_T_SYSTEM)
		return -EINVAL;
	/* the caller adds any offset to the channel (ptx_freq.slot); what the tuner covers, in kHz */
	if (params->freq < 45000 || params->freq > 860000)
		return -EINVAL;

	mutex_lock(&t->lock);
	if (!atomic_read(&t->available) || !t->ready) {
		mutex_unlock(&t->lock);
		return -ENODEV;
	}
	/*
	 * The bridge's stream setup only works from the stopped state. Programs like BonDriver_LinuxPTX change the channel
	 * while the stream is running, so stop it here and start it again after the tune (also when the tune fails, so that
	 * the reader keeps getting data, null packets at least).
	 */
	resume = t->urbs_running;
	if (resume)
		torne_stream_halt(t);
	/* the stream setup runs ahead of the tune, as coax does in its waits */
	ret = torne_bridge_prepare_stream(&t->bridge);
	if (!ret)
		ret = torne_dib_tune(&t->dib, params->freq * 1000u); /* params->freq is in kHz for ISDB-T */
	if (resume) {
		int rret = torne_stream_run(t);

		if (rret) {
			dev_err(t->dev, "cannot resume the stream after the tune: %d\n", rret);
			ptx_chrdev_end_stream(t->chrdev);
			if (!ret)
				ret = rret;
		}
	}
	mutex_unlock(&t->lock);
	if (ret)
		dev_dbg(t->dev, "tune %u kHz failed: %d\n", params->freq, ret);
	return ret;
}

static int torne_chrdev_check_lock(struct ptx_chrdev *chrdev, bool *locked)
{
	struct torne_device *t = chrdev_to_torne(chrdev);
	struct torne_dib_status st;
	int ret;

	mutex_lock(&t->lock);
	if (!atomic_read(&t->available) || !t->ready) {
		mutex_unlock(&t->lock);
		return -ENODEV;
	}
	ret = torne_dib_status(&t->dib, &st);
	mutex_unlock(&t->lock);
	if (ret)
		return ret;
	*locked = st.locked;
	return 0;
}

static int torne_chrdev_start_capture(struct ptx_chrdev *chrdev)
{
	struct torne_device *t = chrdev_to_torne(chrdev);
	int ret;

	mutex_lock(&t->lock);
	if (!atomic_read(&t->available) || !t->ready) {
		ret = -ENODEV;
		goto out;
	}
	ret = torne_stream_run(t);
out:
	mutex_unlock(&t->lock);
	return ret;
}

static int torne_chrdev_stop_capture(struct ptx_chrdev *chrdev)
{
	struct torne_device *t = chrdev_to_torne(chrdev);

	mutex_lock(&t->lock);
	torne_stream_halt(t);
	mutex_unlock(&t->lock);
	return 0;
}

static int torne_chrdev_set_capture(struct ptx_chrdev *chrdev, bool status)
{
	return status ? torne_chrdev_start_capture(chrdev) : torne_chrdev_stop_capture(chrdev);
}

static int torne_chrdev_read_cnr_raw(struct ptx_chrdev *chrdev, u32 *value)
{
	struct torne_device *t = chrdev_to_torne(chrdev);
	struct torne_dib_status st;
	int ret;

	mutex_lock(&t->lock);
	if (!atomic_read(&t->available) || !t->ready) {
		mutex_unlock(&t->lock);
		return -ENODEV;
	}
	ret = torne_dib_status(&t->dib, &st);
	mutex_unlock(&t->lock);
	if (ret)
		return ret;
	*value = st.has_cnr && st.cnr_x100 > 0 ? (u32)st.cnr_x100 : 0; /* 0.01 dB */
	return 0;
}

static int torne_chrdev_read_signal_strength(struct ptx_chrdev *chrdev, u32 *value)
{
	struct torne_device *t = chrdev_to_torne(chrdev);
	struct torne_dib_status st;
	int ret;

	mutex_lock(&t->lock);
	if (!atomic_read(&t->available) || !t->ready) {
		mutex_unlock(&t->lock);
		return -ENODEV;
	}
	ret = torne_dib_status(&t->dib, &st);
	mutex_unlock(&t->lock);
	if (ret)
		return ret;
	*value = st.strength_dbm_x1000 > 0 ? 0 : (u32)(-st.strength_dbm_x1000); /* -dBm * 1000 */
	return 0;
}

static struct ptx_chrdev_operations torne_chrdev_ops = {
	.init = torne_chrdev_init,
	.term = torne_chrdev_term,
	.open = torne_chrdev_open,
	.release = torne_chrdev_release,
	.tune = torne_chrdev_tune,
	.check_lock = torne_chrdev_check_lock,
	.set_stream_id = NULL,
	.set_lnb_voltage = NULL,
	.set_capture = torne_chrdev_set_capture,
	.read_signal_strength = torne_chrdev_read_signal_strength,
	.read_cnr = NULL,
	.read_cnr_raw = torne_chrdev_read_cnr_raw,
};

/* ---- device lifecycle ---- */

/* the last user is gone: the USB device was unplugged (or the driver unbound) and no program has the file open */
static void torne_device_release(struct kref *kref)
{
	struct torne_device *t = container_of(kref, struct torne_device, kref);

	dev_dbg(t->dev, "torne_device_release\n");
	torne_stop_urbs(t);
	kvfree(t->framer);
	kvfree(t->ts_out);
	kfree(t->ctrl_buf);
	usb_put_dev(t->udev);
	put_device(t->dev);
	kfree(t);
}

static int torne_probe(struct usb_interface *intf, const struct usb_device_id *id)
{
	struct device *dev = &intf->dev;
	struct torne_device *t;
	struct ptx_chrdev_config chrdev_config;
	struct ptx_chrdev_group_config group_config;
	struct ptx_chrdev_group *group;
	int ret;

	static const u8 stream_ep[] = { TORNE_STREAM_EP, 0 };

	/* also turns away any other interface */
	if (!usb_check_bulk_endpoints(intf, stream_ep))
		return -ENODEV;

	t = kzalloc(sizeof(*t), GFP_KERNEL);
	if (!t)
		return -ENOMEM;

	get_device(dev);
	kref_init(&t->kref);
	atomic_set(&t->available, 0);
	t->udev = usb_get_dev(interface_to_usbdev(intf));
	t->dev = dev;
	mutex_init(&t->lock);
	spin_lock_init(&t->stream_lock);
	INIT_DELAYED_WORK(&t->idle_work, torne_idle_work);
	t->ctrl_buf = kmalloc(64, GFP_KERNEL);
	if (!t->ctrl_buf) {
		ret = -ENOMEM;
		goto fail_alloc;
	}
	torne_bridge_init(&t->bridge, &torne_kops, t);
	t->bridge.log_level = log_level;

	if (t->udev->speed < USB_SPEED_HIGH)
		dev_warn(dev, "This device is operating as USB 1.1.\n");

	memset(&chrdev_config, 0, sizeof(chrdev_config));
	chrdev_config.system_cap = PTX_ISDB_T_SYSTEM;
	chrdev_config.ops = &torne_chrdev_ops;
	chrdev_config.options = 0;
	chrdev_config.ringbuf_size = 188 * TORNE_RINGBUF_PACKETS;
	chrdev_config.ringbuf_threshold_size = chrdev_config.ringbuf_size / 10;
	chrdev_config.priv = t;

	group_config.owner_kref = &t->kref;
	group_config.owner_kref_release = torne_device_release;
	group_config.reserved = false;
	group_config.minor_base = 0; /* unused */
	group_config.chrdev_num = 1;
	group_config.chrdev_config = &chrdev_config;

	ret = ptx_chrdev_context_add_group(torne_chrdev_ctx, dev, &group_config, &group);
	if (ret)
		goto fail_alloc;

	t->chrdev_group = group;
	t->chrdev = &group->chrdev[0];
	atomic_set(&t->available, 1);

	usb_set_intfdata(intf, t);
	return 0;

fail_alloc:
	kfree(t->ctrl_buf);
	usb_put_dev(t->udev);
	put_device(dev);
	kfree(t);
	return ret;
}

static void torne_disconnect(struct usb_interface *intf)
{
	struct torne_device *t = usb_get_intfdata(intf);

	if (!t)
		return;
	usb_set_intfdata(intf, NULL);

	atomic_set(&t->available, 0);
	mutex_lock(&t->lock);
	torne_stop_urbs(t); /* first: it writes to the buffer of the group */
	mutex_unlock(&t->lock);
	ptx_chrdev_group_destroy(t->chrdev_group);

	/*
	 * A program may still have the file open. Do not wait for it: this runs in the hub's worker, and the other devices
	 * on the bus would wait too. The last close frees the rest.
	 */
	kref_put(&t->kref, torne_device_release);
}

/*
 * System sleep only (the driver does not ask for autosuspend). If the tuner loses its power meanwhile, the USB core
 * unbinds and binds the driver instead of calling resume, as there is no reset_resume; a reader then gets the end of
 * the file.
 */
static int torne_suspend(struct usb_interface *intf, pm_message_t message)
{
	struct torne_device *t = usb_get_intfdata(intf);

	mutex_lock(&t->lock);
	t->resume_stream = t->urbs_running;
	torne_stop_urbs(t);
	mutex_unlock(&t->lock);
	return 0;
}

static int torne_resume(struct usb_interface *intf)
{
	struct torne_device *t = usb_get_intfdata(intf);
	int ret = 0;

	mutex_lock(&t->lock);
	if (t->resume_stream)
		ret = torne_start_urbs(t);
	if (ret)
		ptx_chrdev_end_stream(t->chrdev);
	t->resume_stream = false;
	mutex_unlock(&t->lock);
	if (ret)
		dev_err(t->dev, "cannot resume the stream: %d\n", ret);
	return ret;
}

static const struct usb_device_id torne_ids[] = {
	{ USB_DEVICE(TORNE_USB_VENDOR, TORNE_USB_PRODUCT) },
	{ }
};
MODULE_DEVICE_TABLE(usb, torne_ids);

static struct usb_driver torne_usb_driver = {
	.name = "torne_drv",
	.probe = torne_probe,
	.disconnect = torne_disconnect,
	.suspend = torne_suspend,
	.resume = torne_resume,
	.id_table = torne_ids,
};

static int __init torne_init(void)
{
	int ret;

	ret = ptx_chrdev_context_create("torne", "tornevideo", TORNE_MAX_DEVICE, &torne_chrdev_ctx);
	if (ret) {
		pr_err("ptx_chrdev_context_create failed: %d\n", ret);
		return ret;
	}
	ret = usb_register(&torne_usb_driver);
	if (ret) {
		pr_err("usb_register failed: %d\n", ret);
		ptx_chrdev_context_destroy(torne_chrdev_ctx);
		return ret;
	}
	pr_info("Sony CECH-ZD1 J driver loaded\n");
	return 0;
}

static void __exit torne_exit(void)
{
	usb_deregister(&torne_usb_driver);
	ptx_chrdev_context_destroy(torne_chrdev_ctx);
}

module_init(torne_init);
module_exit(torne_exit);

MODULE_AUTHOR("torne-drv");
MODULE_DESCRIPTION("Driver for the Sony CECH-ZD1 J (PS3 'torne') ISDB-T tuner, px4_drv compatible interface");
MODULE_LICENSE("GPL v2");
