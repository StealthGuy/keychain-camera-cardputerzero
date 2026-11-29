# Changelog

All notable changes to Keyring Cam. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow
[Semantic Versioning](https://semver.org/).

## [0.1.0] - unreleased

First version.

### Added

- Camera screen: live viewfinder with the current look applied, look name and position.
- Keys `4` gallery, `5`/`7` previous/next look, `6` take a photo, `8` surprise look; hold `ESC` to exit.
- Gallery of the photos taken, newest first, browsed with `5`/`7`; `6` shows a photo full
  screen; `8` twice deletes it.
- A 2000s pocket-camera shutter sound (beep-beep, click-clack) for each photo.
- 2 MP photos (1640 × 1232, full sensor field) saved as JPEG with the look in
  `~/Pictures/KeyringCam`, without blocking the screen.
- The look in use is remembered and comes back the next time the app starts.
- Five built-in looks: Warm Afternoon, Cool Morning, Mono, Faded Print, Pop.
- Your own 3D `.cube` looks from `~/.config/keyringcam/looks`; broken files are skipped
  and logged.
- Washi, sumi and rainbow theme in light and dark mode.
