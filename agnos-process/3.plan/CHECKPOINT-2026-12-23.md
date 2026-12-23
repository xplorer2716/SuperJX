# Checkpoint of 2026-12-23

State of the project at the end of the session on branch `feature/IDX` (not pushed), for the next session.

## Done
- PLAN-IDX-001 and PLAN-IDX-002: TASK-IDX-001 to TASK-IDX-008, index of the source facts and its search.
- PLAN-BLD-001: TASK-BLD-001, TASK-BLD-002, TASK-PRM-001, TASK-SYX-001, TASK-SYX-002. 25 tests pass, 0 skipped.

## Next
- PLAN-MID-001: TASK-MID-001 to TASK-MID-005, TASK-TON-001, TASK-PAT-001. All Not Started. The owner chose to run them in
  another session; ADR-MID-001 is Accepted.
- Then: approval of ADR-DSN-001 and ADR-DAW-001 (Proposed), an ADR on the window before its code, a prototype in at least
  two hosts before the plan for FTR-DAW-001.

## Decisions of the owner
- Displayed values follow the scales of the JX-10 display (RQ-PRM-006); Tone A on the left, Tone B on the right (RQ-GUI-001).
- The A+B link gives the same value to both Tones (RQ-TON-003); the synthesizer has ROM 3.14 or 3.15.
- Company name `Xplorer`, product name `SuperJX`. The codes `Xplr` and `Sjxe` and the bundle identifier can still change
  until a version is published (TASK-BLD-002).
- Fluorescent display to refine later, with the PG-8X as a model to look at.

## Blockers and checks on the hardware
- A complete bulk dump of a JX-10 is needed for the 48-byte Patch format, hence for the library.
- To check on a JX-10: rounding of the displayed values, length of the PGR message, echo of received edits, `33H` and `34H`
  outside the Patch message, NRPN channel and data controller. Menu 51 must be OFF or 1 (FACT-VEC-298).
- Not checked: any host, macOS.

## Practical notes
- `build/` is not versioned. `build/sources/juce` holds a clone of JUCE 9.0.7: a new build folder can reuse it with
  `-DFETCHCONTENT_SOURCE_DIR_JUCE=<path>`, and Catch2 likewise with `-DFETCHCONTENT_SOURCE_DIR_CATCH2=<path>`.
- A change of a JUCE option or plugin identifier rebuilds JUCE in the `plugin` preset (about 2 to 3 minutes); the `core`
  preset takes about 10 seconds.
- `.gitignore` excludes every folder named `build`: never give this name to a source or test folder.
