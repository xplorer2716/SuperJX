# PLAN-BLD-002: Versioned program delivery

## Overview
Version derived from the commit, About window and GitHub releases, at the level of Xplorer (owner, 2026-12-28). The comparison is in
ADR-CIN-002. The order lets each step be tried on this computer before anything runs on GitHub; the workflows come last, since
each push will then start six of them.

## References
- **Requirements**: RQ-BLD-002, RQ-BLD-009 to RQ-BLD-013, RQ-CIN-001 to RQ-CIN-013, RQ-DSN-013, RQ-GUI-014, RQ-GUI-022, RQ-GUI-023, RQ-STA-016
- **ADRs**: ADR-BLD-002, ADR-CIN-002, ADR-GUI-002, ADR-DSN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-BLD-007: Derive the product version
- **Tier**: L
- **Status**: Done
- **Description**: Script `resolve-version` with its tests, CMake variables, generated version source and Windows resource file.
- **Requirement refs**: RQ-BLD-009, RQ-BLD-010
- **ADR refs**: ADR-BLD-002 (DEC-BLD-007, DEC-BLD-008, DEC-BLD-009)
- **Acceptance Criteria**: those of RQ-BLD-009, and of RQ-BLD-010 except the About window; and, Given the VST3 validator, When it reads a plugin with a delivery version, Then it succeeds.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Tests seen failing before the code: 17 checks of the script and 1 scenario of the build files; those of the plugin could not be compiled yet. Then, with the version `2026.12.28-1740-preprod`, `plugin` 390 of 390, the VST3 validator included; both Windows files carry `2026.12.28.1740` and the full form. Back to `0.0.0.0-local` in the same folder: both files follow. `core` 219 of 219, and 219 of 219 in a clean copy. None skipped. Not run: Cppcheck, ShellCheck and `actionlint`, absent from this computer; the script on macOS and Linux (TASK-CIN-006).
- **Assumptions**: The full form ends with `-local` when the script gets no reference, as for a build by hand.

### TASK-BLD-008: Link the static Windows runtime
- **Tier**: M
- **Status**: Done
- **Description**: Static runtime for all the targets, in Debug and in Release.
- **Requirement refs**: RQ-BLD-013
- **ADR refs**: ADR-BLD-002 (DEC-BLD-011)
- **Acceptance Criteria**: those of RQ-BLD-013; and, Given both configurations, When all the tests run, Then they pass.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: Both "Windows imports" tests seen failing (MSVCP140.DLL), then passed. Release 392/392, Debug 392/392, `core` in a clean copy passed; 0 skipped. Start on a computer without the runtime: not tried, the imports stand for it. Cppcheck not installed.
- **Assumptions**: Debug was never built here: a failed assertion of JUCE found by it gets its own task if its correction is larger than Tier S. None failed; two faults of the tests seen only in Debug were corrected here: parameters read before `main()`, and code after `FAIL`.

### TASK-BLD-009: Generate the component inventory
- **Tier**: M
- **Status**: Done
- **Description**: SPDX template, versions of the components in one place of the build files, embedded result, test against `DEPENDENCIES.md`.
- **Requirement refs**: RQ-BLD-006, RQ-BLD-011
- **ADR refs**: ADR-BLD-002 (DEC-BLD-010)
- **Acceptance Criteria**: those of RQ-BLD-011.
- **Dependencies**: TASK-BLD-007
- **Assignee**: AI
- **Verification**: Tests seen failing, then passed: same components, versions and licences as the three tables of `DEPENDENCIES.md`, date and version of the commit only; the text in the plugin is the file of the build. The comparison of two builds of the continuous integration waits for TASK-CIN-005.
- **Assumptions**: The components of the tests are in the inventory, as RQ-BLD-011 asks, with a comment that says so.

### TASK-BLD-010: Draw the program icon
- **Tier**: M
- **Status**: Done
- **Description**: SVG drawing in the look of the window, its PNG, and its use by JUCE. The owner approves the drawing before it is used.
- **Requirement refs**: RQ-BLD-012
- **ADR refs**: ADR-BLD-002 (DEC-BLD-012), ADR-DSN-001
- **Acceptance Criteria**: those of RQ-BLD-012.
- **Dependencies**: None
- **Assignee**: AI, except the approval of the drawing
- **Verification**: "Windows icon" seen failing (difference 93, at most 12), then passed on `SuperJX.exe`; looked at in 16, 32 and 256 pixels. The owner approved the drawing (variant A) on 2026-12-28. Window icon on Linux and file icon on macOS: not tried, no such system here.
- **Assumptions**: The VST3 bundle has the icon too, since JUCE sets it for all the formats.

