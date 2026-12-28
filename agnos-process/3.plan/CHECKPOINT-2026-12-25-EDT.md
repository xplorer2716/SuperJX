# Checkpoint of 2026-12-25, third session EDT

What the next session needs and no other document says. It replaces that of the second session EDT. The state of each task is in
its plan; the decisions of the owner are in the requirements and ADRs.

## State
- The pull request 4 was merged into `dev` on 2026-12-25. The pull request 5, from `feature/EDT` to `dev`, holds what was done
  since; it was open at the end of the session. The owner does not want it to be watched.
- Done: TASK-BLD-003 to TASK-BLD-005, TASK-DSN-011, TASK-DSN-012, TASK-DSN-014 to TASK-DSN-016, TASK-GUI-014, TASK-PRC-003, TASK-PRC-004,
  TASK-CIN-001, TASK-DOC-001. Last results: `plugin` 292 tests on Windows and Linux, `core` 174 on Linux, none skipped.
- The plugin saves nothing in the project yet (ADR-DAW-001).

## Going on in the cloud
- The process needs the AGNOS plugin: `agnos@agnos-marketplace`, from `https://github.com/spashx/agnos-marketplace.git`. The
  repository does not declare it: install it first, or `CLAUDE.md` asks to stop.
- `agnos-process/_sessionstate/session.yaml` is not versioned: start a session, which writes it again.
- Both presets build on Linux. Skills of the project: `linux-checks` (tests, clean copy, captures), `code-analysis` (Cppcheck).
  They need `xvfb`, ImageMagick, `xdotool`, `cppcheck` and the packages listed in `CONTRIBUTING.md`.
- MSVC is checked by GitHub at each push that changes more than documents. A new push cancels the check in progress.
- Not possible there: the trial on the JX-10, the measure of RQ-GUI-016, and any look at the real window on Windows.
- Way of working asked by the owner: very short messages, in French; the files in English; nothing more elaborate than needed.
  Agents only for work that is really parallel or for the review of risky code, with a model chosen for each.

## Waiting for the owner
Two tasks are written and tested, but stay In Progress until the owner has done their last criterion:
1. **TASK-GUI-005, trial on the JX-10**: move controls on both sides, each side must follow the other. Everything done since
   was only tried with simulated ports.
2. **TASK-GUI-007, measure of RQ-GUI-016** (100 ms for 95 % of the changes): with the screen in use, run
   `build/plugin/tools/window_timing/Release/superjx_window_timing.exe` for a minute, without covering its window. On the
   unattended virtual machine it answered that it cannot measure: an empty window was drawn about 4 times per second.

Questions:
- The main display does not react to the pointer, although a double click on it starts the entry of the name of the Patch.
  Section 4 of FTR-DSN-001 lists the hover for "names and connection state". Must its edge be lit too?
- One step of the alpha dial goes to the next value that the JX-10 shows (0 to 99), not to the next one of the MIDI range (0 to
  127). Is it what the owner expects?
- The dial is drawn as unavailable until a first parameter is moved in the window. Is it clear enough?
- Do the menus MIDI and Options hold every option that the owner wants?
- Expected values of the tests taken from a requirement or from the mockup, never from a guess: this rule was proposed for
  `project-rules.md` and not chosen in this session.

- Is AGNOS mandatory for every contribution, as `README.md` and `CONTRIBUTING.md` say, or only for those made with an AI
  assistant, as in the Xplorer editor?
- When must the point of a cell mark an edited value? The display can light it, but no requirement says when (put off by the owner).

## Before the repository becomes public
- The owner will reduce `agnos-process/0.facts/` to its key elements. Deleted files stay in the history of Git, which must be
  rewritten, at least for the photographs marked "WOLF".
- `SECURITY.md` leads to the private reporting of GitHub: check that it is enabled.

## Tasks proposed for the next session
1. What the trial on the JX-10 shows.
2. TASK-CIN-002: once the workflow is on `dev`, start Linux, then macOS, by hand. macOS was never compiled.
3. ADR-DAW-001, approved by the owner on 2026-12-24: a prototype, then the plan for FTR-DAW-001. The owner chose its two hosts:
   **FL Studio**, which does not handle SysEx, and **Cubase**, which does (both said by the owner, to be confirmed by the trial).
   Both must behave in the same way, since the plugin opens the MIDI ports itself. Requirements and task are to be written first.
   The prototype can be coded in the cloud, but both trials need the owner's computer.

Of FTR-STA-001, only the menu bar and the saved settings were asked for (PLAN-STA-002). The rest, such as the controller input and
the assignments, has no plan: the owner does not want it yet.

## Agreements of the owner in session EDT, to be confirmed for the next one
- New tokens without asking when their value is that of the mockup, with their row in FTR-DSN-001 in the same commit; any other
  value is submitted to the owner.
- Requirements, decisions and tasks written and committed before any implementation is handed to an agent.
- What is made for the application must respect the constraints of a plugin when a host runs SuperJX.
- One commit for each finished and tested task on the session branch, without asking. The push to
  `feature/EDT` was allowed for this session: ask again before another push or pull request.

## Checks on the hardware
The requirements mark theirs "Hardware" or "to be validated on the hardware". In addition:
- Choice of a Patch from SuperJX (RQ-SYX-005): PGR message, then program change on the control channel, with the normal
  display of the JX-10, not its edit mode (FACT-HWT-135). NRPN for both Tones at once (RQ-MID-003).
- For the library: compare a Patch of a file with that of the JX-10 by parameter, not by bytes, since the sizes can differ.
- A complete bulk dump of a JX-10, for the 48-byte Patch format, hence for the library (RQ-SYX-006).

## Never tried
- Real MIDI ports beyond the hardware check, which worked with single sounds (at most 67 bytes) in both directions: bulk dump,
  output held by another program, unplugging of an output and of an input
  with one then two instances, closing during a blocked SysEx, list of devices frozen in a host (ADR-MID-001).
- Keyboard focus in a real window or host: entry of a name, Tab key, arrows on the dial. The tests give the keys to the
  components.
- Dial with a real mouse, wheel or touchpad.
- Restoration of real ports at the start, and the message for a settings folder that cannot be written.
- The size of the window with several screens, or with a screen scale other than 100 %.
- The program on a computer without any audio device.
- Any host, macOS, a Debug build of the plugin.

## Practical notes
- Downloaded sources to reuse for a clean copy (`project-rules.md`): `<root>/build/sources/juce` and
  `<root>/build/core/_deps/catch2-src`.
- The checks of a task are quicker side by side: `plugin`, `core` and the clean copy together take about one minute.
- The clean copy is taken from the index: stage every file of the task first, FTR-DSN-001 included.
- A value of the user that waits to be sent wins over a received one (RQ-MID-006, RQ-MID-007): a test that receives a value must
  not have changed the same one before.
- `juce::Path::isEmpty()` stays true until a first line: it does not tell whether the path was started.
- `Component::setEnabled()` asks for no drawing: each component does it in `enablementChanged()`.
- The owner's private photographs marked "WOLF" must leave the Git history before any publication of the repository.
- `docs/mockup/superjx-window-v2-garde-tout.svg` belongs to the owner and is not versioned: leave it as it is.
- Under the Temp folder, MSBuild may miss a changed source: force the rebuild when testing a fault put in on purpose.
- The errors that the editor shows on new C++ files ("file not found") come from its missing include paths, not from the code.
