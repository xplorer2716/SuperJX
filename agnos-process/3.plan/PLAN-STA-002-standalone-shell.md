# PLAN-STA-002: Standalone application shell

## Overview
Application and window of the standalone program made by the project, with a menu bar, without audio, and with its MIDI settings and
the size of its window kept between two runs. The controller input and what depends on it (RQ-STA-001, RQ-STA-002, RQ-STA-005 to RQ-STA-015) stay without a
plan, as the owner decided.

## References
- **Requirements**: RQ-STA-003, RQ-STA-004, RQ-STA-016 to RQ-STA-019, RQ-GUI-014, RQ-MID-005, RQ-DSN-008
- **ADRs**: ADR-STA-001, ADR-GUI-001, ADR-DSN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-STA-002: Replace the standalone window of JUCE
- **Tier**: L
- **Status**: Done
- **Description**: Application without audio, window with the menus MIDI and Options, and the choice of the delay in the relay.
- **Requirement refs**: RQ-STA-016, RQ-STA-017
- **ADR refs**: ADR-STA-001 (DEC-STA-001 to DEC-STA-003), ADR-GUI-001 (DEC-GUI-002, DEC-GUI-005), ADR-DSN-001
- **Acceptance Criteria**: those of RQ-STA-016 and RQ-STA-017.
- **Dependencies**: TASK-GUI-009, TASK-DSN-006
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 271 of 271 passed, `core` 166 of 166, clean copy of `core` 166 of 166, none skipped. Menus, ticks, sizes and choices: `MainMenuTests.cpp`. The real program starts, resizes in its proportions, gives a canvas of 2160 x 1272 at 150 % and closes with exit code 0; images of its window and of the open menu read. No `AudioDeviceManager` in `src`, and none of the audio texts of JUCE in the program. **Not tried**: a computer without an audio device, macOS, a real host, real ports.
- **Assumptions**: Title bar of the system. A size chosen in the menu moves the window back inside the screen. The pause between two messages rests on the tests of the queue (RQ-MID-005).

### TASK-STA-003: Keep the MIDI settings between two runs
- **Tier**: L
- **Status**: Done
- **Description**: MIDI settings as JSON text, restored at the start of the application and saved at each choice, whatever the menu or the key that made it; nothing of it in the plugin.
- **Requirement refs**: RQ-STA-003, RQ-STA-004, RQ-STA-018
- **ADR refs**: ADR-STA-001 (DEC-STA-004, DEC-STA-005), ADR-GUI-001 (DEC-GUI-002)
- **Acceptance Criteria**: those of RQ-STA-003, RQ-STA-004 and RQ-STA-018.
- **Dependencies**: TASK-STA-002
- **Assignee**: AI
- **Verification**: 2026-12-24, `plugin` 278/278, `core` 166/166, clean copy 166/166, none skipped. RQ-STA-003 and RQ-STA-004: `tests/ui/SettingsTests.cpp`, one or more scenarios for each criterion, with simulated ports and a temporary folder; real program: channel 5, NRPN and 50 ms restored after the process was killed, message seen for a damaged file. RQ-STA-018: a plugin created, shown and deleted chooses no port (test); `settings.json` is in the binary of the application and not in that of the VST3. Not tried: real ports, macOS, a real host, the message for a folder that cannot be written in the real program.
- **Assumptions**: A saved delay is accepted from 20 ms, since a shorter one can freeze a JX-10 (FACT-GBM-023), to 1000 ms. A port that fails to open when it is chosen is still the choice, and is saved. A port found by its name takes its new identifier, written at the next choice. Unknown keys are ignored; a file above 64 KiB is refused.

### TASK-STA-004: Keep the window size between two runs
- **Tier**: L
- **Status**: Done
- **Description**: Width of the canvas saved in the settings file of the application, and given to the window at the start within the limits of the screen.
- **Requirement refs**: RQ-STA-019, RQ-STA-004, RQ-STA-018
- **ADR refs**: ADR-STA-001 (DEC-STA-006, DEC-STA-005)
- **Acceptance Criteria**: those of RQ-STA-019.
- **Dependencies**: TASK-STA-003
- **Assignee**: AI
- **Verification**: 2026-12-24, `plugin` 280/280, `core` 166/166, clean copy 166/166, none skipped. Each criterion: scenario "The size of the window is kept beside the MIDI settings" of `SettingsTests.cpp`, with a chosen screen and a temporary file. Real program: resized to 1201 x 707 of canvas, stopped by the system 1.2 s later, then started again at the same size; no file written at a start without a choice; exit code 0. **Not tried**: several screens, a screen with a scale other than 100 %, macOS.
- **Assumptions**: The place of the window is not kept. A wrong size refuses the whole file, MIDI settings included, as RQ-STA-004 does for any wrong value.
