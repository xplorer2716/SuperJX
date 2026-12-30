# FTR-STA-001: Standalone operation

## Overview
Use of SuperJX without a host, as the Xplorer editor is used: the application itself opens the output to the JX-10, the
input from the JX-10 and a third port, the controller input, for a keyboard, a controller or a DAW connected by a virtual
MIDI cable (FACT-XPR-360, FACT-XPA-115 to FACT-XPA-119). Messages from the controller input play the JX-10 or change
the parameters to which they are assigned.

The build already produces the standalone application (RQ-BLD-002), and the ports of the synthesizer already follow
FTR-MID-001. This feature adds the controller input, the settings kept between two runs and their window. In a host,
SuperJX has no controller input: the host records and plays the notes, and automates the parameters (FTR-DAW-001).

Differences from Xplorer, each explained in the requirement named:

| Subject | Xplorer | SuperJX | Reason |
|---|---|---|---|
| Channels | One | One by default; the playing channel can be separated from the control channel | The JX-10 can separate them (RQ-STA-005, RQ-STA-006) |
| Start | Asks the synthesizer for its patch | Sends nothing | No document gives a request that the JX-10 answers (RQ-STA-003) |
| Same port for both inputs | Not checked | Refused | It would send back what the JX-10 sends (RQ-STA-002) |
| SysEx of the controller | Ignored | Parameter messages applied and sent | A controller that sends SysEx must change the sound (RQ-STA-020) |

What only a real JX-10 can prove is marked **Hardware** in the rationale.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: JX-10 owners who work without a VST3 host, or with a DAW connected by a virtual MIDI cable

---

## Functional Requirements

### RQ-STA-001: Choice of the application ports
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user accepts the MIDI settings of the standalone application, SuperJX SHALL use the synthesizer output, the synthesizer input and the controller input chosen there, each one being a port of the system or none, and no other MIDI port.
- **Rationale**: Same three ports as Xplorer, open at the same time (FACT-XPR-360) and possibly on different interfaces (FACT-XPA-116). The standalone window supplied by JUCE has its own audio and MIDI settings, which would open inputs a second time: they must not be offered.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given three ports on different interfaces, When they are chosen and accepted, Then all three are open at the same time.
  - Given an open controller input, When "none" is accepted for it, Then it is closed and the ports of the synthesizer stay open.
  - Given a new choice, When the user cancels, Then the open ports do not change.
  - Given another setting changed, When the settings are accepted, Then no port is closed nor opened again and the waiting changes still leave.
  - Given a controller input that is missing, refused or lost, When the settings or the menu of the connection state are opened, Then its name and the failure are written there (RQ-MID-010).
- **Dependencies**: RQ-BLD-002, RQ-MID-001, RQ-MID-010

### RQ-STA-002: Rejection of a shared input port
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the same port is chosen as synthesizer input and as controller input, THEN SuperJX SHALL refuse the settings, name the port and keep the ports in use.
- **Rationale**: Everything that the JX-10 plays or sends would come back to it through the controller input (RQ-MID-008). Xplorer does not check it (FACT-XPC-997).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given "Port 1" in use as synthesizer input, When it is also chosen as controller input and accepted, Then the settings stay open with the name of the port, and the ports in use do not change.
  - Given "Port 1" in use as controller input, When the menu of the synthesizer input is opened, Then this port is listed and cannot be chosen.
  - Given saved settings whose two inputs lead to the same port, When the application starts, Then the synthesizer input is opened, and the controller input is reported as failed with its name.
- **Dependencies**: RQ-STA-001, RQ-MID-008

