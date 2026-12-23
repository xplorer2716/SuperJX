# Checkpoint of 2026-12-23, end of session MID

State of the project on branch `feature/MID` (created from `dev`, not pushed), for the next session. It replaces the
earlier checkpoints, whose work is done.

## Done
- PLAN-IDX-001, PLAN-IDX-002: index of the source facts and its search.
- PLAN-BLD-001: project, plugin and standalone targets, parameter descriptions, SysEx messages.
- PLAN-MID-001: all 8 tasks, each reviewed by a second agent and tested on a clean copy. The `core` preset has 108 tests
  and the `plugin` preset 122, all passed, 0 skipped. No user interface uses the editing session yet.
- PLAN-STA-001: FTR-STA-001, requirements only; the owner does not want its implementation yet.

## Next
1. Approval of ADR-DSN-001 and ADR-DAW-001 (Proposed).
2. An ADR on the window before its code; a prototype in at least two hosts before the plan for FTR-DAW-001.

## Decisions of the owner
- Displayed values follow the scales of the JX-10 display (RQ-PRM-006); Tone A on the left, Tone B on the right (RQ-GUI-001).
- The A+B link gives the same value to both Tones (RQ-TON-003); the synthesizer has ROM 3.14 or 3.15.
- Company name `Xplorer`, product name `SuperJX`. The codes `Xplr` and `Sjxe` and the bundle identifier can still change
  until a version is published (TASK-BLD-002).
- Fluorescent display to refine later, with the PG-8X as a model to look at.
- One MIDI channel by default, the same for the Upper, Lower and control channels of the JX-10 (RQ-STA-005).
- The limit of a short unplugging that JUCE does not see is accepted (ADR-MID-001).
- Starting sound: neutral saw wave, both Tones heard, never sent by itself (RQ-MID-014).
- Work with a team of agents: each implementation is reviewed by an agent that did not write it, and the model is chosen
  for each task.

## Blockers and checks on the hardware
- A complete bulk dump of a JX-10 is needed for the 48-byte Patch format, hence for the library.
- NRPN first: with different Upper, Lower and control channels and the menu 17 on, send controllers 99 = 0, 98 = 23,
  6 = 64 on the control channel. LPF cutoff of Tone A must move; otherwise try controller 38, then the two other channels.
- To check on a JX-10: rounding of the displayed values, length of the PGR message, echo of received edits, `33H` and `34H`
  outside the Patch message, the bytes `25H` and `2EH` of a Patch, the points marked "Hardware" in FTR-STA-001. Menu 51
  must be OFF or 1 (FACT-VEC-298).
- Real ports, none tried yet: long SysEx in both directions, output held by another program, unplugging of an output and of
  an input with one then two instances, closing during a blocked SysEx, list of devices frozen in a host.
- Not checked: any host, macOS, a Debug build, compilers other than MSVC.

## Practical notes
- `build/` is not versioned. Sources to reuse: `-DFETCHCONTENT_SOURCE_DIR_JUCE=<root>/build/sources/juce` and
  `-DFETCHCONTENT_SOURCE_DIR_CATCH2=<root>/build/core/_deps/catch2-src`.
- A change of a JUCE option or plugin identifier rebuilds JUCE in the `plugin` preset (2 to 3 minutes); `core` takes about
  10 seconds. Under the Temp folder, MSBuild may miss a changed source: force the rebuild of a test of a fault.
- `.gitignore` excludes every folder named `build`: never give this name to a source or test folder.
- The agent worktrees in `.claude/worktrees/` are all integrated and can be removed. `.claude/worktrees/` is not ignored by
  Git: stage by name.
