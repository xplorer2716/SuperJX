# Checkpoint of 2026-12-23, session MID

State of the project at the end of the session on branch `feature/MID` (created from `dev`, not pushed), for the next
session. It follows CHECKPOINT-2026-12-23.md.

## Done
- PLAN-MID-001: TASK-MID-001 to TASK-MID-004, each reviewed by a second agent and tested on a clean copy. The `core` preset
  has 48 tests and the `plugin` preset 62, all passed, 0 skipped.
- PLAN-STA-001: FTR-STA-001, use without a host with a controller input, as in Xplorer. Requirements only; the owner does
  not want its implementation yet.

## In progress: TASK-MID-005 (editing session)
- Code in the worktree `.claude/worktrees/agent-a918f3f1b20e960b7`, not committed: `src/editor/`, `tests/editor/`, one line in
  `CMakeLists.txt`, one block in `tests/CMakeLists.txt`. Its base is `8ab60de`, so it has neither `src/midi_juce` nor the
  later changes of both `CMakeLists.txt`: take the lines, not the files.
- Reviewed once: locking and closing order sound, one defect (an older received value replaced a newer one of the user) and
  weak tests. Its author was correcting 10 points when the session ended; the result is in `HANDOFF.md`, at the root of
  that worktree.
- To do: read `HANDOFF.md`, have the corrections checked by another agent, integrate, run both presets, test a clean copy,
  fill `Verification` and `Assumptions`, commit.
- To write in its `Assumptions`: a change made with the origin `synth` is refused; the inbox holds 4096 messages; a Patch
  change that waits when NRPN is chosen leaves as SysEx with its newest value.

## Next
1. TASK-MID-006: starting sound (RQ-MID-014, DEC-PRM-006), accepted by the owner. Raw values: 99 is 127, 50 is 64, 10 is 13,
   a centred value is 64, C4 is 60.
2. TASK-TON-001, then TASK-PAT-001: same class, so one after the other. A whole sound in the queue and the A+B number need
   `beingSent`, `sent()`, `isNewerToSend()` and `Encoder::encode` to accept more than one parameter. The availability of
   whole Tones and Patches with NRPN (RQ-MID-004) belongs to them.
3. Then: approval of ADR-DSN-001 and ADR-DAW-001 (Proposed), an ADR on the window, a prototype in at least two hosts.

## Decisions of the owner
- Work with a team of agents: each implementation is reviewed by an agent that did not write it, and the model is chosen
  for each task. Commits of the tasks of PLAN-MID-001 are allowed without asking, after a review and a green clean copy.
- One MIDI channel by default, the same for the Upper, Lower and control channels of the JX-10 (RQ-STA-005).
- The limit of a short unplugging that JUCE does not see is accepted (ADR-MID-001).
- Starting sound: neutral saw wave, both Tones heard, never sent by itself (RQ-MID-014).

## Checks on the hardware
- NRPN: with different Upper, Lower and control channels and the menu 17 on, send controllers 99 = 0, 98 = 23, 6 = 64 on the
  control channel. LPF cutoff of Tone A must move; otherwise try controller 38, then the two other channels.
- Real ports, none tried yet: long SysEx in both directions, output held by another program, unplugging of an output and of
  an input with one then two instances, closing during a blocked SysEx, list of devices frozen in a host.
- The points marked "Hardware" in FTR-STA-001, and the bytes `25H` and `2EH` of a Patch.

## Practical notes
- Sources to reuse: `-DFETCHCONTENT_SOURCE_DIR_JUCE=<root>/build/sources/juce` and
  `-DFETCHCONTENT_SOURCE_DIR_CATCH2=<root>/build/core/_deps/catch2-src`. A clean copy takes 2 minutes for `core`, more for `plugin`.
- The worktrees `agent-adf4de4c304076644`, `agent-a6145e3c7291702bf`, `agent-a4c2102056d905b9e` and `agent-a7d6428d9b080e62c`
  are integrated: they can be removed after a last look. `.claude/worktrees/` is not ignored by Git: stage by name.
- Not checked: any host, macOS, a Debug build.
