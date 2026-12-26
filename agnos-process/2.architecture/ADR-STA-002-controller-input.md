# ADR-STA-002: Controller input

## Status
Accepted

## Context
The standalone application gets a third port, for a keyboard, a controller or a DAW (RQ-STA-001). What arrives there either plays the
JX-10, and must leave within 5 ms (RQ-STA-005, RQ-STA-011, RQ-STA-015), or changes the sound (RQ-STA-007, RQ-STA-020, RQ-STA-021),
which belongs to the message thread (DEC-MID-006) and leaves by the queue with its delay (DEC-MID-003). The message thread can be
busy for longer than 5 ms, and a clock at 120 beats per minute comes every 21 ms: if it restarted the pause of 20 ms, no parameter
change would ever leave. The plugin in a host must not get this port (RQ-STA-018).

## Decision

### DEC-STA-007: Separate line for played messages
- **Statement**: The session core SHALL use a second line, first in, first out, for the played messages, which the sending thread takes before the queue, without any pause before or after them.
- **Rationale**: One thread still owns the output (DEC-MID-003), so a message is never cut, and the three controllers of an NRPN change stay together. A played message does not restart the pause of RQ-MID-005, which counts from the last parameter change. The line holds 4096 entries: beyond, with a driver that blocks, it is emptied and "all notes off" takes its place, since a lost end of note would never be repaired. The core checks that an entry is a complete message, because an output takes a wrong one for a failure.

### DEC-STA-008: Routing on the input thread
- **Statement**: The session core SHALL use the thread of the controller input for sorting its messages, under its own lock, played messages going to the line of DEC-STA-007 and changes of the sound to the inbox of the message thread.
- **Rationale**: A played message does not wait for the message thread. A change keeps the rule of DEC-MID-006, and its order with the messages of the synthesizer. The core wakes the sending thread by a function that it holds between the opening and the closing of the output, called with its lock, so that it never calls an ended thread. A controller is first looked for in the assignments, then as a part of an NRPN change, else it is played.

### DEC-STA-009: One reader of NRPN changes for both inputs
- **Statement**: The `editor` layer SHALL use one class that reads the controllers 98, 99, 100, 101, 6, 38, 96 and 97 one by one, with one state per input and per channel, for the synthesizer input (RQ-MID-015) and the controller input (RQ-STA-021).
- **Rationale**: Both have the same numbers (RQ-MID-003). A number is only kept: it leaves with each of its values, as one entry of the played line, and only if it is not that of a Tone parameter. Nothing of SuperJX can then come between a number and its value, although both use one channel most of the time. Each half replaces its like and stays until a number of the other kind (RPN or NRPN); half a number names no parameter. For a described number, the controllers 38, 96 and 97 are ignored: that the JX-10 takes the value of controller 6 alone is an assumption, since controller 38 was not needed in the trial (FACT-HWT-003). The state starts again with each opening of a port.

### DEC-STA-010: New origin for controller changes
- **Statement**: The session SHALL use the origin `controller` for the changes of RQ-STA-020 and RQ-STA-021, sent like those of the user but alone, whatever the A+B link; an assigned controller SHALL keep the origin `user`.
- **Rationale**: These messages name their Tone; an assigned controller stands for the control of the window (RQ-STA-007). Completes DEC-MID-004.

### DEC-STA-011: End of the waiting changes at a program change
- **Statement**: The session core SHALL empty the queue, whole sounds included, and mark as outdated the changes of the controller that wait in the inbox, when a program change arrives on the controller input with an open output.
- **Rationale**: The played line leaves before the queue, so that what is changed after the arrival leaves after the program change. They belong to the earlier Patch, as in DEC-DAW-009: sent afterwards, they would change the new one, whose values are then unconfirmed (RQ-STA-006).

### DEC-STA-012: Choices shared with the host parameters
- **Statement**: The `editor` layer SHALL use one list of the 117 choices of the sound, with their identifiers, positions and changes, for the parameters of the host and for the controller table.
- **Rationale**: RQ-STA-009 asks for the parameters of RQ-DAW-001. The class that made them for the host gives this part; the identifiers and their recorded list do not change. A key mode or a bend range stays one choice for two values.

### DEC-STA-013: Controller settings apart from the MIDI settings
- **Statement**: The application SHALL use a structure of its own for the controller port, the playing channel, the release option and the assignments, written as an optional part `controller` of its settings file.
- **Rationale**: The MIDI settings are also those of a project (DEC-DAW-006), which must not hold them (RQ-STA-018). Optional, as the width of the window (DEC-STA-006): the format number does not change and the earlier files stay valid. An assignment is written with the permanent identifier of its parameter (DEC-PRM-003).

