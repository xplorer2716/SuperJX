# Contributing to SuperJX

Thank you for taking the time to contribute! This document explains how to report
problems, propose changes and get your pull request merged.

By participating, you agree to follow our [Code of Conduct](CODE_OF_CONDUCT.md).

## Ways to contribute

- **Report a bug** — open a [bug report](https://github.com/xplorer2716/SuperJX/issues/new?template=bug_report.yml).
- **Suggest a feature** — open a [feature request](https://github.com/xplorer2716/SuperJX/issues/new?template=feature_request.yml).
- **Improve the documentation** — open a [documentation issue](https://github.com/xplorer2716/SuperJX/issues/new?template=documentation.yml) or a pull request directly.
- **Write code** — pick an issue labelled `good first issue` or `help wanted`.
- **Ask a question** — see [SUPPORT.md](SUPPORT.md).
- **Report a vulnerability** — follow [SECURITY.md](SECURITY.md), never a public issue.

Before opening an issue, search the [existing issues](https://github.com/xplorer2716/SuperJX/issues)
to avoid duplicates.

## Development setup

### Prerequisites

- Windows 10 or later with Visual Studio 2022 or later ("Desktop development with C++" workload), or macOS with Xcode
- CMake 3.25 or later
- Git

The first configuration downloads the dependencies at fixed versions; no other installation is needed.

### Get the code

```bash
git clone https://github.com/xplorer2716/SuperJX.git
cd SuperJX
cmake --preset core
```

### Build and test

```bash
cmake --build --preset core
ctest --preset core
```

Use the `plugin` preset instead of `core` when you change the plugin itself.

Both commands must pass before you open a pull request. Compiler warnings are errors, and the tests check that no layer
includes a higher one. No MIDI device is needed.

### Checks on GitHub

Each push builds and tests SuperJX on Windows; the result is shown on the commit and in its pull request. Linux and macOS
are checked by hand only: open the tab "Actions" of the repository, choose "CI", then "Run workflow", the branch and the
system. A push that only changes documentation starts nothing.

### Check with a real JX-10

A console program checks the MIDI exchange with a real JX-10. It is for developers only and is not distributed. It moves the
LPF cutoff by SysEx then by NRPN, asks you what you hear, and shows what the JX-10 sends.

```bash
cmake --preset plugin
cmake --build --preset plugin --target superjx_hardware_check
```

Close the programs that use the MIDI ports, then run it from the root of the project, on Windows:

```powershell
.\build\plugin\tools\hardware_check\superjx_hardware_check_artefacts\Release\superjx_hardware_check.exe
```

- Do not press WRITE on the JX-10 during the check: the changes are temporary until then. Choose the Patch again at the end to
  restore its sound.
- Type `q` to stop, at any question.
- The report is the file `superjx-hardware-check-<date>-<time>.txt` of the current folder. It is written as the check goes on,
  even if the check is interrupted.

## Workflow

1. **Discuss first** for anything larger than a small fix: open or comment on an issue
   so that the approach can be agreed before you invest time.
2. **Fork** the repository and create a branch from `dev`.
   Branch naming: `type/short-description`.
3. **Make focused changes.** One pull request = one logical change.
4. **Add or update tests** for any behavior change.
5. **Update the documentation** (README, code comments, `CHANGELOG.md` under
   `[Unreleased]`) when behavior visible to users changes.
6. **Commit** following the commit convention below.
7. **Open a pull request** and fill in every section of the template.

## Commit messages

[Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/)

```text
feat(parser): support multi-line strings

Explain *why* the change is needed, not only what it does.

Closes #123
```

## Pull request review

- A maintainer will review your pull request. Please be patient and responsive to feedback.
- CI must be green before merging.
- Maintainers may squash commits when merging.

## Using AI assistants

AI-assisted contributions are welcome. You remain responsible for the change: review
and test everything, and do not submit code you do not understand. Agents working on
this repository should read [`AGENTS.md`](AGENTS.md).

## License

By contributing, you agree that your contributions will be licensed under the
AGPL-3.0 license of this project.
