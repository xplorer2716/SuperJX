# PLAN-STA-004: Port lines with activity lights

## Overview
Ports shown by printed lines with a light, in place of a fluorescent display, as the owner chose on mockups on 2026-12-26 (variant B),
and lights that brighten when a message passes.

## References
- **Requirements**: RQ-GUI-012, RQ-GUI-014, RQ-STA-014, RQ-DSN-005, RQ-DSN-010, RQ-DOC-002
- **ADRs**: ADR-STA-002, ADR-GUI-001, ADR-DSN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-STA-014: Replace the port display by lights
- **Tier**: L
- **Status**: Done
- **Description**: Lines of the ports in the connection state, names cut to their width, activity lights, controller input in the menu of the application; removal of the display of the ports with its tokens; reference mockup and picture of the README drawn again.
- **Requirement refs**: RQ-GUI-012, RQ-GUI-014, RQ-STA-014, RQ-DSN-005, RQ-DOC-002
- **ADR refs**: ADR-STA-002 (DEC-STA-016), ADR-GUI-001 (DEC-GUI-002), ADR-DSN-001
- **Acceptance Criteria**: those of RQ-GUI-012, RQ-GUI-014 and RQ-STA-014
- **Dependencies**: TASK-STA-013
- **Assignee**: AI
- **Verification**: 2026-12-26, Linux: `plugin` 360 of 360, clean copy of `core` 204 of 204, none skipped. Tests committed before the code (`b9fdfb0`); they did not compile then. In the same commit as the code, one of them waits for the count of the sending instead of the sending itself, which came too early. Lines, cut names, lights and menu: `ConnectionPanelTests.cpp`. Real program: the click on the lines opens the menu. Read by eye: three ports, a long name, a failure. Not tried: real ports, macOS.
- **Assumptions**: The plugin has the lights too, for its two ports. An active sensing message is not counted. 120 ms and the wide halo are chosen by eye.
