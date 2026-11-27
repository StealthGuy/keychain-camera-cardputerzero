<p align="center">
  <img src="docs/assets/logo.svg" alt="Keyring Cam logo: a black pocket camera with a rainbow ribbon and a keyring" width="160">
</p>

<h1 align="center">Keyring Cam</h1>

<p align="center">
  <img src="docs/assets/screenshots/keyringcam-warm-light.png" alt="Keyring Cam screen with the Warm Afternoon look" width="320">
  <img src="docs/assets/screenshots/keyringcam-pop-dark.png" alt="Keyring Cam screen with the Pop look in dark mode" width="320">
</p>

<p align="center">
  <strong>A tiny rainbow camera for the M5Stack CardputerZero.</strong><br>
  Point, shoot, and let a surprise film look decide how the memory feels.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-early%20development-F39237?style=flat-square" alt="Status: early development">
  <img src="https://img.shields.io/badge/license-MIT-43A35B?style=flat-square" alt="License: MIT">
  <img src="https://img.shields.io/badge/C%2B%2B-17-2C7FB8?style=flat-square" alt="C++17">
  <img src="https://img.shields.io/badge/tests-test--driven-E63B2E?style=flat-square" alt="Test-driven">
</p>

---

## What does this project do?

Keyring Cam turns the CardputerZero into a pocket camera in the spirit of the tiny
keychain cameras sold in surprise boxes: simple, cheerful and a little unpredictable.

- **Shoot** 2-megapixel photos with the built-in 8MP camera, using the full sensor field of view.
- **Pick a look** – colour styles stored as standard `.cube` LUT files.
- **Surprise me** – one key draws a random look, like opening a blind box.
- **Bring your own looks** – drop any 3D `.cube` file into a folder and it joins the draw.

It does very few things on purpose, and each one is covered by tests.

> [!IMPORTANT]
> **Keyring Cam is in early development and is not a usable camera yet.**
> What works today is the look engine: loading `.cube` looks from folders, applying them to colours and to a fast viewfinder table, and the surprise draw, plus the camera itself: the libcamera driver takes 2 MP photos on the CardputerZero, checked by contract tests on the device. The camera screen works in the simulator; its viewfinder still shows a labelled test scene, and photos are not saved yet.
> The [roadmap](docs/roadmap.md) lists what is planned and in which order.

## How do I install it?

Keyring Cam is **not in the CardputerZero App Store yet**. Until the first release, build it from source:

| You want to… | Do this |
| --- | --- |
| Try it on your PC | Build the desktop simulator, see [Quick start](#quick-start) |
| Run it on the CardputerZero | Build the Debian package, see [Install on the device](docs/install.md) |

## Quick start

On Debian 13 or Ubuntu with CMake 3.31 or newer:

```bash
sudo apt install -y build-essential cmake ninja-build git \
  libpng-dev libjpeg-dev libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev

git clone <this-repository> keyringcam && cd keyringcam

# Build everything and run the unit tests (Debug, with AddressSanitizer and UBSan)
cmake --workflow --preset linux-x86-64-test

# Start the desktop simulator: the 320x170 CardputerZero screen in a window
./build/linux-x86-64/Debug/keyringcam
```

The first configure downloads LVGL 9.5 and doctest.

### Example: check a `.cube` file

The look loader accepts a well-defined subset of the `.cube` format and explains what is wrong
with any other file, down to the line number:

```cpp
#include "looks/cube_lut.h"

auto result = keyringcam::looks::parse_cube(text);
if (const auto* error = std::get_if<keyringcam::looks::CubeError>(&result)) {
  // e.g. line 12: "a data row must be three finite numbers"
} else {
  const auto& lut = std::get<keyringcam::looks::CubeLut>(result);  // lut.size, lut.table
}
```

See [Looks](docs/looks.md) for the exact rules.

## Documentation

The full documentation is built with [Material for MkDocs](https://squidfunk.github.io/mkdocs-material/):

```bash
python3 -m venv .venv && .venv/bin/pip install -r requirements-dev.txt
.venv/bin/mkdocs serve      # then open http://127.0.0.1:8000
```

| Page | What you will find |
| --- | --- |
| [Install](docs/install.md) | Simulator and on-device installation |
| [Using Keyring Cam](docs/usage.md) | The screen and its keys |
| [Looks](docs/looks.md) | The `.cube` format accepted by Keyring Cam |
| [Design](docs/design.md) | Colours, principles and the technical decisions behind them |
| [Roadmap](docs/roadmap.md) | What is done, what comes next |
| [Template reference](docs/reference/template.md) | Build presets and architecture inherited from the M5Stack template |

## Contributing

Contributions are welcome, as long as they arrive with their tests.
[CONTRIBUTING.md](CONTRIBUTING.md) explains how to set up the tools, run the tests, follow the
code style and open a pull request.
Use the issue tracker for bug reports and feature ideas.

## Credits and license

Keyring Cam is released under the [MIT License](LICENSE).

- Built on the [CardputerZero application template](https://github.com/CardputerZero/template)
  by M5Stack (MIT).
- Code style and clang-tidy rules come from the official
  [CardputerZero Camera](https://github.com/CardputerZero/Camera) app (MIT).
- Keyring Cam is an independent project. It is not affiliated with M5Stack, or with any camera or film
  brand.
