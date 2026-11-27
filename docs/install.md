# Install

Keyring Cam is not in the CardputerZero App Store yet. Until the first release, build it from
source.

## Desktop simulator

The simulator shows the 320×170 CardputerZero screen in a window on your PC. Use it to try the
interface and to develop. It cannot use a camera.

On Debian 13 or Ubuntu with CMake 3.31 or newer:

```bash
sudo apt install -y build-essential cmake ninja-build git \
  libpng-dev libjpeg-dev libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev

cmake --workflow --preset linux-x86-64-test   # build and run the unit tests
./build/linux-x86-64/Debug/keyringcam         # start the simulator
```

The first configure downloads LVGL 9.5 and doctest. The keys `4` to `8` select the buttons in the
bottom bar, `ESC` goes back.

## On the CardputerZero

!!! note "Partly verified"
    The cross build compiles (`cmake --preset cp0-cross` and `cmake --build --preset cp0-cross-rel`).
    Creating the package, installing it and running it on a CardputerZero have not been tried yet.
    This page will be updated once they have.

The device build cross-compiles on your PC and produces a Debian package:

```bash
sudo apt install crossbuild-essential-arm64   # once
cmake --workflow --preset cp0-cross-package   # creates dist/KeyringCam_<version>_rev1_arm64.deb
```

Copy the package to the CardputerZero and install it:

```bash
REMOTE_USER=pi REMOTE_HOST=<device-ip> ./deploy.sh   # copies the newest package to the device

# on the CardputerZero
sudo apt install ./KeyringCam_<version>_rev1_arm64.deb
```

Keyring Cam then appears in the launcher. To remove it, run `sudo apt remove keyringcam`.
