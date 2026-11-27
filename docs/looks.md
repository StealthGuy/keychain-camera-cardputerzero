# Looks

A **look** is a colour style applied to your photos. Keyring Cam stores every look as a 3D lookup
table in the `.cube` text format. DaVinci Resolve, many photo editors and most free "film LUT" packs
use this format.

!!! info "Status"
    Reading `.cube` files, loading them from folders, applying them and the surprise draw are done
    and covered by unit tests. The app does not use any of this on screen yet: the camera comes next
    on the [roadmap](roadmap.md).

## What a `.cube` file looks like

```text
# My first look
TITLE "Sunny Afternoon"
LUT_3D_SIZE 2

0.00 0.00 0.00
1.00 0.05 0.00
0.00 0.95 0.00
1.00 1.00 0.10
0.00 0.00 0.90
1.00 0.00 0.95
0.00 0.90 1.00
1.00 1.00 1.00
```

Each data row is the output colour (red, green, blue) for one point of the input colour cube.
Red changes fastest, then green, then blue.

## Rules

Keyring Cam accepts a strict, well-defined subset of the format.

| Line | Rule |
| --- | --- |
| `TITLE "…"` | Optional, at most once, text between double quotes |
| `LUT_3D_SIZE N` | Required, exactly once, `N` from **2 to 65** (17, 33 and 65 are common) |
| `DOMAIN_MIN 0 0 0` | Optional; only this default value is accepted |
| `DOMAIN_MAX 1 1 1` | Optional; only this default value is accepted |
| Data rows | Exactly `N × N × N` rows of three finite numbers, after all keywords |
| `# …` | Comment, ignored, like blank lines |
| Other keywords | Ignored, for example `LUT_IN_VIDEO_RANGE` written by some tools |

Windows (CRLF) line endings, indentation, decimals and scientific notation such as `1e-3` are
all fine.

**Not supported:** 1D LUTs (`LUT_1D_SIZE`), custom input domains, and sizes above 65. A 65-point
table already has 274,625 rows. Larger tables would waste memory on a 512 MB device and would not
look better.

## When a file is rejected

Keyring Cam never guesses. If a file breaks a rule, it reports the line and the reason, for example:

| Problem | Message |
| --- | --- |
| A row has two numbers | line 12: `a data row must be three finite numbers` |
| Rows are missing | `expected 35937 data rows for LUT_3D_SIZE 33, found 35900` |
| A 1D LUT | line 3: `1D LUTs are not supported, only LUT_3D_SIZE` |
| A keyword after the data | line 40: `keyword TITLE after the data rows` |

## How looks are found

Keyring Cam reads looks from a list of folders: first its built-in looks, then your own folder. The
exact folder locations are set when the camera screens are built (step 7 of the
[roadmap](roadmap.md)). The loading rules are done and tested:

- every file ending in `.cube` (in any case: `.CUBE` works too) directly inside a folder is a look;
  subfolders are not searched;
- the file name without the extension is the look's **id**; its `TITLE`, if present, is the name you
  see, otherwise the id is shown;
- a look in your folder **replaces a built-in look with the same id**, so you can customise one by
  copying it under the same file name;
- a file that cannot be read, is larger than 16 MB, or breaks a rule above is **listed as a
  problem** with its path and line. It does not stop the other looks from loading, and it does not
  replace a built-in look;
- looks are listed in order of id.

## Surprise me

The surprise key works like opening a blind box: it picks one of your looks at random.

- It **never gives you the look you already have**, and every other look has exactly the same chance.
- With a single look there is nothing else to draw. The draw reports exactly that, so the app can
  say so instead of pretending to surprise you.
- The fairness is tested statistically: tens of thousands of draws must pass a chi-square test, and
  a deliberately biased draw fails it.

## How a look is applied

Each pixel's colour is looked up in the table with **trilinear interpolation**. Keyring Cam finds
the small cube of eight grid points around the colour and blends them by distance. This means:

- a colour that falls exactly on a grid point gets exactly the value written in the file;
- an identity LUT changes nothing, and any affine colour adjustment (brightness, contrast, channel
  mixing) is reproduced exactly at every point;
- input values outside `0..1` are clamped to the edge, and a missing value (NaN) counts as `0`;
- results outside `0..1` are clamped too, because a photo cannot store them.

Some editors use tetrahedral interpolation instead, so a strong look can differ slightly from how it
appears in those editors. Trilinear was chosen because it is simple to verify. Tetrahedral can be
added later, if real looks show a visible difference.

## Only use looks you may share

Many LUTs found online have a licence that forbids redistribution. You can use them privately on
your own device. Keyring Cam itself will only ship looks under a licence that allows it.
