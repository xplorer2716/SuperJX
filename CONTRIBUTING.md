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
- The AGNOS plugin, if you work with an AI assistant: see [below](#the-agnos-process)

The first configuration downloads the dependencies at fixed versions; no other installation is needed on Windows and macOS.

### Linux packages

Linux is used for checks. On Ubuntu 24.04, the `plugin` preset and its tests need:

```bash
sudo apt-get install libasound2-dev libfontconfig1-dev libfreetype-dev libgl1-mesa-dev libx11-dev libxcomposite-dev \
    libxcursor-dev libxext-dev libxi-dev libxinerama-dev libxrandr-dev libxrender-dev xauth xvfb
```

The tests of the window need a screen; `xvfb-run -a ctest --preset plugin` gives them a virtual one.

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

## The AGNOS process

**Every change of this repository follows the [AGNOS](https://github.com/spashx/agnos) process. This is mandatory**, with or
without an AI assistant: a pull request that does not follow it is sent back. The aim is that each line of code leads to the
requirement that asked for it.

The documents are in `agnos-process/`, and are written in this order:

| Step | Document | Folder |
|---|---|---|
| 1 | Requirement, `RQ-XXX-NNN`: what is wanted, with its acceptance criteria | `agnos-process/1.requirements/` |
| 2 | Decision, `ADR-XXX-NNN`: only for a choice that concerns the architecture | `agnos-process/2.architecture/` |
| 3 | Plan and task, `TASK-XXX-NNN`: how it is done, then how it was checked | `agnos-process/3.plan/` |
| 4 | Tests, seen failing | `tests/` |
| 5 | Code, whose comments name the requirement | `src/` |

- Commit the requirement, the decision and the plan **before** the tests and the code.
- A correction of five lines at most, without a new file, needs no plan: name the requirement that it concerns.
- [`agnos-process/project-rules.md`](agnos-process/project-rules.md) adds the rules of this project.
- New to AGNOS? Read the [guided example](agnos-process/AGNOS-GETTING-STARTED.md).

An AI assistant gets the process from a plugin, and must stop if it is missing. Install it once:

```bash
# Claude Code
claude plugin marketplace add spashx/agnos-marketplace
claude plugin install agnos@agnos-marketplace

# GitHub Copilot CLI
copilot plugin marketplace add spashx/agnos-marketplace
copilot plugin install agnos@agnos-marketplace
```

Without an assistant, write the same documents by hand: take a file of the same folder as a model.

## Workflow

1. **Discuss first** for anything larger than a small fix: open or comment on an issue
   so that the approach can be agreed before you invest time.
2. **Fork** the repository and create a branch from `dev`.
   Branch naming: `type/short-description`.
3. **Make focused changes.** One pull request = one logical change.
4. **Write the requirement, the decision and the plan**, as [AGNOS](#the-agnos-process) asks.
5. **Add or update tests** for any behavior change.
6. **Update the documentation** (README, code comments, `CHANGELOG.md` under
   `[Unreleased]`) when behavior visible to users changes.
7. **Commit** following the commit convention below.
8. **Open a pull request** and fill in every section of the template.

## Commit messages

[Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/)

```text
feat(MID): ADR-MID-001/TASK-MID-004 Add system MIDI ports

Explain *why* the change is needed, not only what it does.

Closes #123
```

## Pull request review

- A maintainer will review your pull request. Please be patient and responsive to feedback.
- CI must be green before merging.
- Maintainers may squash commits when merging.

## Using AI assistants

AI-assisted contributions are welcome. You remain responsible for the change: review
and test everything, and do not submit code you do not understand. An agent must read
[`AGENTS.md`](AGENTS.md) and follow [AGNOS](#the-agnos-process).

## License

By contributing, you agree that your contributions will be licensed under the
AGPL-3.0 license of this project.
