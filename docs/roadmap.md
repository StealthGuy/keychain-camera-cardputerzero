# Roadmap

Features are built one at a time, test-first, in this order. A step is done when its tests pass in
Debug (with sanitizers) and Release, and the documentation describes it.

| # | Step | What the tests prove | Status |
| --- | --- | --- | --- |
| 0 | Repository, CI, docs, quality gates | Builds, tests, formatting and docs are checked automatically | Done |
| 1 | `.cube` parser | Valid files load; every broken file gives a line-numbered error | Done |
| 2 | Apply a look to a colour | Identity LUTs change nothing; grid points and affine looks are exact; inputs and outputs are clamped | Done |
| 3 | Fast preview table | Every one of the 65,536 screen colours matches the full-quality path; RGB565 round trips are lossless | Done |
| 4 | Look library | Built-in and user `.cube` files are found; user looks replace built-ins; broken, unreadable and oversized files are listed, not fatal | Done |
| 5 | Surprise draw | Never the current look; fair by a chi-square test; nothing to draw is reported; same seed, same draws | Done |
| 6a | Camera session rules | Configured once; every failure reported; capture never waits past its deadline; late photos ignored safely; camera released exactly once; no data races (ThreadSanitizer) | Done |
| 6b | libcamera backend | On the CardputerZero: 2 MP I420 stills, repeated stills, reopen after release, safe stop in every state, no callback after stop | Done (a visual check in good light is still pending) |
| 7a | Camera screen state | Natural first, looks wrap around, surprise only among real looks, one shot at a time, looks locked while shooting | Done |
| 7b | Washi/sumi/rainbow theme in the app | Body text passes WCAG AA contrast on every surface in both modes; checked in simulator screenshots | Done |
| 7c | Camera screen | The view model turns every key into the right screen text; screens checked by screenshots; the viewfinder is a labelled simulation | Done |
| 6c | Live viewfinder stream | The device streams preview frames into the screen | Next |
| 8 | Save photos | JPEG with the look applied, saved to `~/Pictures/KeyringCam/` | Planned |
| 9 | Device package and store listing | The package passes the store's validation | Planned |

Ideas that are not on this list are welcome as issues. Adding one means removing or postponing
something else.
