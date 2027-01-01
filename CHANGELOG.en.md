# Changelog

This file follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Versions are those of the meta package `pomera-kernel` (the release date `YYYY.MM.DD`, with `.1` for a second release in the same week). The Japanese CHANGELOG.md is the authoritative one.

**Test release: no warranty, use at your own risk.** Unofficial, with nothing to do with King Jim or with the DM250 Debian 13 image published by ichinomoto at ekesete.net (https://www.ekesete.net/log/?p=9565) ("the image" below). Make a copy of the SD card before installing (see Disclaimer in the README).

## [2027.01.01] - 2027-01-01

How to update: `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). No reboot is needed.

### Changed

- The signing key of the apt repository changed from Ed25519 to RSA 4096. NIST no longer allows new signatures with Ed25519 after 2027.
  - The new public key comes in the package `pomera-archive-keyring` 2027.01.01.1, which the update above installs. After that, only signatures made with the RSA 4096 key are accepted.
  - `pomera-archive-keyring` 2027.01.01, published earlier on the same day, held both the old and the new key. If you already have it, update once more and only the RSA 4096 key remains.
  - For now the repository is also signed with the old Ed25519 key, so that systems not updated yet can still update. **Signing with the Ed25519 key is planned to end on December 31, 2027.**
  - **Please update at least once during 2027.** From January 1, 2028 the repository is planned to be signed with the new key only; without an update before then, the public key has to be registered again (see "If the update stops with a signature error" in the README).
  - To install only the key: `sudo apt update && sudo apt install pomera-archive-keyring`.
- `pomera-kernel-tools` 0.16: installs `pomera-archive-keyring`. Otherwise the same as 0.15.

### Notes

- RSA 4096 is not quantum-resistant. It bridges the time until Debian's apt can verify post-quantum signatures.
- The kernel (`pomera-kernel-7.3.11-wk20261228`) and U-Boot (`dm250.8`) are unchanged.

## [2026.12.30] - 2026-12-30

How to update: `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The change takes effect after a reboot.

### Fixed

- `pomera-kernel-tools` 0.15: fewer dropouts in Bluetooth audio while Wi-Fi is in use. The package adds three lines to the Wi-Fi settings file (`/lib/firmware/brcm/brcmfmac43430-sdio.txt`) that change how Wi-Fi and Bluetooth share the radio. They were suggested in [issue 1 of pomera-dm250-image](https://github.com/yasoteien/pomera-dm250-image/issues/1) and are also used for the same family of chips on the Raspberry Pi.
  - The file is left alone if it already has a line starting with `btc_`. To undo the change, run `sudo /usr/libexec/pomera-kernel/wifi-bt-share remove` and reboot.
- Bluetooth audio now uses the SBC codec only. To use LDAC and others, create an empty file `/etc/wireplumber/wireplumber.conf.d/60-pomera-bluetooth.conf` and reboot.

### Notes

- This helps when the device is close to the DM250. Farther away, dropouts remain.
- Wi-Fi can be slower while Bluetooth audio is playing.
- Measured with a PC acting as the Bluetooth receiver. Not tested with retail earbuds or speakers, or together with a mouse or keyboard.
- The kernel (`pomera-kernel-7.3.11-wk20261228`) and U-Boot (`dm250.8`) are unchanged.

## [2026.12.29] - 2026-12-29

How to update: `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). After a reboot the new version is started once as a test, and is kept if it starts normally.

**This release enables hardware blocks of the RK3128 that were not used so far: video decoding, 2D blitting and display overlays.** Programs that support them can play video and draw with less CPU and GPU load. Existing programs do not become faster by themselves.

### Added

| Block | New features | How programs use it |
|---|---|---|
| VPU | decoding of H.264, MPEG-2 and VP8 video and of JPEG pictures | V4L2 (`/dev/video*`) |
| HEVC decoder | decoding of H.265 video | V4L2 (`/dev/video*`) |
| RGA | copying, scaling, colour conversion and blending of pictures | its own ioctls (`/dev/rga1`, `include/uapi/linux/rk_rga1.h`) |
| VOP | colour temperature and gamma, BT.709 video, correct blending of premultiplied overlays | standard DRM/KMS properties |

- Users in the `video` group can use them without root. The drivers are loaded at boot.
- With GStreamer, `v4l2slh264dec` and `v4l2slh265dec` from `gstreamer1.0-plugins-bad` decode video.

Decoding 1280×720 video with GStreamer (hardware) and with FFmpeg (CPU only). CPU usage is the sum of the four cores, so the maximum is 400%. The same content was encoded as H.264 (3.7 Mbps) and as H.265 (7.3 Mbps) and decoded without showing it on the screen. The start-up time is not included. The speed depends on the content of the video.

| Video | Hardware | CPU only |
|---|---:|---:|
| H.264 | 113 to 115 fps, CPU 28 to 33% | 44 to 45 fps, CPU 381 to 392% |
| H.265 | 218 to 224 fps, CPU 59% | 16 fps, CPU 314 to 316% |

For both videos, every frame was identical to the result of decoding on the CPU.

**The "torne" (Sony CECH-ZD1 J), the terrestrial TV tuner of the PS3, can now receive Japanese TV.**

- When the tuner is plugged in, its driver (`torne_drv`) is loaded and `/dev/tornevideo0` appears. Users in the `video` group can use it.
- It is meant for watching 1seg. A program that supports it is needed. See "TV tuner torne" in the README for the use and the limits.
- The Pomera does not supply 5 V on USB, so a USB hub with its own power supply is needed.
- The way the data is fetched was tuned so that a USB audio interface on the same hub is disturbed less.
- It is [torne_drv](https://github.com/mihalinn/torne_drv) v0.1.3 by mihalinn (GPL-2.0-only) with changes for the DM250. The changes are listed in `torne/README.md`, the copyright notices of the software it is built on in `torne/NOTICE`.

### Fixed

- The picture could be shown some tens of lines too low for a moment, for example when the CPU wrote a large area of memory at once. The display controller now reads the memory with a higher priority.
- Linux kernel bugs in the drivers that are now enabled: out-of-bounds memory accesses in the kernel triggered by what a program asks for, wrong pictures in some H.265 videos, a failure to return from hibernation, and others.

### Changed

- The contiguous memory (CMA) for video and display is now 96 MB instead of 64 MB. It is used as normal memory while it is free.
- `pomera-kernel-tools` is now `0.14`.
  - New udev rules open `/dev/rga1` and `/dev/tornevideo0` to users in the `video` group.
  - The Japanese messages of `pomera-kernel status` and others use a new word for the test boot.
  - Comments in the scripts were tidied up (no change in what they do).
- Patches 0044 to 0058 were added. For the changes to the device tree see `dts/mk_hwaccel.sh`.

### Effects

- The idle current of a development build of this version did not differ from the previous version (on battery at the login screen: 410.6 mA on average for the previous version, 411.5 mA for the development build, measured once each).
- Copying memory with the CPU and jobs of the RGA are about 3% slower because of the higher priority of the display.

### Not changed

- The Linux version (`7.3.11`), the patches 0001 to 0043, the voltages and frequencies of the CPU and the GPU, and U-Boot (`dm250.8`) are the same as in the previous version.

### Known issues

- Web browsers do not use the video decoders. With Firefox, more than 80% of the frames of a 480p YouTube video were dropped.
- The card slot of the torne is not supported. Full-segment broadcasts are scrambled and cannot be watched with this driver alone.
- Once during development, a torne and a USB audio interface (UR22C) on the same hub stopped responding at the same time. The cause is being investigated.
- The RGA only works on pictures in contiguous memory, and scales down to 1/2 at most in one step.
- The USB audio interface Steinberg UR22C sometimes stops responding. This also happens with previous versions, and the cause is not known yet. Suspending and resuming the DM250 once brought it back.
- We are still checking whether the voltage fix of 2026.12.25 has solved the rare freezes. When you update from 2026.12.23 or earlier, the DM250 may freeze during the update. If the screen does not change for more than 10 minutes and the keys do not respond, force the power off and on again. Then run `sudo dpkg --configure -a`, run `sudo apt upgrade` again, and reboot.

## [2026.12.25] - 2026-12-25

How to update: `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). After a reboot the new version is started once as a test, and is kept if it starts normally.

**The CPU ran at lower voltages than the stock settings of the DM250. This release fixes that. It is a strong candidate for the cause of the rare freezes, and we recommend the update to everyone.** The freezes are hard to reproduce, so neither the cause nor the fix is confirmed yet.

### Fixed

- CPU voltage: now the stock setting plus 0.05 V (216 to 816 MHz).
- GPU: the maximum is now 400 MHz instead of 480 MHz, which was above the limit in the RK3128 datasheet (400 MHz).
- The supply shared with the memory (`vdd_logic`) is now 1.050 V instead of 0.975 V when the GPU runs at 200 MHz. The stock settings ask for at least 1.000 V for the memory.
- There is now a wait between raising the voltage and raising the frequency (`regulator-ramp-delay`). It was not set before.

![Pomera DM250: CPU frequency and voltage](dts/cpu-voltage-en.png)

| CPU frequency | Stock | Previous versions | This version |
|---:|---:|---:|---:|
| 216 MHz | 1.000 V | 0.950 V | 1.050 V |
| 408 MHz | 1.025 V | 0.950 V | 1.075 V |
| 600 MHz | 1.050 V | 0.950 V | 1.100 V |
| 696 MHz | 1.075 V | 0.975 V | 1.125 V |
| 816 MHz | 1.100 V | 1.075 V | 1.150 V |
| 1008 MHz | none | 1.200 V | 1.200 V |
| 1200 MHz | none | 1.325 V | 1.325 V |

### Background

On 25 December 2026 a DM250 froze while installing a package, and we could record the kernel error (Oops) just before the freeze. It looks as if the CPU ran an instruction that differs from the one in memory. We then checked the CPU voltage settings and found that they were lower than the stock ones.

#### Cause

The CPU voltage was up to 0.1 V below the stock setting, for two reasons.

1. We used the default settings for the RK3128 in the Linux kernel (`rk3128.dtsi`) as they are. They are meant for RK3128 devices in general, not for the DM250. The 480 MHz step of the GPU came from the same file.
2. The system started without problems, so we did not compare the values with the stock settings of the DM250 or with the RK3128 datasheet.

#### What the new values are based on

- The CPU voltages follow the settings of the manufacturer, King Jim. The update files that King Jim publishes for the DM250 contain a device tree (hardware settings), and the table of CPU frequencies and voltages can be read from it. Versions 1.1.0.0, 1.2.0.0, 1.3.0.0 and 1.4.0.0 all have the same values.
- We added 0.05 V because Debian loads the CPU more heavily than the stock system. Even if the voltage drops a little when the load changes, it should stay above the stock value.
- 1008 MHz and 1200 MHz do not exist in the stock settings and are unchanged. The datasheet gives 1.2 GHz as the maximum CPU frequency. The frequency at the time of the freeze was not recorded, so these two may still be the cause.
- The GPU limit follows the datasheet. The stock limit is also 400 MHz.

The change is in `dts/mk_voltage.sh`.

### Effects

- The CPU uses slightly more power between 216 and 816 MHz, and so does the GPU at 200 MHz. We have not measured the effect on battery life.
- Software that uses the GPU heavily may draw a little more slowly. We saw no clear change in the Pomera version of chapter 6 of our game.

### Not changed

- Linux (7.3.11), the patches, U-Boot (`dm250.8`) and `pomera-kernel-tools` (`0.13`) are the same as in the previous version.

### Known issues

- When you update from 2026.12.23 or earlier, the DM250 may freeze during the update. If the screen does not change for more than 10 minutes and the keys do not respond, force the power off and on again. Then run `sudo dpkg --configure -a`, run `sudo apt upgrade` again, and reboot.
- If it still freezes after this update, please let us know in the GitHub Issues.

## [2026.12.23] - 2026-12-23

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 7.3 from 7.3.10 to 7.3.11 (`pomera-kernel-7.3.11-wk20261223`). Includes fixes to networking (TCP, IPv4, IPv6 and netfilter), Bluetooth (connection handling), I2C (rk3x), overlayfs and GPIO.
- The DM250 patches 0006 and 0030 (watchdog) were updated for the dw_wdt changes in Linux 7.3.11. Their behavior is unchanged.
- The fix for data read from the SD card being corrupted (patches 0040 to 0043), added in 2026.12.22, is included in this release too.
- The other patches, U-Boot (`dm250.8`) and `pomera-kernel-tools` (0.13) are the same as before.
- Linux 7.3 is now a longterm (LTS) series on kernel.org, with a projected EOL of October 2028.

### Known Issues

- When upgrading from 2026.12.20 or earlier, the DM250 may stop responding while the kernel package is being unpacked. If the screen does not change for more than 10 minutes and the keyboard does not respond, force a power-off, power it on again, run `sudo dpkg --configure -a`, run `sudo apt upgrade` again, and then reboot. The cause has not been identified, so we are watching for a recurrence on 2026.12.22 and later.

## [2026.12.22] - 2026-12-22

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

**This release fixes a bug in the Linux kernel that can silently corrupt data read from the SD card. All users should upgrade.**

### Fixed

- Reading about 2 MB or more from the SD card in one request could be taken for a timeout while it was still running, and the retry could then leave corrupted data in memory. No error was shown or logged, and once it had happened, later reads could be corrupted too. This was reproduced on a DM250 with 2026.12.20 (Linux 7.3.10); the code involved is also in earlier releases. The original data on the card is not damaged, but a program that uses the corrupted data may stop, or may save it to another file.
  - The cause is in the Linux kernel itself, not in the DM250 patches: the SD card driver (`dw_mmc`) sets its read timeout without considering how much data is being transferred. We confirmed on a DM250 that the result changes with and without the fix.
  - After an aborted transfer, requests left in the DMA controller (PL330) are not discarded, so the retried data ends up shifted. On the DM250's SoC (RK3128) this combines with the fact that the instruction that clears such requests cannot be used.
  - As of 22 December 2026, the Linux 7.4 source code still contains the same logic (checked by reading the source; not tested on a device).
  - The read timeout now allows for the size of the transfer (patch 0040).
  - Stale requests left in the DMA controller after an aborted transfer are now removed (patch 0041).
  - Shifted data is now detected, and the read is retried instead of handing out wrong data (patch 0042).
- Read and write errors of the SD card are now logged by the kernel (patch 0042). Check with `sudo dmesg | grep "data error"`.
- The wait for the DMA controller to stop had no limit and could have hung the whole system. It now gives up after 0.1 seconds and logs a message (patch 0043).

### Changed

- Linux stays at 7.3.10 (`pomera-kernel-7.3.10-wk20261222`). The other patches, U-Boot (`dm250.8`) and `pomera-kernel-tools` (0.13) are the same as before.

### Known Issues

- The DM250 could stop responding while a lot of data is being written to the SD card, for example while a kernel package is being unpacked. This has been seen three times. It may have happened because the kernel or a program used data corrupted by the bug fixed in this release. With the fixes applied (including development builds), load tests totalling about two and a half hours ran without the device ever becoming unresponsive. It is not yet confirmed that this was the cause, so we will keep running this release in everyday use and watch for a recurrence.
- The problem above can still occur at least until you reboot into this release, including during this upgrade. If an upgrade stalls for more than 10 minutes, or the device stops responding to the keyboard, force a power-off, power it on again, run `sudo dpkg --configure -a`, and then run `sudo apt upgrade` again.

## [2026.12.20] - 2026-12-20

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 7.3 from 7.3.9 to 7.3.10 (`pomera-kernel-7.3.10-wk20261220`). Includes fixes to Bluetooth (hci_serdev, L2CAP, SMP), the SD card (dw_mmc, mmc core), Wi-Fi (brcmfmac), TCP, IPv6 and UDP, ext4 and power management.
- The DM250 patches 0006 and 0030 (watchdog) were updated for the dw_wdt change in Linux 7.3.10. Their behavior is unchanged.
- The other patches, U-Boot (`dm250.8`) and `pomera-kernel-tools` (0.13) are the same as before.

### Known Issues

- When upgrading the DM250 from 7.3.9, the upgrade may hang while the kernel package is being unpacked, because the SD card stops responding. This happened once each on two units. Unpacking normally takes about 2 minutes. If the upgrade stalls for more than 10 minutes, or the device stops responding to the keyboard, force a power-off, power it on again, run `sudo dpkg --configure -a`, and then run `sudo apt upgrade` again. Both units completed the upgrade this way. The cause is under investigation.

## [2026.12.15.1] - 2026-12-15

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). If 2026.12.15 did not move you to 7.3.9 and you are back on 7.3.8, this update tries 7.3.9 again on the next boot.

