# Dependencies

Third-party software used by SuperJX, whose own licence is AGPL-3.0-or-later. The versions of the first two tables are
checked by a test against the build file, except that of LED-Segment-ASCII, whose table is part of the source code. All the
tables are checked against the inventory that the build places in the program, `src/plugin/Inventory.spdx.json.in`.

## Distributed with SuperJX

| Name | Version | Licence | Use |
|---|---|---|---|
| JUCE | 9.0.7 | AGPL-3.0-only (or commercial, not used here) | Plugin, standalone program, JSON reading |
| Arimo | 903d46673260c1f4c7f7ef67f5190fb03eab5042 | OFL-1.1 | Typeface of the user interface, included in the program |
| LED-Segment-ASCII | revision 497bffc | MIT | Table of the 14 segments of the fluorescent display, copied into `src/plugin/ui/SegmentShapes.cpp` with its notice |

Arimo is the file `Arimo[wght].ttf` of the folder `ofl/arimo` of <https://github.com/google/fonts>, at the revision above,
kept unchanged in `third_party/arimo` with its licence text, `OFL.txt`. Both files are built into the program with
the code that uses them.

## Used for the tests only

| Name | Version | Licence | Use |
|---|---|---|---|
| Catch2 | 3.16.1 | BSL-1.0 | Tests |
| VST3Validator | 3.8.0_build_66 | MIT | Program `validator` of the VST3 SDK of Steinberg, which checks the plugin; `plugin` preset only |

## Included in the JUCE modules that SuperJX uses

Taken from the inventory supplied with JUCE 9.0.7 (`JUCE.spdx.json`). The FLAC, Ogg Vorbis and Opus codecs, the ASIO and
AAX formats and the LV2 host are not built.

| Name | Version | Licence |
|---|---|---|
| VST3 SDK | 3.8.0 | MIT |
| zlib | 1.3.2 | Zlib |
| HarfBuzz | 15.0.0 | MIT-Modern-Variant |
| SheenBidi | 2.9.0 | Apache-2.0 |
| LunaSVG | 3.5.0 | MIT |
| PlutoVG | 1.3.2 | MIT |
| libpng | 1.6.58 | libpng-2.0 |
| jpeglib | 10.0 | IJG |
| libwebp | 1.6.0 | BSD-3-Clause |

All these licences are compatible with AGPL-3.0.