### RQ-STA-003: Restoration of the MIDI settings
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the standalone application starts, SuperJX SHALL restore the MIDI settings chosen last and open their ports, without sending a message to the synthesizer.
- **Rationale**: Xplorer keeps them in a settings file (FACT-XPR-451, FACT-XPR-452) and applies them at its start (FACT-XPC-652). The settings are those of the menu MIDI (RQ-STA-016): both ports of the synthesizer, the control channel, the transport and the delay, with the choice of the confirmation (RQ-SYC-006). The controller input, the playing channel, the choice of RQ-STA-012 and the controller assignments are kept with them (DEC-STA-013). A port is found by its identifier, then by its name, as in RQ-DAW-007. Each choice is saved at once, so that an abrupt end loses nothing. Xplorer then asks for the patch of the synthesizer (FACT-XPR-053); no document gives such a request for the JX-10, and sending a sound would erase its unsaved edits (RQ-DAW-010).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given chosen settings, When the application is closed then started, Then the same ports are open, and the channel, the transport and the delay are the same, a delay of 10 ms included.
  - Given a choice just made, When the application is stopped by the system, Then the next start restores this choice.
  - Given a saved identifier that no longer exists and one port with the saved name, When the application starts, Then this port is opened; and with several ports of this name, none is.
  - Given a saved input that is missing, When the application starts, Then its name is shown as FAILED, the output is open and the saved choice is kept for the next start.
  - Given a saved port, When "None" is chosen for it and the application is started again, Then no port is open on this side.
  - Given a saved output, When the application starts, Then no message is sent.
  - Given a controller input, a playing channel, the option of RQ-STA-012 and assignments, When the application is closed then started, Then they are the same.
- **Dependencies**: RQ-STA-001, RQ-STA-009, RQ-STA-012, RQ-STA-016, RQ-STA-018, RQ-MID-001, RQ-MID-002, RQ-MID-005, RQ-MID-010, RQ-GUI-012, RQ-DAW-007, RQ-DAW-010, ADR-STA-001

### RQ-STA-004: Start without readable settings
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the saved settings are missing or cannot be read, THEN the standalone application SHALL start with no port, control channel 1, SysEx and a delay of 20 ms, and report the reason if a settings file exists.
- **Rationale**: First start, or damaged file; same behaviour as Xplorer (FACT-XPR-454). SysEx and 20 ms are the initial values of RQ-MID-002 and RQ-MID-005. A first start is not a fault, so it reports nothing. At first, there is no controller input nor assignment, the playing channel follows the control channel, and the option of RQ-STA-012 is off.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given no settings file, When the application starts, Then its window opens with these values and without a message.
  - Given a settings file cut in its middle, When the application starts, Then its window opens with these values, no port is open and the reason is reported in English.
  - Given a settings file with a channel of 17, an unknown transport, an assignment to an unknown parameter or to controller 120, When the application starts, Then it is refused as a whole, as a damaged one.
  - Given a file written by a later version of its format, When the application starts, Then it is refused and the file is not changed before the next choice of the user.
  - Given a folder that cannot be written, When a setting is chosen, Then it is applied, and the failure to save it is reported once.
- **Dependencies**: RQ-STA-003, RQ-MID-002, RQ-MID-005, RQ-GUI-015

### RQ-STA-005: Transmission of played messages
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a channel message other than a program change, an assigned controller or a controller used by RQ-STA-021 arrives on the controller input, SuperJX SHALL send it to the synthesizer output on the playing channel, which is the control channel until the user chooses another one from 1 to 16, without any other change.
- **Rationale**: Same rule as Xplorer, which has one channel only (FACT-XPR-183, FACT-XPC-1767). The JX-10 receives notes on its Upper channel, or on its Lower channel in the Lower Whole mode, and not on its control channel (FACT-VEC-145, FACT-VEC-333): the playing channel can therefore differ. By decision of the owner, the usual case is a JX-10 whose Upper, Lower and control channels are the same: one channel is then enough, as in Xplorer. In the Split mode, it plays both sections, as described for the MKS-70 (FACT-MKE-025, OCR text); with different Upper and Lower channels, only one section is played. **Hardware**: this Split on a JX-10. With the menu 17 "TONE CC" on, the JX-10 can also apply an unassigned controller to a Tone (FACT-VEC-336, FACT-VEC-341) without SuperJX knowing it: channel and effect to be checked.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given control channel 5 and no other choice for the playing channel, When a note arrives on channel 1, Then it leaves on channel 5; and when the control channel becomes 6, Then the next notes leave on channel 6.
  - Given playing channel 3, When a note on 60 of velocity 100 arrives on channel 1, Then the same note and velocity leave on channel 3.
  - Given controller 1 not assigned, When it arrives with the value 50, Then it leaves with the value 50 on the playing channel.
  - Given no synthesizer output, When notes arrive, Then none is kept to be sent later.
- **Dependencies**: RQ-STA-001, RQ-MID-009