### Fixed

- `pomera-kernel-tools` 0.13: where the trial boot takes 60 seconds or more, a new kernel that booted fine was not confirmed and the previous one came back. While the confirmation waited for the boot to finish, the confirmation itself kept the boot from finishing. It now confirms once nothing but the confirmation is left in the boot, and waits up to just before the watchdog deadline.
- If this kept you from 7.3.9, upgrading to 0.13 tries 7.3.9 again on the next boot.
- The kernel (`pomera-kernel-7.3.9-wk20261215`) and U-Boot (`dm250.8`) are the same as before.

## [2026.12.15] - 2026-12-15

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 7.3 from 7.3.8 to 7.3.9 (`pomera-kernel-7.3.9-wk20261215`). Includes fixes to USB (dwc2), Bluetooth (RFCOMM, SMP, hci_sync), TCP, IPv6 and netfilter, ext4, memory management and io_uring.
- `pomera-kernel-tools` 0.12: the source line in the bundled `copyright` file now points to Linux 7.3. It works the same as 0.11.
- The DM250 patches (0001 to 0039) and U-Boot (`dm250.8`) are the same as before.

## [2026.12.12.1] - 2026-12-12

Upgrade with `sudo apt update && sudo apt upgrade`. Coming from 2026.12.12, the kernel is the same, so there is no trial boot.

