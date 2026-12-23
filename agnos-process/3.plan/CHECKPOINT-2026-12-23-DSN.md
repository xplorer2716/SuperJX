# Checkpoint of 2026-12-23, session DSN

What the next session needs and no other document says. It replaces the checkpoint of the end of session MID. The state of
each task is in its plan; the decisions of the owner are in the requirements and ADRs.

## Next
1. PLAN-DSN-001: the tasks that are not done, in the order of its overview.
2. A test on the JX-10 of the owner, before the window (decided by the owner on 2026-12-23): one parameter change sent by
   SysEx, then by NRPN, through real MIDI ports. It needs a small way to send them, still to be written.
3. An ADR on the window, before the plan for FTR-GUI-001. No user interface uses the editing session yet.
4. Approval of ADR-DAW-001 (Proposed), then a prototype in at least two hosts, before the plan for FTR-DAW-001.
5. FTR-STA-001 stays without a plan: the owner does not want its implementation yet.

## Checks on the hardware
The requirements mark theirs "Hardware" or "to be validated on the hardware". In addition:
- **NRPN first** (RQ-MID-003): with different Upper, Lower and control channels and the menu 17 on, send controllers
  99 = 0, 98 = 23, 6 = 64 on the control channel. LPF cutoff of Tone A must move; otherwise try controller 38, then the two
  other channels.
- Whether the JX-10 repeats the edits that it receives (DEC-MID-007).
- A complete bulk dump of a JX-10, for the 48-byte Patch format, hence for the library (RQ-SYX-006).

## Never tried
- Real MIDI ports: long SysEx in both directions, output held by another program, unplugging of an output and of an input
  with one then two instances, closing during a blocked SysEx, list of devices frozen in a host (ADR-MID-001).
- Any host, macOS, a Debug build, compilers other than MSVC.

## Practical notes
- Downloaded sources to reuse for a clean copy (`project-rules.md`): `<root>/build/sources/juce` and
  `<root>/build/core/_deps/catch2-src`.
- A change of a JUCE option or plugin identifier rebuilds JUCE in the `plugin` preset (2 to 3 minutes); `core` takes about
  10 seconds.
- Under the Temp folder, MSBuild may miss a changed source: force the rebuild when testing a fault put in on purpose.
