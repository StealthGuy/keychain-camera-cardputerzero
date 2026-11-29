# Application Store publish record

Keep this file up to date when package metadata, listing copy, assets or submission status
change. Portal: <https://dev.cardputer.cc/#/upload>, or `czdev publish` from
[CardputerZero AppBuilder](https://github.com/CardputerZero/AppBuilder).

## Before publishing: fill in your identity

These fields are left as `TODO` on purpose: they depend on your GitHub account, which is not
configured on this machine. The store rejects any `TODO`. The package maintainer is already set
from your git identity (`StealthGuy <146075663+StealthGuy@users.noreply.github.com>` in
`cmake/cm0-package.cmake`); change it there if you prefer another address in the public `.deb`.

| Where | Field | Value |
| --- | --- | --- |
| `app-builder.json` | `store.author.github` | your GitHub login |
| `app-builder.json` | `store.author.display_name` | the name shown in the store |
| `app-builder.json` | `store.source_repo` | the public URL of this repository |
| `README.md` | clone URL in Quick start | the same URL |

Then rebuild and validate:

```bash
cmake --workflow --preset cp0-cross-package --fresh   # --fresh picks up changed settings
cmake -DPACKAGE_FILE=dist/KeyringCam_0.1.0_rev1_arm64.deb \
  -P .agents/skills/cardputerzero-package-release/scripts/validate_app_builder.cmake
```

## Package

- Debian package: `dist/KeyringCam_0.1.0_rev1_arm64.deb` (built by `cp0-cross-package`)
- Package: `keyringcam`
- Version: `0.1.0-rev1`
- Architecture: `arm64`
- Maintainer: `StealthGuy <146075663+StealthGuy@users.noreply.github.com>`
- APPLaunch entry: `/usr/share/APPLaunch/applications/keyringcam.desktop`
- Executable: `/usr/bin/keyringcam`

## Listing (from `app-builder.json`)

- Name: Keyring Cam
- Summary: Tiny rainbow camera: 2 MP photos, film looks and a surprise button
- Categories: Media, Creative & Office
- Share code: `KRCM` (checked unused in the store registry on 2026-11-28)
- Licence: MIT
- Permissions: camera only

## Assets

- Store icon (256 × 256): `assets/images/keyringcam_256.png`
- Launcher icons in the `.deb`: `keyringcam.png`, `keyringcam_80.png`, `keyringcam_100.png`
- Screenshots (320 × 170): `docs/assets/screenshots/keyringcam-{natural-light,warm-light,mono-dark,pop-dark}.png`

## Preflight

- [x] `.deb` builds and contains only the app, its looks, icons, font, shutter sound and licences
- [x] Control fields: Package, Version, Architecture, Maintainer
- [x] APPLaunch `.desktop`, executable and PNG icon are inside the package
- [x] Four clean 320 × 170 screenshots
- [x] No credentials, tokens or private server details in the repository
- [ ] Identity fields above filled in and the package rebuilt
- [x] On a CardputerZero (2026-11-29, before the rewrite): 139/139 unit tests built for ARM in
      100 runs in a row, and 10/10 camera contract tests. A rare earlier failure was a bug in the
      `LatestFrame` thread test (frame numbers wrapped at 256 when the reader fell behind), now
      fixed
- [x] After the rewrite (2026-11-29): on the CardputerZero 269/269 ARM unit tests in 20 runs in a
      row (the six desktop-only tests do not apply), 11/11 device tests (camera and keyboard:
      `event0` and `event3` found). The new package is installed: the app shows the live
      viewfinder, saves a photo ("Saved"), shows it full screen in the gallery, and its shutter
      sound plays through PipeWire to the speaker (`keyringcam` linked to the ES8389 output)
- [x] Package installed on the device; the app shows the live viewfinder with the look,
      takes photos and saves them upright, with the look, in `~/Pictures/KeyringCam`; the
      gallery shows them and asks before deleting (screenshots of the real photos)
- [x] Store screenshots taken on the device. They show the room they were taken in: retake
      them (`KEYRINGCAM_SCREENSHOT_AND_QUIT=1`, see CONTRIBUTING.md) if you prefer another view
- [ ] Open Keyring Cam once from the launcher, try the keys by hand and listen to the shutter
      (the device checks ran the app from SSH and cannot hear)
- [ ] Repository pushed to GitHub and CI green (CI has not run yet: no remote so far)
- [ ] Short video of the app running on a real CardputerZero (the store asks for it on a
      first release, in the pull-request comments)
- [ ] You approved the submission

## Submission result

- Status: `not submitted`
