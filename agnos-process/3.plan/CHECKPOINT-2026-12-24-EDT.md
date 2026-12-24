# Checkpoint of 2026-12-24, end of the second session EDT

What the next session needs and no other document says. It replaces that of the first session EDT. The state of each task is in
its plan; the decisions of the owner are in the requirements and ADRs.

## State
- Branch `feature/EDT`, from `dev`, not pushed.
- Done: TASK-PRC-002, TASK-GUI-006, TASK-GUI-008 to TASK-GUI-013, TASK-DSN-006, TASK-STA-002, TASK-STA-003. Last results:
  `plugin` 278 tests, `core` 166, all passed, none skipped.
- The window is complete: both Tones, Patch, names, commands, envelopes, waves of the LFOs and alpha dial.
- The standalone program has a menu bar (MIDI, Options), no audio, and keeps its MIDI settings in `SuperJX/settings.json`. The
  plugin has none of this (RQ-STA-018), and saves nothing in the project yet (ADR-DAW-001).
- Program to look at: `build/plugin/src/plugin/SuperJX_artefacts/Release/Standalone/SuperJX.exe`.

## Waiting for the owner
Three tasks are written and tested, but stay In Progress until the owner has done their last criterion:
1. **TASK-GUI-005, trial on the JX-10**: move controls on both sides, each side must follow the other. Everything done since
   was only tried with simulated ports.
2. **TASK-GUI-007, measure of RQ-GUI-016** (100 ms for 95 % of the changes): with the screen in use, run
   `build/plugin/tools/window_timing/Release/superjx_window_timing.exe` for a minute, without covering its window. On the
   unattended virtual machine it answered that it cannot measure: an empty window was drawn about 4 times per second.
3. **TASK-DSN-007, comparison with the mockup**: run
   `build/plugin/tools/component_sheet/Release/superjx_component_sheet.exe <folder>`, then compare `component-sheet-100.png` with
   `docs/mockup/superjx-window-v2.svg`.

Questions:
- The main display does not react to the pointer, although a double click on it starts the entry of the name of the Patch.
  Section 4 of FTR-DSN-001 lists the hover for "names and connection state". Must its edge be lit too?
- One step of the alpha dial goes to the next value that the JX-10 shows (0 to 99), not to the next one of the MIDI range (0 to
  127). Is it what the owner expects?
- The dial is drawn as unavailable until a first parameter is moved in the window. Is it clear enough?
- Do the menus MIDI and Options hold every option that the owner wants?
- Must the program also keep the size of its window? Only the MIDI settings are kept today.
- Expected values of the tests taken from a requirement or from the mockup, never from a guess: this rule was proposed for
  `project-rules.md` and not chosen in this session.

## Tasks proposed for the next session
1. What the trial on the JX-10 shows.
2. The look: TASK-DSN-011 (display) and TASK-DSN-012 (colours of the parameter columns). The grain of the panel is weaker
   than on the mockup.
3. Approval of ADR-DAW-001 (Proposed), then a prototype in at least two hosts, before the plan for FTR-DAW-001.

Of FTR-STA-001, only the menu bar and the saved settings were asked for (PLAN-STA-002). The rest, such as the controller input and
the assignments, has no plan: the owner does not want it yet.

## Agreements of the owner in session EDT, to be confirmed for the next one
- New tokens without asking when their value is that of the mockup, with their row in FTR-DSN-001 in the same commit; any other
  value is submitted to the owner.
- Requirements, decisions and tasks written and committed before any implementation is handed to an agent.
- What is made for the application must respect the constraints of a plugin when a host runs SuperJX.
- One commit for each finished and tested task on the session branch, without asking; no push.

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
- The program on a computer without any audio device.
- Any host, macOS, a Debug build, compilers other than MSVC.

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