### Fixed

- `pomera-kernel-tools` 0.11: on the SD images we distribute (2026.11.23 to 2026.12.12), pressing the Muhenkan key alone typed nothing. The key mapping (`/etc/keyd/pomera.conf`) is rewritten so that Muhenkan alone types Muhenkan, and Muhenkan with other keys still gives PageUp, Home and so on. If you have changed that setting yourself, it is left alone.
- The kernel (`pomera-kernel-7.3.8-wk20261211`) and U-Boot (`dm250.8`) are the same as before.

## [2026.12.12] - 2026-12-12

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy. If it does not boot properly, it goes back to the previous release (6.18) by itself.

### Changed

- Follow **Linux 7.3** instead of Linux 6.18 LTS (`pomera-kernel-7.3.8-wk20261211`). Greg Kroah-Hartman has said 7.3 is planned to be the next LTS. kernel.org has not marked it longterm yet, but we move without waiting. Alpine Linux 3.25 and Ubuntu 26.10 also use 7.3.
- The DM250 patches are ported to 7.3 (0001 to 0039). 0038 (keep the LVDS panel reference) and 0039 (move the RK818 forced power-off work to the 7.3 workqueue) are new for 7.3. 0004, 0007, 0016 and 0019 were adjusted to upstream changes in 7.3.
- `pomera-kernel-tools` 0.10 (handles 7.3 version names). U-Boot (`dm250.8`) is the same as before.
- This release ends the maintenance of the 6.18 series. The last 6.18 release is 2026.12.08 (6.18.67).

