# Roadmap

Keychain Camera 0.1.0 was built one step at a time, test-first. A step was done when its tests passed
in Debug (with AddressSanitizer and UBSan), Release and ThreadSanitizer, and the documentation
described it. Hardware steps were also checked by contract tests on a CardputerZero.

| # | Step | What the tests prove |
| --- | --- | --- |
| 0 | Repository, CI, docs, quality gates | Builds, tests, formatting and docs are checked automatically |
| 1 | `.cube` parser | Valid files load; every broken file gives a line-numbered error |
| 2 | Apply a look to a colour | Identity LUTs change nothing; grid points and affine looks are exact; inputs and outputs are clamped |
| 3 | Fast preview table | Every one of the 65,536 screen colours matches the full-quality path; RGB565 round trips are lossless |
| 4 | Look library | Built-in and user `.cube` files are found; user looks replace built-ins; broken, unreadable and oversized files are listed, not fatal |
| 5 | Surprise draw | Never the current look; fair by a chi-square test; nothing to draw is reported |
| 6 | Camera | Configured once; failures reported; captures never wait past their deadline; released exactly once; no data races. On the device: 2 MP stills, a 144 × 108 viewfinder stream, stills while streaming, reopening, safe stop, silence after stop |
| 7 | Camera screen | Natural first, looks wrap around, surprise among real looks, one shot at a time, readable theme in both modes |
| 8 | Save photos | BT.601 colour conversion, the look applied, a readable JPEG, names that never overwrite |
| 9 | Package and store listing | Only the app's files in the `.deb`; the store validator passes |
| 10 | Gallery | Newest first, JPEG files only; previews decoded at 1/8 scale; keys 4 to 8 and ESC do the right thing on each page |
| 11 | Delete a photo | `8` asks, `8` again deletes; any other key or ESC cancels; nothing to delete in an empty gallery |
| 12 | Remember the look | Saved in `~/.config/keychain-camera/last_look` on every change; a look that is gone falls back to Natural without forgetting it |
| 13 | Full screen photo | `6` in the gallery; the whole 4:3 photo on black; only 5 and 7 keep it open |
| 14 | Shutter sound | Played only when a photo is really taken; synthesised by `tools/make_sounds.py`; silent without audio |
| 15 | Test every layer, then rewrite | Widgets, screens, keyboard, simulator and the whole app tested; one set of layers and rules for all the code |

## Ideas for later

Not planned yet; each one would need an issue and a discussion first.

- Tetrahedral interpolation, if real looks show a difference.

Adding a feature means keeping the app small: something else may have to go.
