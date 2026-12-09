# RidgeKey + synatlsmoc for Synaptics `06cb:00d4` on macOS (Hackintosh)

Pure-C `libfprint` (`synatlsmoc` driver from [`vojtapl/libfprint`](https://github.com/vojtapl/libfprint)) ported to macOS x86_64 and integrated with [`labrouss/RidgeKey`](https://github.com/labrouss/RidgeKey) for **Synaptics Tudor Match-In-Sensor (`06cb:00d4`)**.

## Features
- **GUI fingerprint enrollment & management** via `RidgeKey.app`
- **Lock screen unlock** (display on or asleep) via `RidgeKeyAgent.app`
- **Admin authorization dialogs** (`AuthorizationPlugin` `RidgeKey.bundle`)
- **Terminal `sudo` authentication** (`pam_ridgekey.so`)
- **Safe alongside Windows**: `clear_storage` is disabled in `synatlsmoc.c` so whole-store erase cannot wipe Windows Hello prints.

## Prebuilt Release Installation
Download `ridgekey-1.1.1-synatlsmoc-06cb-00d4-macos-x86_64.tar.gz` from [Releases](../../releases), extract it, and run:
```bash
xattr -dr com.apple.quarantine .
sudo ./install.sh
```

> **Note (if you previously used Homebrew on Intel macOS):**
> `ridgekeyd` requires `/usr/local` and all parent directories of `/usr/local/ridgekey` to be owned by `root:wheel`. If `RidgeKey.app` refuses to enroll with `untrusted-client` or `agent check FAILED`, run:
> ```bash
> sudo chown root:wheel /usr/local
> sudo launchctl kickstart -k system/io.github.labrouss.ridgekey
> ```

## Lock Screen Setup
1. Open `/Applications/RidgeKey.app` -> **Fingerprints** -> **Enroll…** to enroll your finger(s).
2. Go to **Lock Screen** -> enter your macOS login password -> click **Check and store**.
3. Click **Open Accessibility settings** and enable **RidgeKey Agent** (`/usr/local/ridgekey/RidgeKeyAgent.app`).
4. Note: Cold boot / restart login requires entering your password once (macOS security rule); subsequent lock-screen / sleep unlocks work with your fingerprint.

## What Was Patched (`patches/0001-synatlsmoc-macos-and-06cb-00d4.patch`)
Applied on top of `vojtapl/libfprint` (`synatlsmoc` branch):
1. `libfprint/drivers/synatlsmoc/synatlsmoc.c`:
   - Added `{ .vid = SYNAPTICS_VENDOR_ID, .pid = 0x00D4 }` to `id_table[]`.
   - Added fallback from `synatlsmoc_tls_status_cb` error to `OPEN_GET_VERSION` so sensors in BootLoader mode can be detected and exited cleanly.
   - Disabled `dev_class->clear_storage` for safety alongside Windows Hello.
2. `libfprint/meson.build`: Skip `--version-script` on Darwin (`ld64`).
3. `libfprint/fpi-device.c`: Skip Linux sysfs USB wakeup path on non-Linux systems (from RidgeKey's `0003-device-skip-sysfs-wakeup-off-linux.patch`).

## Optional: MFW Recovery (`tools/flash_mfw_00d4.c`)
If your `06cb:00d4` sensor is stuck in BootLoader mode (`fw=2.1 product=0x42`, `Sensor doesn't have a valid firmware`), you can extract `synaWudfBioUsb125.dll` (version `6.0.33.1125` supporting `VID_06CB&PID_00D4`) and flash both MFW parts via `VCSFW_CMD_BOOTLDR_PATCH` (`0x7d`):
```bash
clang -O2 tools/flash_mfw_00d4.c $(pkg-config --cflags --libs libusb-1.0) -o flash_mfw_00d4
./flash_mfw_00d4 /path/to/synaWudfBioUsb125.dll
```

## Credits
- [`vojtapl/libfprint`](https://github.com/vojtapl/libfprint) (`synatlsmoc` driver)
- [`labrouss/RidgeKey`](https://github.com/labrouss/RidgeKey) (macOS daemon, `RidgeKey.app`, `AuthorizationPlugin`, PAM)