## [2026.12.08] - 2026-12-08

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 6.18 LTS from 6.18.66 to 6.18.67 (`pomera-kernel-6.18.67-wk20261207`), including fixes to futex, Bluetooth (L2CAP, SMP, MGMT, hci_core, hci_sync), the GPU (the DRM scheduler used by lima), TCP, IPv6, ext4 and ALSA (e.g. CVE-2026-98788, CVE-2026-143770, CVE-2026-143661).
- The DM250 patches (0001 to 0037), U-Boot (`dm250.8`) and `pomera-kernel-tools` (0.9) are the same as in the previous release.

## [2026.12.01] - 2026-12-01

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 6.18 LTS from 6.18.65 to 6.18.66 (`pomera-kernel-6.18.66-wk20261201`), including fixes to the DMA allocation of display buffers (DRM buffers used by X and others), TCP, IPv4, IPv6, netfilter, Bluetooth (hci_core, hci_sync, L2CAP), Wi-Fi (mac80211, cfg80211) and USB audio (e.g. CVE-2026-139461; CVE-2026-139617 matters only when using FUSE, and CVE-2026-139234 only with exFAT media).
- The DM250 patches (0001 to 0037), U-Boot (`dm250.8`) and `pomera-kernel-tools` (0.9) are the same as in the previous release.

