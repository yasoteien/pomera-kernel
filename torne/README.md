# torne_drv for the Pomera DM250

Driver for the Sony CECH-ZD1 J ("torne", the USB terrestrial TV tuner of the PS3), USB ID `054c:04b2`.

- Origin: [mihalinn/torne_drv](https://github.com/mihalinn/torne_drv) v0.1.3 (`driver/`), GPL-2.0-only. It builds on [coax](https://github.com/Till0196/coax) (Till0196), the DiBcom drivers of the Linux kernel and [px4_drv](https://github.com/tsukumijima/px4_drv) (nns779, tsukumijima and others). See `NOTICE` and `LICENSE`.
- `torne_fw_gen.h` and `torne_dib_tables_gen.h` are generated files, unchanged. The programs that make them are in `tools/gen` of torne_drv.
- This copy is not supported by the authors of torne_drv. Please do not report problems of this copy to them.

## Building

`pomera-kernel` ships the module built from these files as `kernel/drivers/media/usb/torne/torne_drv.ko`. To build it, build the kernel first (`scripts/stable.sh`), then:

```sh
make -C <kernel build directory> M=$PWD ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- modules
```

## Changes to torne_drv v0.1.3 (2026-12-28, yasoteien)

For the DM250:

- 32-bit ARM: three 64-bit divisions go through the kernel's helpers.
- Sharing the USB bus with an audio interface: one transfer of 6 KB is kept in flight, with a pause of 2 ms before it is asked for again (module parameters `urb_num`, `urb_packets`, `gap_us`). With the original eight transfers of 48 KB, a USB audio interface on the same hub fell silent while the tuner was receiving.
- The card slot (`/dev/tornecardN`) is left out.

Fixes:

- Two threads reading the same file at once could make the fill level of the ring buffer wrap around, and later reads could then return kernel memory outside the buffer. Readers now take turns. A read into an invalid buffer could do the same.
- Closing the file after the tuner had been unplugged used memory that was already freed (the character device was a part of the structure that the close frees).
- Unplugging waited until the program closed the file, and held up the USB hub's worker until then.
- An unplugged tuner gets the same device name again when it is plugged in, also while the old file is still open.
- A tuner that stops answering no longer costs one second for each of the hundreds of requests in a sequence.
- Failed transfers are asked for again after a pause of 10 ms, not at once.
- System sleep: the transfers are stopped before the system sleeps. They go on afterwards if the tuner kept its state. On the DM250 the USB core resets the tuner when it wakes up, so a reader gets an error and has to open the file again.
- The endpoint is checked before use, channels outside the range of the tuner are refused early, the loops that wait for the chip have a time limit, and error messages are rate limited.
- A reader no longer sleeps forever when the stream is stopped and started again by another thread, or when it cannot be started again. A `read()` that a signal or system sleep interrupts is restarted.
- The buffers no longer need up to 1 MB of contiguous memory.
