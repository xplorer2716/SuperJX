# Dependencies

Third-party software used by SuperJX, whose own licence is AGPL-3.0-or-later. The versions of the first two tables are
checked by a test against the build file.

## Distributed with SuperJX

| Name | Version | Licence | Use |
|---|---|---|---|
| JUCE | 9.0.7 | AGPL-3.0-only (or commercial, not used here) | Plugin, standalone program, JSON reading |

## Used for the tests only

| Name | Version | Licence | Use |
|---|---|---|---|
| Catch2 | 3.16.1 | BSL-1.0 | Tests |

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