### RQ-STA-006: Patch selection from the controller
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a program change arrives on the controller input, SuperJX SHALL send it on the control channel and report the values of the Patch and of both Tones as unconfirmed until their APR messages arrive.
- **Rationale**: In Xplorer, a program change of the controller chooses the edited patch (FACT-XPC-1484). On the JX-10, the control channel selects a Patch, and the Upper and Lower channels a Tone (FACT-VEC-147, FACT-MKE-058, OCR text), if the menu 16 allows it (FACT-VEC-158). If the control channel is also that of a section, the program change selects a Patch (FACT-VEC-147). Xplorer then asks for the patch; SuperJX can only wait for it, as in RQ-MID-013. The JX-10 of the owner then sends its three APR messages (FACT-HWT-200).
- **Priority**: Should
- **Acceptance Criteria**:
  - Given control channel 5, When program change 12 arrives on channel 1, Then program change 12 leaves on channel 5 and the values are kept and reported as unconfirmed.
  - Given a parameter change and a whole Tone that wait, When program change 12 arrives, Then it leaves and they never do.
  - Given no open output, When a program change arrives, Then nothing is unconfirmed.
  - Given these unconfirmed values, When the three APR messages arrive, Then the values are those of the messages and are confirmed.
- **Dependencies**: RQ-STA-001, RQ-MID-001, RQ-MID-007, RQ-MID-013

### RQ-STA-007: Parameter changes by assigned controllers
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a controller assigned to one or more parameters arrives on the controller input, SuperJX SHALL change each of these parameters as if the user had changed it, and not send the controller itself.
- **Rationale**: Main use of the controller input of Xplorer (FACT-XPR-182, FACT-XPA-126). As a change of the user, it follows the delay, the replacement of waiting values, the A+B link and the transport already required.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given controller 20 assigned to "LPF Cutoff" of Tone A, When it arrives with the value 64, Then this parameter becomes 64, the window shows it, one IPR message leaves and controller 20 does not.
  - Given controller 20 assigned to the Resonance of A and of B, When it arrives, Then both change.
  - Given controller 20 received 100 times during one delay, When the queue is sent, Then at most two messages leave and the last one holds the last value.
- **Dependencies**: RQ-STA-009, RQ-MID-004, RQ-MID-005, RQ-MID-006, RQ-TON-003, RQ-PAT-001

### RQ-STA-008: Conversion of controller values
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN an assigned controller changes a parameter, SuperJX SHALL spread the values from 0 to 127 evenly over the range of a continuous parameter, or in equal shares over the steps of a stepped one.
- **Rationale**: Principle of Xplorer, which spreads the values over the range and switches a parameter of two states above 63 (FACT-XPR-182, FACT-XPC-1759). Equal shares extend this rule to the JX-10 parameters of three steps or more.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a split point, whose range is from 0 to 87, When the values 0 and 127 arrive, Then it becomes 0 and 87.
  - Given "DCO1 Range", which has four steps, When the values 0, 63, 64 and 127 arrive, Then the steps are 16', 8', 4' and 2'.
  - Given a parameter of two steps, When the values 63 and 64 arrive, Then it takes the first step, then the second.
- **Dependencies**: RQ-STA-007, RQ-PRM-001

### RQ-STA-009: Assignment of controllers to parameters
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user edits the controller table, SuperJX SHALL let them give each parameter of Tone A, of Tone B and of the Patch a controller number from 0 to 119 or none, one number being allowed for several parameters, and remove all the assignments at once.
- **Rationale**: Table of Xplorer (FACT-XPR-176, FACT-XPR-232). The parameters are those given to a host (RQ-DAW-001, RQ-DAW-002): the Tone numbers are excluded for the same reason. The controllers 120 to 127 are the channel mode messages of the MIDI standard, such as "all notes off".
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the table, When it is listed, Then it has 88 Tone parameters and 29 Patch parameters, all without assignment at first.
  - Given controller 20 assigned to two parameters, When the assignment of the first is removed, Then the second still follows controller 20.
  - Given several assignments, When all are removed and accepted, Then no controller changes a parameter.
- **Dependencies**: RQ-STA-003, RQ-DAW-001, RQ-DAW-002

