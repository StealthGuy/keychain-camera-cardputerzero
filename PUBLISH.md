# Application Store publish record

Keep this file up to date when package metadata, listing copy, assets or submission status
change. Portal: <https://dev.cardputer.cc/#/upload>, or `czdev publish` from
[CardputerZero AppBuilder](https://github.com/CardputerZero/AppBuilder).

## Identity

| Where | Field | Value |
| --- | --- | --- |
| `app-builder.json` | `store.author.github` | `StealthGuy` |
| `app-builder.json` | `store.author.display_name` | `StealthGuy` |
| `app-builder.json` | `store.source_repo` | <https://github.com/StealthGuy/keychain-camera-cardputerzero> |
| `cmake/cm0-package.cmake` | Maintainer | `StealthGuy <146075663+StealthGuy@users.noreply.github.com>` |

Rebuild and validate after any change here:

```bash
cmake --workflow --preset cp0-cross-package --fresh   # --fresh picks up changed settings
cmake -DPACKAGE_FILE=dist/KeychainCamera_0.1.0_rev1_arm64.deb \
  -P .agents/skills/cardputerzero-package-release/scripts/validate_app_builder.cmake
```

## Package

- Debian package: `dist/KeychainCamera_0.1.0_rev1_arm64.deb` (built by `cp0-cross-package`)
- Package: `keychain-camera`
- Version: `0.1.0-rev1`
- Architecture: `arm64`
- Maintainer: `StealthGuy <146075663+StealthGuy@users.noreply.github.com>`
- APPLaunch entry: `/usr/share/APPLaunch/applications/keychain-camera.desktop`
- Executable: `/usr/bin/keychain-camera`

## Listing (from `app-builder.json`)

- Name: Keychain Camera (the only store title containing "camera" on 2026-11-29)
- Summary: Tiny rainbow camera: 2 MP photos, film looks and a surprise button
- Categories: Media, Creative & Office
- Share code: `KCAM` (checked unused in the store registry on 2026-11-29; type `kcam` in the
  store to open the app)
- Licence: MIT
- Permissions: camera only

## Assets

- Store icon (256 × 256): `assets/images/keychain-camera_256.png`
- Launcher icons in the `.deb`: `keychain-camera.png`, `keychain-camera_80.png`, `keychain-camera_100.png`
- Screenshots (320 × 170): `docs/assets/screenshots/keychain-camera-{natural-light,warm-light,mono-dark,pop-dark}.png`

## Preflight

- [x] `.deb` builds and contains only the app, its looks, icons, font, shutter sound and licences
- [x] Control fields: Package, Version, Architecture, Maintainer
- [x] APPLaunch `.desktop`, executable and PNG icon are inside the package
- [x] Four clean 320 × 170 screenshots
- [x] No credentials, tokens or private server details in the repository
- [x] Identity fields above filled in and the package rebuilt
- [x] On a CardputerZero (2026-11-29, before the rewrite): 139/139 unit tests built for ARM in
      100 runs in a row, and 10/10 camera contract tests. A rare earlier failure was a bug in the
      `LatestFrame` thread test (frame numbers wrapped at 256 when the reader fell behind), now
      fixed
- [x] After the rewrite (2026-11-29): on the CardputerZero 269/269 ARM unit tests in 20 runs in a
      row (the six desktop-only tests do not apply), 11/11 device tests (camera and keyboard:
      `event0` and `event3` found). The new package is installed: the app shows the live
      viewfinder, saves a photo ("Saved"), shows it full screen in the gallery, and its shutter
      sound plays through PipeWire to the speaker (`keychain-camera` linked to the ES8389 output)
- [x] Package installed on the device; the app shows the live viewfinder with the look,
      takes photos and saves them upright, with the look, in `~/Pictures/KeychainCamera`; the
      gallery shows them and asks before deleting (screenshots of the real photos)
- [x] Store screenshots made in the desktop simulator (its drawn test scene, marked SIMULATION):
      nothing private in them. Retake them on the device (`KCAM_SCREENSHOT_AND_QUIT=1`, see
      CONTRIBUTING.md) pointed at something neutral if you prefer real photos
- [ ] Open Keychain Camera once from the launcher, try the keys by hand and listen to the shutter
      (the device checks ran the app from SSH and cannot hear)
- [x] Repository pushed to <https://github.com/StealthGuy/keychain-camera-cardputerzero> and CI
      green on all six jobs (2026-11-29); history checked free of personal data
- [ ] On the CardputerZero, after the rename to `keychain-camera`: remove the old `keyringcam`
      package, run the ARM and device tests, install `KeychainCamera_0.1.0_rev1_arm64.deb`, move
      `~/Pictures/KeyringCam` to `~/Pictures/KeychainCamera`, and check the app again
- [x] Short video of the app on a real CardputerZero, sound removed, posted in the pull request
      on 2026-11-30 (recorded with the build before the rename; the maintainer was told)
- [x] You approved the submission (sent from the developer portal on 2026-11-30)

## Submission result

- Status: **submitted, video posted, waiting for a maintainer to merge** (2026-11-30)
- Pull request: <https://github.com/CardputerZero/packages/pull/1143>
- Automated checks: all passed. As a first release it is merged by hand, after a maintainer
  has watched a short video of the app on a real CardputerZero posted in the pull request.
  Later versions merge automatically.
- Package name `keychain-camera` now belongs to @StealthGuy.
- Store listing as submitted: categories Media and Lifestyle; the summary has a typo
  ("surpsurprise"). Fix it after the merge with a store-info update in the portal (no new
  version needed), or ask the maintainer in the pull request:
  `A tiny rainbow keychain camera: film looks, a surprise button and your LUTs`

### Still to do

1. On the CardputerZero: remove the old `keyringcam`, install
   `dist/KeychainCamera_0.1.0_rev1_arm64.deb`, run the ARM and device tests, move
   `~/Pictures/KeyringCam` to `~/Pictures/KeychainCamera`.
2. Open it from the launcher, try every key and listen to the shutter.
3. Record 20–30 s with a phone (launcher, looks, a photo with its sound, gallery, full
   screen) and post it as a comment in pull request 1143.
4. After the merge: type `kcam` in the store on the device to check it opens, fix the summary,
   and mark this file as published.
