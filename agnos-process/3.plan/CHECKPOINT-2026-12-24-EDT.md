# Checkpoint of 2026-12-24, end of session EDT

What the next session needs and no other document says. It replaces that of the session DSN. The state of
each task is in its plan; the decisions of the owner are in the requirements and ADRs.

## Next
1. **TASK-GUI-005** (PLAN-GUI-001), then stop for the first trial by the owner on the JX-10, in the standalone program. The
   order of the tasks after it is in the overview of the plan.
   - A draft is in the working folder of the owner's computer, **neither compiled, nor tested, nor committed**:
     `src/plugin/ui/ParameterControl.*`, `src/plugin/ui/ToneColumn.*`, `tests/ui/ToneColumnTests.cpp`.
   - Still to add: the files in both `CMakeLists.txt`; `Canvas::column(target)` and both columns on the canvas;
     `EditorWindow::soundChanged()`, empty today, which must give the change to the columns; the tokens
     `layout.letterInset` 9, `layout.letterOffset` 13, `layout.nameInset` 12 and `size.letterPlate` 28, values of the mockup,
     with their rows in FTR-DSN-001.
2. The window was never looked at on a screen by the agent, nor compared with the mockup: panel, connection state and menu of
   the ports are to be judged by the owner. Sliders, selectors and the dial are drawn, but not yet in the window.
3. TASK-GUI-006: the steps of the chromatic shift are in the order of their raw values (0 to +24, then the negative ones).
   A slider needs them in the order of the shift, since its middle is its zero (RQ-GUI-003).
4. TASK-GUI-008: `EDITOR_WANTS_KEYBOARD_FOCUS` is FALSE in `src/plugin/CMakeLists.txt`; the entry of names needs the keyboard.
5. After the functional work: TASK-DSN-011 (look of the display) and TASK-DSN-012 (colours of the parameter columns).
6. Approval of ADR-DAW-001 (Proposed), then a prototype in at least two hosts, before the plan for FTR-DAW-001.
7. FTR-STA-001 stays without a plan: the owner does not want its implementation yet.

## Agreements of the owner in session EDT, to be confirmed for the next one
- New tokens without asking when their value is that of the mockup, with their row in FTR-DSN-001 in the same commit; any other
  value is submitted to the owner.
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
- Any host, macOS, a Debug build, compilers other than MSVC.

## Practical notes
- Downloaded sources to reuse for a clean copy (`project-rules.md`): `<root>/build/sources/juce` and
  `<root>/build/core/_deps/catch2-src`.
- A change of a JUCE option or plugin identifier rebuilds JUCE in the `plugin` preset (2 to 3 minutes); `core` takes about
  10 seconds.
- The owner's private photographs marked "WOLF" must leave the Git history before any publication of the repository.
- `docs/mockup/superjx-window-v2-garde-tout.svg` belongs to the owner and is not versioned: leave it as it is.
- Under the Temp folder, MSBuild may miss a changed source: force the rebuild when testing a fault put in on purpose.
- The checks of a task are quicker side by side: `plugin`, `core` and the clean copy together take about 2 minutes.