## [2026.11.24.1] - 2026-11-24

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 6.18 LTS from 6.18.64 to 6.18.65 (`pomera-kernel-6.18.65-wk20261124b`), including fixes to IPv4 fragment reassembly, mm, Bluetooth, Wi-Fi (mac80211, cfg80211), USB audio (UAC2 mixers) and ARM (e.g. CVE-2026-99709).
- Power-off: 6.18.65 moves the RK818 power-off write to the last power-off step. The kernel follows that and also keeps the write in the earlier step that has switched the DM250 off so far (DM250 patch 0037).
- `pomera-kernel-tools` 0.9: a way to install it while building an SD image (`pomera-kernel image-init`). On the device it works as 0.8.
- The user and host names of the kernel build are fixed (`/proc/version` shows `pomera@kbuild`).
- U-Boot (`dm250.8`) is the same as in the previous release.

## [2026.11.18] - 2026-11-18

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 6.18 LTS from 6.18.63 to 6.18.64 (`pomera-kernel-6.18.64-wk20261118`), including fixes to 32-bit mm (truncation beyond 4 GiB, an overflow in writeback), FAT, IPv6, Bluetooth L2CAP and Wi-Fi (cfg80211, mac80211, brcmfmac) (e.g. CVE-2026-99272, CVE-2026-99275, which matter only when mounting SMB shares).
- New DM250 patches 0025 to 0036: findings of a review by Claude Mythos, a model for security work, checked on the device and fixed (see Added and Fixed below).
- The README now has "Charging a nearly empty battery" (a known issue).
- U-Boot (`dm250.8`) and `pomera-kernel-tools` (0.8) are the same as in the previous release.

