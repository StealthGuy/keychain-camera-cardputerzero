<p align="center">
  <img src="docs/assets/logo.svg" alt="Keychain Camera logo: a black pocket camera with a rainbow ribbon and a keychain ring" width="160">
</p>

<h1 align="center">Keychain Camera</h1>

<p align="center">
  <img src="docs/assets/screenshots/keychain-camera-warm-light.png" alt="Keychain Camera screen with the Warm Afternoon look" width="320">
  <img src="docs/assets/screenshots/keychain-camera-pop-dark.png" alt="Keychain Camera screen with the Pop look in dark mode" width="320">
</p>

<p align="center">
  <strong>A tiny rainbow camera for the M5Stack CardputerZero.</strong><br>
  Point, shoot, and let a surprise film look decide how the memory feels.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/version-0.1.0-F39237?style=flat-square" alt="Version 0.1.0">
  <img src="https://img.shields.io/badge/license-MIT-43A35B?style=flat-square" alt="License: MIT">
  <img src="https://img.shields.io/badge/C%2B%2B-17-2C7FB8?style=flat-square" alt="C++17">
  <img src="https://img.shields.io/badge/tests-test--driven-E63B2E?style=flat-square" alt="Test-driven">
</p>

---

## What does this project do?

Keychain Camera turns the CardputerZero into a pocket camera in the spirit of the tiny keychain
cameras sold in surprise boxes: simple, cheerful and a little unpredictable.

- **Shoot** 2 MP photos (1640 × 1232, the full sensor field), saved as JPEG, with the
  beep-beep-click of a 2000s pocket camera.
- **Pick a look**: five built-in colour styles, shown live in the viewfinder.
- **Surprise me**: one key draws a random look, like opening a blind box.
- **Bring your own looks**: any 3D `.cube` file you add joins the draw.
- **Look back**: a gallery shows your photos, newest first, full screen if you like, and deletes
  the ones you don't want.

| Key | Camera | Gallery |
| --- | --- | --- |
| `4` | Open the gallery | Back to the camera |
| `5` / `7` | Previous / next look | Newer / older photo |
| `6` | Take a photo | Full screen |
| `8` | Surprise look | Delete the photo (press `8` again to confirm) |
| `ESC` | Hold to exit | Back to the camera, or cancel a delete |

Photos go to `~/Pictures/KeychainCamera`. Nothing leaves the device: no network, no account.

## How do I install it?

| You want to… | Do this |
| --- | --- |
| Use it on the CardputerZero | Install from the App Store (share code `KCAM`) once published, or build the package: see [Install](docs/install.md) |
| Try it on your PC | Build the desktop simulator, see [Quick start](#quick-start) |

## Quick start

On Debian 13 or Ubuntu with CMake 3.31 or newer:

```bash
sudo apt install -y build-essential cmake ninja-build git \
  libpng-dev libjpeg-dev libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev

git clone https://github.com/StealthGuy/keychain-camera-cardputerzero.git && cd keychain-camera-cardputerzero

cmake --workflow --preset linux-x86-64-test   # build and run the tests
./build/linux-x86-64/Debug/keychain-camera         # the 320×170 screen in a window
```

The simulator has no camera: its viewfinder shows a generated scene marked SIMULATION.

### Example: add your own look

```bash
mkdir -p ~/.config/keychain-camera/looks
cp "My Film.cube" ~/.config/keychain-camera/looks/
```

The next time Keychain Camera starts, the look is there. [Looks](docs/looks.md) explains which
`.cube` files are accepted.

## Documentation

Online at <https://stealthguy.github.io/keychain-camera-cardputerzero/>. Built with
[Material for MkDocs](https://squidfunk.github.io/mkdocs-material/):
`.venv/bin/mkdocs serve` (after the setup in [CONTRIBUTING.md](CONTRIBUTING.md)).

| Page | What you will find |
| --- | --- |
| [Using Keychain Camera](docs/usage.md) | The screen, the keys, where photos go |
| [Install](docs/install.md) | On the device and in the simulator |
| [Looks](docs/looks.md) | Built-in looks and your own `.cube` files |
| [Design](docs/design.md) | Colours, principles and technical decisions |
| [Architecture](docs/architecture.md) | The layers, how a key press travels, how each part is tested |
| [Roadmap](docs/roadmap.md) | How it was built, step by step |
| [Changelog](CHANGELOG.md) | What changed in each version |

## Contributing

Contributions are welcome, as long as they arrive with their tests.
[CONTRIBUTING.md](CONTRIBUTING.md) explains the tools, the test-driven workflow, the code
style and how to open a pull request. Use the issue tracker for bugs and ideas.

## Credits and license

Keychain Camera is released under the [MIT License](LICENSE).

- Started from the [CardputerZero application template](https://github.com/CardputerZero/template)
  by M5Stack (MIT).
- Code style and clang-tidy rules come from the official
  [CardputerZero Camera](https://github.com/CardputerZero/Camera) app (MIT).
- Icons: [Phosphor](https://phosphoricons.com) (MIT).
- Sound playback: [miniaudio](https://miniaud.io) (public domain or MIT-0). The shutter sound is
  synthesised by `tools/make_sounds.py`.
- Keychain Camera is an independent project. It is not affiliated with M5Stack, or with any camera
  or film brand.