### TASK-DSN-017: Refine the wordmark letters
- **Tier**: M
- **Status**: Done
- **Description**: New ends of the R and of the J in `Wordmark.cpp`, and `drawWordmark()` that receives its place, for the editor window and the About window. Defect seen by the owner on 2026-12-28.
- **Requirement refs**: RQ-DSN-013, RQ-GUI-022
- **ADR refs**: ADR-DSN-001, ADR-GUI-002 (DEC-GUI-011)
- **Acceptance Criteria**: Given the wordmark at 100 % and at 200 %, When the owner looks at it, Then they accept the R and the J; and, Given the wordmark drawn at two places, When both drawings are compared, Then they are the same.
- **Dependencies**: None
- **Assignee**: AI, except the look of the owner
- **Verification**: Shape test seen failing (8 checks), then passed; same pixels at two places. `plugin` 406/406, 0 skipped. The owner chose the letters (variant A) on 2026-12-28.
- **Assumptions**: The mockup file is not changed. The picture of the README is made again on Linux, with TASK-DOC-007.

### TASK-GUI-016: Add the About window
- **Tier**: L
- **Status**: Done
- **Description**: About and dependencies windows, inventory reader, menu Help, entry in the menu of the connection state.
- **Requirement refs**: RQ-GUI-014, RQ-GUI-022, RQ-GUI-023, RQ-STA-016, RQ-BLD-010
- **ADR refs**: ADR-GUI-002, ADR-DSN-001
- **Acceptance Criteria**: those of RQ-GUI-022 and RQ-GUI-023.
- **Dependencies**: TASK-BLD-007, TASK-BLD-009, TASK-DSN-017
- **Assignee**: AI, except the trial in a host
- **Verification**: Tests of the click on the background seen failing, then passed; those of the menus and of the windows were written before the code. Release 406/406, Debug 406/406, `core` in a clean copy 221/221, 0 skipped. Both windows looked at in captures. 2026-12-29: the owner reports the trial in a host and the address opened in the browser done and correct.
- **Assumptions**: Background `surface.panelDark` in place of `surface.panel`, whose contrast with the addresses is 3.6 (RQ-DSN-011). RQ-STA-018 forbade any window of its own to the plugin: the two windows asked for by the user are excepted, by the choice of the owner. The list shows the websites as texts.

### TASK-CIN-004: Write the delivery actions
- **Tier**: L
- **Status**: Done
- **Description**: The five local actions: version, build, archive, publication with its notes, macOS capture.
- **Requirement refs**: RQ-CIN-004, RQ-CIN-005, RQ-CIN-008, RQ-CIN-010 to RQ-CIN-013, RQ-BLD-010
- **ADR refs**: ADR-CIN-002 (DEC-CIN-011, DEC-CIN-013, DEC-CIN-015, DEC-CIN-016)
- **Acceptance Criteria**: Given the commands of the actions for Windows, When they are run on this computer without publishing, Then the archive has the content of RQ-CIN-010; and, Given `actionlint` and ShellCheck, When they read the files, Then there is no finding.
- **Dependencies**: TASK-BLD-007, TASK-BLD-008, TASK-BLD-010
- **Assignee**: AI
- **Verification**: Tests of both scripts seen failing, then passed (0 failure), with a false `gh`. Archive made from the real Windows programs: `LICENSE`, `SuperJX.exe`, `SuperJX.vst3` only. AppImage made by the real `appimagetool` in WSL, with a small program in place of SuperJX, and started. ShellCheck 0.12.0: no finding in the 5 scripts. Commands of macOS: not run before TASK-CIN-006. `actionlint` reads the workflows only: run in TASK-CIN-005.
- **Assumptions**: `*.sh` keep the end of line of Linux on every system (`.gitattributes`): Bash would refuse them on the Windows computers of GitHub.