### DEC-STA-014: Settings window with a copy
- **Statement**: The application SHALL use a system window that is not modal, compiled in the standalone target only, holding a copy of the settings that is applied as a whole when it is accepted, for the MIDI settings.
- **Rationale**: Cancelling is then to forget the copy (RQ-STA-001). A table of 117 rows has no room on the canvas. DEC-GUI-005 excludes such a window for a host, not for the application. A refusal is written in the window, which stays open (RQ-STA-002). The relay checks it before anything changes, for the menus and the start too; it closes and opens a port only if it is another one, and tells one choice, so that the file is written once. The menus go on applying their choices at once (RQ-STA-016): the window reads the settings when it opens, and what it applies is what it shows. Only one is open at a time.

### DEC-STA-015: Bounded wait for the last messages
- **Statement**: The session SHALL use a wait of at most 100 ms for the end of the played messages when it closes the output, for sending "all notes off" (RQ-STA-012).
- **Rationale**: The sending thread ends after the current message, and this message would be lost. In this order: nothing more is accepted from the controller, the queue is emptied, "all notes off" is added, its sending is waited for, which a failure also ends, then the output is closed. A whole Tone lasts 21 ms on the cable. A blocked driver must not hold the end of the program.

### DEC-STA-016: Message counts read by the window
- **Statement**: The session SHALL use one atomic count of messages for each port, raised by the thread that has the message, that a timer of the connection state reads 25 times per second, for the lights of the activity.
- **Rationale**: A notification for each message would fill the message thread at the rate of a clock, whereas the window only needs to know that something has passed. The timer lives with the window, and asks for a drawing only when a light changes. An active sensing message is not counted (RQ-STA-014).

## Consequences
- **Easier**: the controller input is tested with simulated ports, without the application; the plugin compiles the same session and offers no way to open this port.
- **Harder**: the core has one more line and one more input, thus more cases under its lock.
- **Constrained**: a Tone APR message holds the notes for 21 ms at most (RQ-STA-015). A controller that fills the cable with played messages leaves no room for the parameter changes. An NRPN or RPN number without a value never reaches the JX-10. The assignment table takes a controller before its NRPN meaning: a user who assigns controller 6, 98 or 99 gives up the NRPN changes.

## Alternatives Considered
- **Played messages through the message thread**: simple, but a menu or a slow drawing would delay the notes.
- **Direct sending by the input thread**: two users of one output; a note could cut an NRPN change, and a blocked driver would block the input.
- **Played messages at the head of the queue of parameters**: the queue holds keys that replace each other, whereas two equal notes must both leave.
- **Controller settings in the MIDI settings**: one structure, but a project would then open the port of another use.
- **Settings in an overlay of the canvas**: no second window, but it would also be in the plugin, and scaled with the canvas.

## Diagram

```mermaid
classDiagram
    class EditorSession {
        chooseController(identifier)
        closeController()
    }
    class SessionCore {
        receiveController(opening, bytes)
        next(now)
    }
    class PlayedLine {
        messages
    }
    class SendQueue
    class Inbox
    class NrpnReader {
        read(controller, value)
    }
    class SoundChoice {
        identifier
        positionFor(controllerValue)
        changeAt(position)
    }
    class ControllerSettings {
        port
        playingChannel
        releasesNotes
        assignments
    }
    class SessionRelay
    class SettingsFile
    class SettingsWindow
    class HostParameters
    EditorSession *-- SessionCore
    SessionCore *-- PlayedLine
    SessionCore *-- SendQueue
    SessionCore *-- Inbox
    SessionCore *-- "2" NrpnReader
    SessionCore --> SoundChoice : assignments
    HostParameters --> SoundChoice
    SessionRelay --> EditorSession
    SessionRelay --> ControllerSettings
    SettingsFile ..> ControllerSettings : JSON text
    SettingsWindow --> SessionRelay : copy, then apply
```

```mermaid
sequenceDiagram
    participant C as Controller input thread
    participant S as SessionCore
    participant T as Sending thread
    participant M as Message thread
    participant JX as JX-10
    C->>S: note on, channel 1
    S->>S: played line, playing channel
    S->>T: wake
    T->>S: next(now)
    S-->>T: note, no pause
    T->>JX: note on, playing channel
    C->>S: assigned controller 20
    S->>M: inbox, dispatch asked
    M->>S: applyNext()
    S->>S: value written and queued
    T->>S: next(now), delay elapsed
    S-->>T: IPR or NRPN
    T->>JX: parameter change
```

```mermaid
stateDiagram-v2
    [*] --> NoNumber
    NoNumber --> NoNumber : 6, 38, 96, 97 / ignored
    NoNumber --> Described : 98, 99 make the number of a Tone parameter
    NoNumber --> Other : 98 to 101, half or other number
    Described --> Described : 6 / change
    Described --> Described : 38, 96, 97 / ignored
    Described --> Other : 98 to 101, other number
    Other --> Other : 6, 38, 96, 97 / number and value played together
    Other --> Described : 98, 99 make the number of a Tone parameter
```