### RQ-STA-010: Priority of the pointer over a controller
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the user moves the control of a parameter in the window, SuperJX SHALL ignore the controllers assigned to this parameter.
- **Rationale**: Otherwise both hands fight over one value, as Xplorer avoids (FACT-XPR-177, FACT-XPR-200).
- **Priority**: Should
- **Acceptance Criteria**: Given controller 20 assigned to "LPF Cutoff" of Tone A, When it arrives while the user holds this slider, Then the value of the slider is kept; and when it arrives after the release, Then the parameter follows it.
- **Dependencies**: RQ-STA-007, RQ-GUI-003

### RQ-STA-011: Transmission of system messages
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a system message other than SysEx arrives on the controller input, SuperJX SHALL send it unchanged to the synthesizer output.
- **Rationale**: Same rule as Xplorer (FACT-XPC-1769, FACT-XPC-1770), asked by the owner on 2026-12-26. The JX-10 uses the clock, start, continue and stop when its arpeggiator is in EXTERNAL mode (FACT-VEC-158, FACT-VEC-165). The SysEx messages follow RQ-STA-020.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given an open output, When start, 24 clocks and stop arrive, Then the same 26 messages leave in the same order.
  - Given an open output, When a song position message arrives, Then the same message leaves.
- **Dependencies**: RQ-STA-001, RQ-STA-020

### RQ-STA-020: Parameter changes by controller SysEx
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a SysEx message arrives on the controller input, SuperJX SHALL apply the values of a valid IPR or APR message of the control channel as if the user had changed them, and take no other SysEx message from the controller.
- **Rationale**: Asked by the owner on 2026-12-26, for a controller that sends notes and SysEx on the controller input, such as a Novation Remote (example of the owner): its controls must change the sound of the JX-10 and the window. Xplorer ignores these messages on its controller input (FACT-XPC-1483) and, on its synthesizer input, applies them without sending them (FACT-XPC-1488): the sound would not change. As a change of the user, they follow the delay, the replacement of waiting values and the transport already required. A bulk dump, which can erase the memory of the JX-10, is never sent. The A+B link does not apply, since the message names its Tone. An APR message of the controller does not confirm the values: only the JX-10 does.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an open output and SysEx chosen, When an IPR message sets "LPF Cutoff" of Tone A to 64, Then this parameter becomes 64, the window shows it and one IPR message leaves.
  - Given the A+B link on, When this message arrives, Then Tone B is unchanged and nothing is sent for it.
  - Given NRPN chosen, When this message arrives, Then the change leaves as NRPN and no SysEx message leaves.
  - Given NRPN chosen, When a message of a Patch parameter arrives, Then the window shows its value, nothing leaves and the user is warned (RQ-GUI-021).
  - Given an APR message of Tone A, When it arrives, Then Tone A has its values and is sent once as an APR message.
  - Given a Patch APR message of 51 data bytes, When it arrives, Then `33H` and `34H` keep their values, or become 0 if they are unknown, and the Patch is sent whole.
  - Given a note, then an IPR message, When both arrive on the controller input, Then the note leaves on the playing channel and the parameter changes.
  - Given a bulk dump, or an IPR message of another control channel, When it arrives, Then nothing leaves and no value changes.
- **Dependencies**: RQ-STA-001, RQ-STA-005, RQ-MID-002, RQ-MID-004, RQ-MID-005, RQ-MID-006, RQ-SYX-002, RQ-SYX-003, RQ-SYX-004, RQ-GUI-021