### TASK-CIN-005: Generate the delivery workflows
- **Tier**: L
- **Status**: Done
- **Description**: Generator with its 15 files, `cut-deployment`, `linux-headless-release`, removal of `ci.yml`, and `IntegrationWorkflowTests.cpp` written again for the amended requirements.
- **Requirement refs**: RQ-CIN-001 to RQ-CIN-009, RQ-CIN-012, RQ-CIN-013
- **ADR refs**: ADR-CIN-002 (DEC-CIN-010, DEC-CIN-012, DEC-CIN-014, DEC-CIN-015, DEC-CIN-017)
- **Acceptance Criteria**: Given the tests, When a generated file is changed by hand, an action is given by a tag or a canary gets the right to write, Then one fails; and, Given `actionlint`, When it reads the files, Then there is no finding.
- **Dependencies**: TASK-CIN-004
- **Assignee**: AI
- **Verification**: Tests seen failing (12 of 12), then passed. Right to write in a canary, action given by a tag, file changed by hand: each refused. `actionlint` 1.7.12 on the 17 workflows and ShellCheck on the 10 commands of the actions: no finding. Clean copy of `core`: 228 of 228, 0 skipped; the first one failed, since `.gitignore` hid `build-app`, corrected. Nothing run on GitHub before TASK-CIN-006.
- **Assumptions**: The tests of ADR-CIN-001 change because their requirements change, not to make them pass. One new test was wrong and was corrected: it counted steps among the ignored files. Configuring the tests now needs Python 3.

### TASK-DOC-007: Document the release procedure
- **Tier**: M
- **Status**: Done
- **Description**: `README.md` (download, installation, first start), `CONTRIBUTING.md` (streams, cut of a release, secret), `AGENTS.md` and `CHANGELOG.md` (version scheme), `SECURITY.md`, `docs/architecture.md`.
- **Requirement refs**: RQ-DOC-001, RQ-DOC-004, RQ-DOC-006, RQ-BLD-009, RQ-CIN-009
- **ADR refs**: ADR-BLD-002, ADR-CIN-002, ADR-GUI-002
- **Acceptance Criteria**: Given `CONTRIBUTING.md`, When the owner follows it, Then a release is cut without any other help; and, Given `check_document.py`, When it reads `docs/architecture.md`, Then there is no fault.
- **Dependencies**: TASK-GUI-016, TASK-CIN-005
- **Assignee**: AI
- **Verification**: `check_document.py`: no fault. The 16 Mermaid diagrams drawn by Edge without a fault, the new one and the view of the window looked at. Links and anchors of the 5 documents followed: none broken. The procedure of `CONTRIBUTING.md` is followed for real by the owner in TASK-CIN-006.
- **Assumptions**: The form of a bug report asks for the version of the About window. `traceability.py` now reads the local actions. The picture of the README still shows the earlier wordmark: making it again moves the real pointer, so the owner is asked first.

### TASK-CIN-007: Limit the storage of the run archives
- **Tier**: L
- **Status**: Done
- **Description**: Retention of 7 days in the steps that keep a file with a run, written by the generator.
- **Requirement refs**: RQ-CIN-001, RQ-CIN-013
- **ADR refs**: ADR-CIN-002 (DEC-CIN-018)
- **Acceptance Criteria**: Given the workflows, When each step that keeps a file is read, Then it has a retention of 7 days.
- **Dependencies**: TASK-CIN-005
- **Assignee**: AI
- **Verification**: Test seen failing (12 files), then passed. `actionlint`: no finding. Clean copy of `core`: 228 of 228, 0 skipped.
- **Assumptions**: None

### TASK-DOC-008: Correct the status of the program
- **Tier**: M
- **Status**: Done
- **Description**: The README no longer calls the program experimental, says with what it was tested, and shows the present window.
- **Requirement refs**: RQ-DOC-001, RQ-DOC-002
- **ADR refs**: None
- **Acceptance Criteria**: those of RQ-DOC-001 and RQ-DOC-002.
- **Dependencies**: TASK-DOC-007
- **Assignee**: AI
- **Verification**: "Experimental" is left in no document of the project. Picture made by `picture.ps1` from the Release program and looked at: the menu "Help" was missing. The state agrees with the trials written in the plans (TASK-DAW-003, PLAN-SYC-001) and with the second canary for macOS and Linux. `check_document.py`: no fault. No code changed.
- **Assumptions**: The status comes from the owner (2026-12-28). The advice to back up the memory stays, since SuperJX does not do it.