### Added

- Charging pauses while the battery is hot (about 55 C or more) and goes on by itself when it cools, using the battery's temperature sensor (shown as not charging, overheat).
- With the battery nearly empty (on battery below about 3.55 V, or below 3.7 V after it once fell below 3.5 V, or while below 3.5 V), the Pomera does not sleep when the lid is closed, so that it does not run the battery flat while asleep and the normal shutdown on an empty battery can run. Hibernation still works.

### Fixed

- The system could be reset by the watchdog while writing the hibernation image, losing it (on a boot where the watchdog runs, such as the boot after trying a new kernel).
- After the battery recovered and the forced power-off was cancelled, the battery was no longer watched.
- A key held at the moment a keyboard read failed could stay pressed and repeat.
- With a debug setting (`debug_key_state`) on, typed keys went to the kernel log (off by default; the setting is removed).
- If the charger driver failed partway through starting, the USB input limit was left at 2 A, also on a PC's USB port.
- Unbinding the charger driver (root only) could use freed memory.
- A battery node with a charge voltage below 4.2 V was still charged at 4.2 V (the DM250 uses 4.2 V, so no effect). Checks for abnormal calibration and test values were added.

## [2026.11.13] - 2026-11-13

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 6.18 LTS from 6.18.62 to 6.18.63 (`pomera-kernel-6.18.63-wk20261113`), including fixes to ARM cacheinfo, ext4 and FAT, TCP and IPv6, and Bluetooth L2CAP (e.g. CVE-2026-99288).
- `pomera-kernel-tools` is now 0.8.
- The README now says what this follows (kernel.org Linux 6.18 LTS; not the image's kernel nor Debian 13's 6.12 kernel) and explains why the 5 V USB output (`vbus_ctl` in the image's 20261113 release) is not included.
- The DM250 patches (0001 to 0024) and U-Boot (`dm250.8`) are the same as in the previous release.

### Fixed

- A device plugged into a USB hub later (a mouse, USB Ethernet, a phone, an audio interface, etc.) was sometimes not recognized: when nothing is connected, the hub goes into power saving and the DM250's USB cannot wake it. `pomera-kernel-tools` 0.8 keeps hubs out of power saving (while a hub is connected, interrupts increase a little to watch the devices behind it; the hub is powered from outside, so the effect on the battery should be small).

## [2026.11.07] - 2026-11-07

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`). The next boot tries the new kernel once and confirms it if healthy.

### Changed

- Follow Linux 6.18 LTS from 6.18.60 to 6.18.62 (`pomera-kernel-6.18.62-wk20261107`), including fixes to SD card (dw_mmc) DMA stopping, Bluetooth, ext4 and FAT, TCP and IPv6 (e.g. CVE-2026-99270, CVE-2026-99076).
- The DM250 patches (0001 to 0024), U-Boot (`dm250.8`) and `pomera-kernel-tools` (0.7) are the same as in the previous release.

## [2026.11.04.3] - 2026-11-04

First release.

Upgrade with `sudo apt update && sudo apt upgrade` (with `apt-get`, use `dist-upgrade` or `full-upgrade`; `apt-get upgrade` does not install the new kernel).

### Added

- Kernel built from Linux 6.18.60 (LTS) with the DM250 patches 0001 to 0024 (`pomera-kernel-6.18.60-5jm`).
- Display (RK3128 LVDS), keyboard, charging (RK818), USB charger detection, suspend and hibernation.
- Trial boot tool (`pomera-kernel`): the next boot after installation tries the kernel once and confirms it if healthy; if it does not come up, the watchdog brings back the previous kernel within about 5 minutes. `rollback` returns to the previous set (kernel and U-Boot).
- U-Boot on the SD card (`dm250.8`, mainline U-Boot v2026.07 with patches), written together with the kernel: written at confirmation and taken back by `rollback`.
  - A Pomeranian on the boot screen; a 3-second countdown.
  - The kernel and device tree are written alternately to two places (slot A and B), and a small table (at 26 and 27 MiB) selects which one boots, so a power cut while writing leaves the previous set or the new one. The image's kernel (at 12 and 24 MiB) is not changed.
  - Four copies of U-Boot; the first one is written last. If the first one is broken, the Pomera starts from the second (tested).
  - The `emmc` command (stop the countdown with a key and type it) starts the built-in (eMMC) firmware.
  - Resumes from a hibernation image when there is one (adds `resume=`).
- Script that unloads and reloads the Wi-Fi and Bluetooth modules around hibernation.
- Setting that keeps the current and the previous version when `apt autoremove` removes old ones.
- Device tree with the panel size corrected to 7.0 inches (154 × 86 mm).

### Fixed

Compared with the image's kernel and U-Boot:

- The Pomera hangs under load on the SD card and Wi-Fi at the same time (power management of the PL330 DMA).
- On a PD hub it shows "charging" while the battery discharges (USB charger detection and RK818 charge settings).
- The charge LED does not light.
- The RTC alarm interrupt does not arrive (wiring of the RK818 interrupt).
- U-Boot: the boot logo is split by black horizontal bands.
- U-Boot: the LVDS format (jeida-24 to jeida-18) and the backlight PWM polarity in its device tree.