### RQ-STA-021: Parameter changes by controller NRPN
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN an NRPN message that names a Tone parameter arrives on the controller input, on any channel, SuperJX SHALL apply its value to Tone A, Tone B or both, as its number says, as if the user had changed it, and not send its controllers one by one.
- **Rationale**: Asked by the owner on 2026-12-26: a controller can send the parameters as NRPN, and they must reach the JX-10. The numbers are those of RQ-MID-003 (FACT-NRS-002 to FACT-NRS-045). Sent as ordinary controllers by RQ-STA-005, they would leave on the playing channel, whereas the JX-10 reads them on the control channel (FACT-HWT-003), and the window would not follow. As a change of the user, the value leaves with the chosen transport: as NRPN when NRPN is chosen. A controller can send the number once, then only values: the last number stays valid until another NRPN or RPN number arrives, or the input is opened again. A number that is not that of a Tone parameter leaves with each of its values: alone, a value would act on the last number that the JX-10 received, which can be one of SuperJX. The A+B link does not apply, since the number names its target.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given NRPN chosen, control channel 5 and an open output, When controllers 99, 98 and 6 with the values 0, 23 and 64 arrive on channel 1, Then "LPF Cutoff" of Tone A becomes 64, the window shows it and one NRPN message leaves on channel 5.
  - Given controller 99 with the value 1, then 2, When the same message arrives, Then Tone B changes, then both Tones.
  - Given SysEx chosen, When this message arrives, Then the change leaves as an IPR message and no NRPN message leaves.
  - Given a number already received, When controller 6 arrives alone with the values 65 and 66, Then the same parameter takes them.
  - Given an RPN number (controllers 101 and 100) or an NRPN number that names no Tone parameter, or half a number, When controller 6 arrives, Then no value changes, and the number and controller 6 leave together, in this order, on the playing channel; and the same for each following controller 6.
  - Given no number received since the input was opened, When controller 6 arrives, Then nothing leaves.
- **Dependencies**: RQ-STA-001, RQ-STA-005, RQ-MID-002, RQ-MID-003, RQ-MID-005, RQ-MID-006, RQ-PRM-002

### RQ-STA-012: Release of held notes
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the controller input is closed or disappears, the output or the playing channel changes, a program change is sent, or the application ends, SuperJX SHALL first send "all notes off" on the playing channel, if the user has turned this option on.
- **Rationale**: The end of a note that is still held would never reach the JX-10. Xplorer has this option, "Smart all notes off", for the change of patch (FACT-XPA-122) and its end (FACT-XPC-1421); the loss of the controller input is added, and the changes after which the end of a note would go elsewhere. **Hardware**: the message is recognized by the MKS-70 (FACT-MKE-077, OCR text), but the sign in the table of the JX-10 is unreadable (FACT-VEC-165).
- **Priority**: Should
- **Acceptance Criteria**:
  - Given the option on and an open controller input, When it disappears, Then "all notes off" leaves on the playing channel.
  - Given the option on, When a program change arrives, Then "all notes off" leaves before it.
  - Given the option on and playing channel 5, When channel 6 is chosen for it, Then "all notes off" leaves on channel 5.
  - Given the option on and an open controller input, When the application ends or another output is chosen, Then "all notes off" leaves by the earlier output before it is closed.
  - Given the option off, When the application ends, Then no message leaves.
- **Dependencies**: RQ-STA-005, RQ-STA-006, RQ-MID-010

### RQ-STA-013: MIDI settings window
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user asks for the MIDI settings of the standalone application, SuperJX SHALL open a window that holds the three ports, both channels, the transport, the delay, the option of RQ-STA-012 and the controller table, and apply them only when they are accepted.
- **Rationale**: MIDI page of Xplorer, which works on a copy of the settings until they are accepted (FACT-XPR-232, FACT-XPC-997). A menu has no room for a table of 117 rows: the menu MIDI of RQ-STA-016 opens this window. The menus apply a choice at once, and this window all its choices together. Colours, texts and sizes come from the component "Settings window" of the design system.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the standalone application, When the settings are opened, Then the ports of the system and the choices in use are shown.
  - Given a choice in this window, When it is not yet accepted, Then no port is opened or closed and no message is sent.
  - Given SuperJX in a host, When the MIDI settings are opened, Then neither the controller input nor the controller table is offered.
- **Dependencies**: RQ-STA-001, RQ-STA-009, RQ-GUI-014, RQ-GUI-015, RQ-DSN-003, RQ-DSN-005, RQ-DSN-012, ADR-DSN-001

