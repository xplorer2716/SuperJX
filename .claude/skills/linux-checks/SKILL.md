---
name: linux-checks
description: Builds, tests and shows SuperJX on Linux, for a cloud session without the owner's computer. USE FOR - running both test suites; the clean copy check before a commit; a capture of the window of the standalone program or of the mockup, to compare a look before and after. Not for MSVC, a DAW or a real JX-10.
---

# Checks on Linux

Implements TASK-BLD-004 (RQ-BLD-002, RQ-BLD-003). Both presets are configured first: `cmake --preset core`, `cmake --preset plugin`.

| Command | Use |
|---|---|
| `bash .claude/skills/linux-checks/scripts/checks.sh tests` | Build both presets and run all their tests |
| `... checks.sh clean <folder>` | Clean copy check of `agnos-process/project-rules.md`: stage the files first; the folder can be used again |
| `... checks.sh window <image.png>` | Capture the real program at 100 %; build the `plugin` preset first |
| `... checks.sh mockup <image.png>` | Build the mockup again and draw it at 200 % |
| `... checks.sh align <window.png>` | Tell whether the controls of the mockup are at the pixels of a capture made by `window` |
| `... checks.sh beside <out> <image>...` | Put images one below the other: before, after |

- Capture the "before" image before the first change: it cannot be made afterwards without building the old version.
- `superjx_tests_ui` needs a screen: `xvfb-run -a build/plugin/tests/superjx_tests_ui "<pattern>"`. Without it, "A copy is
  confirmed first" fails.
- Every control, at each scale: `build/plugin/tools/component_sheet/superjx_component_sheet <folder>`.
- Needs the packages that JUCE lists for Linux, `xvfb` and ImageMagick, Playwright for `mockup` and `align`, Pillow
  for `align`.
- Keep the images in the scratchpad, not in the project.
