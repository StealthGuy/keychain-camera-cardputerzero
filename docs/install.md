# Install

Once published, install Keychain Camera from the CardputerZero App Store (share code `KCAM`).
You can also build it from source.

## Desktop simulator

The simulator shows the 320×170 CardputerZero screen in a window on your PC. Use it to try the
interface and to develop. It cannot use a camera.

On Debian 13 or Ubuntu with CMake 3.31 or newer:

```bash
sudo apt install -y build-essential cmake ninja-build git \
  libpng-dev libjpeg-dev libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev

cmake --workflow --preset linux-x86-64-test   # build and run the unit tests
./build/linux-x86-64/Debug/keychain-camera         # start the simulator
```

The first configure downloads LVGL 9.5, doctest and miniaudio. The PC keys `4` to `8` and `Esc`
are the CardputerZero's keys; `F1` stands for `Fn`+`H` (help) and `F12` for `Fn`+`J` (screenshot).

## On the CardputerZero

The device build cross-compiles on your PC and produces a Debian package:

```bash
sudo apt install crossbuild-essential-arm64   # once
./tools/prepare_sysroot.sh                    # once: the device SDK with libcamera 0.8
cmake --workflow --preset cp0-cross-package   # creates dist/KeychainCamera_0.1.0_rev1_arm64.deb
```

Copy the package to the CardputerZero and install it:

```bash
REMOTE_USER=pi REMOTE_HOST=<device-ip> ./deploy.sh   # copies the newest package to the device

# on the CardputerZero
sudo apt install ./KeychainCamera_<version>_rev1_arm64.deb
```

Keychain Camera then appears in the launcher. To remove it, run
`sudo apt remove keychain-camera`; your photos and looks in your home folder stay.

The package depends on `libcamera-ipa` and on the libcamera it was built with. The device SDK
ships libcamera 0.7, but an updated CardputerZero has 0.8 and cannot keep both, so
`prepare_sysroot.sh` replaces the SDK's copy with the one from the Raspberry Pi archive. When
the device moves to a newer libcamera, run
`LIBCAMERA_VERSION=<version> ./tools/prepare_sysroot.sh` and build again with `--fresh`.