### RQ-STA-014: Display of the port activity
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a message other than an active sensing passes through one of its ports, SuperJX SHALL brighten the light of this port in the connection state for 120 ms.
- **Rationale**: Xplorer has one light for each port (FACT-XPR-218). It tells whether a silent controller or a silent synthesizer is the cause. Many keyboards send an active sensing message several times per second: it would keep the light on without anything being played. The plugin has the same connection state, so it shows its two ports too. 120 ms is chosen by eye; the light is read 25 times per second, so that it can last up to 40 ms more. The brighter light was chosen by the owner on mockups on 2026-12-26.
- **Priority**: Could
- **Acceptance Criteria**:
  - Given three open ports, When a note arrives on the controller input and is sent, Then the lights of the controller input and of the output use `light.active`, and that of the synthesizer input stays `light.open`.
  - Given a light that is bright, When 120 ms pass without a message, Then it uses `light.open` again at the next reading.
  - Given active sensing messages alone, When they arrive, Then no light brightens.
  - Given a controller input that disappears, When the window is read, Then its line holds the beginning of the port name and "FAILED", and its light uses `light.failure`.
- **Dependencies**: RQ-STA-001, RQ-GUI-012, RQ-DSN-004, RQ-DSN-011, ADR-STA-002, ADR-DSN-001

### RQ-STA-016: Menu bar of the application
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE its window is open, the standalone application SHALL show a menu bar with the menus of the table below, tick the choice in use of each entry, and apply a new choice at once.

| Menu | Entry | Choices |
|---|---|---|
| MIDI | Input | None, or one of the inputs of the system |
| MIDI | Output | None, or one of the outputs of the system |
| MIDI | Control channel | 1 to 16 |
| MIDI | Transport | SysEx, NRPN |
| MIDI | Delay between messages | 10, 20, 30, 50 or 100 ms |
| MIDI | Settings... | Opens the window of RQ-STA-013 |
| Options | Window size | 75, 100, 125, 150, 175 or 200 % |
| Options | Confirm the loss of edits | On, off (RQ-SYC-006) |
| Help | About SuperJX... | Opens the window of RQ-GUI-022 |

- **Rationale**: Asked by the owner on 2026-12-24: the settings must be found without knowing that the connection state can be clicked. That click still opens the menu of RQ-GUI-014, with the same choices. The delay had no control yet. 20 ms, the initial one, is enough for a JX-10, and 1 or 2 ms can freeze it (FACT-GBM-023); 10 ms was added at the request of the owner on 2026-12-29, for a quicker response, and tried by the owner on the JX-10 the same day. A host has its own menus: the VST3 plugin shows no menu bar. The settings of the controller input are in the window of RQ-STA-013 only, which this bar opens. Colours and texts come from the design system: `surface.panel`, `text.primary`, `text.disabled`, `type.menu` (RQ-DSN-015) and the control states.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an input chosen in the menu of the connection state, When MIDI > Input is opened, Then this input alone is ticked.
  - Given the menu MIDI, When another output, channel or transport is chosen, Then the session uses it, and the connection state of the window shows it.
  - Given a port connected after the start, When MIDI > Input is opened, Then this port is listed.
  - Given a delay of 50 ms chosen, When two messages are requested at the same time, Then the second one starts at least 50 ms after the end of the first one.
  - Given a size of 150 % chosen, When the window is measured, Then its canvas is 2160 x 1272, whole and in its proportions, and the menu bar hides no part of it.
  - Given a window resized by its corner to a size that is not in the list, When Options > Window size is opened, Then no size is ticked.
  - Given a screen too small for a size, When this size is listed, Then it cannot be chosen.
  - Given the VST3 plugin in a host, When its window is shown, Then it has no menu bar.
- **Dependencies**: RQ-BLD-002, RQ-MID-001, RQ-MID-002, RQ-MID-005, RQ-GUI-012, RQ-GUI-014, RQ-GUI-015, RQ-DSN-003, RQ-DSN-005, RQ-DSN-008, ADR-STA-001, ADR-DSN-001

### RQ-STA-017: Absence of audio
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The standalone application SHALL open no audio device, and offer no audio setting: no device, sample rate, buffer size, test sound nor mute.
- **Rationale**: Asked by the owner on 2026-12-24: SuperJX is a MIDI application, and makes no sound. The window supplied by JUCE for this format opens an audio device at its start and offers these settings, with MIDI inputs that would be opened a second time (RQ-STA-001).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the application running, When its menus and its window are read, Then none of these settings exists, and the window has no other button "Options".
  - Given the application running, When its code is examined, Then no `AudioDeviceManager` is created.
  - Given a computer without any audio device, When the application starts, Then its window opens without a message.
  - Given the application running, When a port is chosen, Then it is opened once only.
- **Dependencies**: RQ-BLD-002, RQ-STA-001, ADR-STA-001

