# Checkpoint of 2026-12-24, end of session DSN

What the next session needs and no other document says. It replaces the one of 2026-12-23. The state of
each task is in its plan; the decisions of the owner are in the requirements and ADRs.

## Next
1. **The editor window (FTR-GUI-001)**: functional work first, look later (owner, 2026-12-23). The tests on the JX-10 that had
   to come before it are done (FACT-HWT-001 and following). No user interface uses the editing session yet, and the plugin
   opens a plain JUCE window. Order proposed to the owner on 2026-12-24, **to be confirmed at the start of the next session**:
   1. ADR on the window and its link with the editing session, then the plan for FTR-GUI-001.
   2. Standard controls (TASK-DSN-004): sliders, selectors, keys.
   3. Connection: ports, control channel, SYSEX and NRPN keys (RQ-GUI-012, RQ-GUI-014, RQ-GUI-018).
   4. Columns of Tones A and B (RQ-GUI-001 to RQ-GUI-003): first trial by the owner, in the standalone program.
   5. Patch area (RQ-GUI-007).
   6. Main display, names, A+B link, copy (RQ-GUI-005, RQ-GUI-006, RQ-GUI-008, RQ-GUI-009, RQ-GUI-011).
   7. Then the envelopes, the alpha dial and the rest of TASK-DSN-006 and TASK-DSN-007.
2. After the functional work: TASK-DSN-011 (look of the display) and TASK-DSN-012 (colours of the parameter columns).
3. Approval of ADR-DAW-001 (Proposed), then a prototype in at least two hosts, before the plan for FTR-DAW-001.
4. FTR-STA-001 stays without a plan: the owner does not want its implementation yet.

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