### TASK-DOC-009: Adapt the issue forms
- **Tier**: M
- **Status**: Done
- **Description**: Forms "Bug report" and "Feature request" with the questions and the examples of SuperJX, after those of the Xplorer editor.
- **Requirement refs**: RQ-DOC-001
- **ADR refs**: None
- **Acceptance Criteria**: Given a user with a problem or a wish, When a form is filled in, Then the version, the system, the synthesizer and the part concerned are known; and, Given a push that changes the forms only, When it is received, Then no check starts.
- **Dependencies**: TASK-DOC-007
- **Assignee**: AI
- **Verification**: Files read as YAML and checked against the rules of the forms. No check started by the branch `docs/issue-forms` nor by its pull request. Display on GitHub: to be looked at once on `dev`.
- **Assumptions**: The forms existed, with general examples. The third one, "Documentation", stays as it was.

### TASK-DOC-010: Remove the version typed in the changelog
- **Tier**: M
- **Status**: Done
- **Description**: The release procedure no longer asks for a version in `CHANGELOG.md`, which holds none.
- **Requirement refs**: RQ-BLD-009, RQ-CIN-009, RQ-CIN-011
- **ADR refs**: ADR-BLD-002, ADR-CIN-002
- **Acceptance Criteria**: Given the procedure of `CONTRIBUTING.md`, When a release is cut, Then nobody types a version.
- **Dependencies**: TASK-DOC-007
- **Assignee**: AI
- **Verification**: `[Unreleased]` is left in no document in use. The notes of a release are already written from the commits, as in Xplorer, which has no changelog. No code changed.
- **Assumptions**: The version comes from the merge commit: a version written before it could not be right.

### TASK-CIN-006: Check the deliveries on GitHub
- **Tier**: M
- **Status**: Done
- **Description**: Follow the first canary, preprod and prod runs, correct what the three systems refuse, and replace the estimated prices of ADR-CIN-002 by the real ones.
- **Requirement refs**: RQ-CIN-001 to RQ-CIN-013, RQ-BLD-010, RQ-BLD-013
- **ADR refs**: ADR-CIN-002
- **Acceptance Criteria**: those of RQ-CIN-001, RQ-CIN-003, RQ-CIN-008, RQ-CIN-009, RQ-CIN-011 and RQ-CIN-013, seen on GitHub; and, Given the archive of each system, When its program is started, Then its window opens.
- **Dependencies**: TASK-CIN-005, TASK-DOC-007
- **Assignee**: AI, except the secret `CUT_DEPLOYMENT`, the merges and the start of `cut-deployment` (owner)
- **Verification**: First canary, 2026-12-28 (413bd08): the code compiles on the three systems, GCC 11 included, but the six workflows failed in the tests. Corrected: raw strings that Visual Studio 2022 misreads inside `CHECK`; exact comparison of smoothed edges in the test of the wordmark (1 pixel on macOS, 11 on Linux); menu bar that JUCE makes once for each process on macOS, whereas the tests start JUCE several times; assertion of JUCE on the options of the font. Then, on Windows: 413 of 413 in Release and in Debug, clean copy of `core` 228 of 228, 0 skipped. Second canary (5113cfa): all the tests pass on macOS and Linux, and their archives are made; not kept, since the storage of the account is full (856 MB of another private repository). On Windows, one test failed: it used `unzip`, absent there, replaced by CMake (clean copy 228 of 228). Third canary (13551a3): the six workflows succeed, the six archives hold what RQ-CIN-010 asks, and SuperJX shows its window on macOS (picture looked at). In the pull request, Windows and Linux succeed; GitHub had no macOS computer free, started again. Then seen on GitHub: pre-release 2026.12.28-2247-preprod, made by the six preprod workflows, and release 2026.12.28-2353, made by the three prod ones after `cut-deployment`, with its three archives; all succeeded. 2026-12-29: the owner reports the task done and correct, start of the programs included. Real price: none, the repository being public (ADR-CIN-002).
- **Assumptions**: The test of the wordmark now accepts a difference of 8 out of 255 on the edges, which nobody sees: it still refuses a shift of a quarter of a pixel (612 pixels, up to 64).