### RQ-STA-018: Separation from the hosted plugin
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE SuperJX runs in a VST3 host, it SHALL neither read nor write the settings of the standalone application, show its menu bar, open a port that neither the user nor the project has chosen, nor open a window of its own, except those that the user asks for in RQ-GUI-022 and RQ-GUI-023.
- **Rationale**: Asked by the owner on 2026-12-24: what is made for the application must respect the constraints of a plugin. A host creates plugins to scan them, several at a time in one process, on a computer that may not be that of the project: settings shared between them would open the same port twice, or a port that the project does not name. In a host, these settings belong to the project (RQ-DAW-007), and a modal window can freeze it (DEC-GUI-005).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given settings saved by the application, When a plugin is created, shown and deleted, Then no port is opened and the settings file is neither read nor changed.
  - Given the VST3 bundle, When its sources are listed, Then neither the application class nor the storage of its settings is among them.
  - Given two plugins in one process, When the channel of one is changed, Then that of the other does not change.
- **Dependencies**: RQ-BLD-002, RQ-DAW-007, RQ-DAW-010, RQ-DAW-013, RQ-DAW-016, ADR-STA-001, ADR-DAW-001

### RQ-STA-019: Restoration of the window size
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the standalone application starts, SuperJX SHALL give its window the size that the user chose last, reduced to what the screen holds, and 100 % if none was chosen.
- **Rationale**: Asked by the owner on 2026-12-24. The size is that of RQ-DSN-008, chosen in the menu Options (RQ-STA-016) or by the corner of the window. A reduction made for a smaller screen is not a choice: the size comes back with the larger screen. The place of the window is not kept, since the screen it was on can be gone: the window is centred. In a host, the size belongs to the host and to the project (RQ-STA-018).
- **Priority**: Should
- **Acceptance Criteria**:
  - Given a size of 125 % chosen in the menu, When the application is closed then started, Then its canvas is 1800 x 1060.
  - Given a window dragged by its corner to a canvas 1600 wide, When the application is closed then started, Then its canvas is 1600 wide, in its proportions.
  - Given a size chosen and no other change for one second, When the application is stopped by the system, Then the next start restores this size.
  - Given a saved size that the screen cannot hold, When the application starts, Then the whole window is on the screen, never below `canvas.scaleMinimum`, and the saved size is kept.
  - Given a settings file without a size, When the application starts, Then the MIDI settings are restored and the window opens at 100 %.
  - Given a settings file with a size outside of `canvas.scaleMinimum` to `canvas.scaleMaximum`, When the application starts, Then the file is refused as a whole, as in RQ-STA-004.
- **Dependencies**: RQ-STA-003, RQ-STA-004, RQ-STA-016, RQ-STA-018, RQ-DSN-008, ADR-STA-001

---

## Non-Functional Requirements

### RQ-STA-015: Transmission time of played messages
- **Category**: Non-Functional
- **NFR Type**: Performance
- **EARS Type**: State-driven
- **Statement**: WHILE parameter changes wait to be sent, SuperJX SHALL send a played message or a clock within 5 ms, or within 5 ms of the end of the message being sent, without waiting for the delay between parameter changes.
- **Rationale**: A note that waits its turn behind the queue of RQ-MID-005 would be late by 20 ms for each change. Xplorer sends these messages at once, outside its queue (FACT-XPC-1767). A Tone APR message lasts 21.4 ms (RQ-MID-005) and cannot be cut: it is the longest wait. The value of 5 ms is a choice of this project. **Hardware**: a note sent during the pause that follows a parameter change must not disturb the JX-10 (FACT-GBM-023).
- **Metric**: At most 5 ms at P99 between the arrival of the message, or the end of the message being sent if it is later, and its sending
- **Measurement Method**: Automated test with simulated ports: 1000 notes while 100 parameter changes wait
- **Priority**: Must
- **Acceptance Criteria**:
  - Given 100 waiting parameter changes, When 1000 notes arrive, Then 99 % of them leave within the time of the metric and all of them in their order of arrival.
  - Given an NRPN change made of three controllers, When a note arrives between the first and the third, Then it leaves after the third.
- **Dependencies**: RQ-STA-005, RQ-STA-011, RQ-MID-005
