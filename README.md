# SuperJX

> VST3 and standalone editor/librarian for the Roland JX-10 with Vecoven 3.x ROM.

SuperJX edits Tones A (Upper) and B (Lower) side by side, edits Patches and manages a
sound library for the Roland JX-10. It talks to the synthesizer over MIDI (SysEx or NRPN)
and targets Windows and macOS. The stock ROM, ROM 4.x, Kiwi-SJX and the MKS-70 are out of
scope for the first version.

**Status:** Experimental

## Getting started

### Prerequisites

- Windows 10 or later with Visual Studio 2022 or later ("Desktop development with C++" workload), or macOS with Xcode
- CMake 3.25 or later
- Git

The first configuration downloads the dependencies at fixed versions; no other installation is needed.

### Installation

SuperJX has no release yet: build it from the source code, as described below.

### Usage

The plugin and the standalone program open, but do not edit the JX-10 yet: the project holds its foundations only.

## Development

```bash
# Configure, once
cmake --preset core

# Build (warnings are errors)
cmake --build --preset core

# Run the tests
ctest --preset core
```

The `core` preset builds the layers below the user interface. The `plugin` preset builds everything; the plugin and the
program are then in `build/plugin/src/plugin/SuperJX_artefacts/Release/`:

```bash
cmake --preset plugin
cmake --build --preset plugin
ctest --preset plugin
```

See [CONTRIBUTING.md](CONTRIBUTING.md) for the full development workflow.

## Roadmap

1. Reliable A/B Tone editor.
2. Sound library and backup.

## Contributing

Contributions are welcome! Please read [CONTRIBUTING.md](CONTRIBUTING.md) and our
[Code of Conduct](CODE_OF_CONDUCT.md) before opening an issue or a pull request.

## Support

See [SUPPORT.md](SUPPORT.md) for how to get help.

## Security

Please do **not** report security vulnerabilities in public issues.
See [SECURITY.md](SECURITY.md).

## License

Distributed under the AGPL-3.0 license. See [LICENSE](LICENSE) for details, and [DEPENDENCIES.md](DEPENDENCIES.md) for
the software that SuperJX uses.
