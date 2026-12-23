# Checkpoint of 2026-12-23, session DSN

What the next session needs and no other document says. It replaces the checkpoint of the end of session MID. The state of
each task is in its plan; the decisions of the owner are in the requirements and ADRs.

## Next
1. PLAN-DSN-001: the tasks that are not done, in the order of its overview.
2. A short test on the JX-10 of the owner, before the window: sending of whole Patches (see below). The first test, on
   2026-12-24, is in the facts (FACT-HWT-001 and following).
3. An ADR on the window, before the plan for FTR-GUI-001. No user interface uses the editing session yet.
4. Approval of ADR-DAW-001 (Proposed), then a prototype in at least two hosts, before the plan for FTR-DAW-001.
5. FTR-STA-001 stays without a plan: the owner does not want its implementation yet.

## Checks on the hardware
The requirements mark theirs "Hardware" or "to be validated on the hardware". In addition:
- **Whole Patches** (RQ-SYX-004, RQ-PAT-004): whether the JX-10 accepts 53 data bytes, and 51 as in old files. After 51 bytes
  on a Patch in X-Fade with a bend range of 12, whether `33H` and `34H` keep the values of that Patch: if so, an old file
  would not sound as saved, and SuperJX would have to send both as `00H`, a decision of the owner.
- PGR messages of 10 bytes sent to the JX-10 (RQ-SYX-005), NRPN for both Tones at once (RQ-MID-003).
- For the library: compare a Patch of a file with that of the JX-10 by parameter, not by bytes, since the sizes can differ.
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
