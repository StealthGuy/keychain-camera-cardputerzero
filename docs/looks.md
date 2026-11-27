# Looks

A **look** is a colour style applied to your photos. Keyring Cam stores every look as a 3D lookup
table in the `.cube` text format. DaVinci Resolve, many photo editors and most free "film LUT" packs
use this format.

!!! info "Status"
    The `.cube` parser is done and covered by unit tests. Loading looks from a folder, applying them
    and the surprise draw are next on the [roadmap](roadmap.md).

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

## Only use looks you may share

Many LUTs found online have a licence that forbids redistribution. You can use them privately on
your own device. Keyring Cam itself will only ship looks under a licence that allows it.
