# ADR-SYC-001: Program selection

## Status
Accepted

## Context
FTR-SYC-001 lets the user choose a Patch and the Tones in the window, and warns before a loss of edits. The trial of 2026-12-28 on the JX-10
says which messages select a program, and what comes back (FACT-HWT-199 to FACT-HWT-203). The session already sends the program
change of a controller (RQ-STA-006, ADR-STA-002) and applies the answer (RQ-MID-007, RQ-MID-013). A modal loop is forbidden (DEC-GUI-005).

## Decision

### DEC-SYC-001: Program change for the Patch
- **Statement**: The session SHALL use one function for the program changes of the window and of the controller, sent in the line of played messages, for selecting a Patch (RQ-SYC-002, RQ-SYC-004).
- **Rationale**: It is the only message that loads a Patch (FACT-HWT-200, FACT-HWT-202). Release of the notes, drop of what waits and doubt on the values are the same for both origins (DEC-STA-011). The line of played messages comes before the queue, which is emptied (DEC-STA-007).

### DEC-SYC-002: Patch parameter for the Tones
- **Statement**: The session SHALL use the change of the Tone number of the Patch, through the queue, for selecting a Tone (RQ-SYC-003).
- **Rationale**: It works whatever the Upper and Lower channels, which SuperJX does not know, whereas a program change on them does not if they are the control channel (FACT-VEC-147). The queue keeps the last number only when several are chosen quickly (RQ-MID-006), and the transport already tells whether it can carry it.

### DEC-SYC-003: Edit mark kept for each part of the sound
- **Statement**: The session SHALL use one mark for the Patch and one for each Tone, set by each change and computed again at each program number and whole sound received, for knowing what a selection loses (RQ-SYC-005).
- **Rationale**: Every change made on this side already goes through one function. After a reception, a part stays marked only if one of its values is newer than the message (DEC-MID-007): an edit made meanwhile is not forgotten. While the answer to a program change sent here is expected, the loading counts from its sending, not from the reception. The PGR message of a Tone whose values were confirmed is a choice made on the panel: it marks the Patch. Comparing the values with those of the loading would need a second copy of the sound, and would not see an edit that comes back to its value, which is no loss.

### DEC-SYC-004: Second menu as the question
- **Statement**: The window SHALL use a second asynchronous menu, opened by the choice of a number, for asking the confirmation (RQ-SYC-005).
- **Rationale**: Same form as the question of the copy (RQ-GUI-006, DEC-GUI-005): nothing can block a host, and closing the menu refuses.

### DEC-SYC-005: Confirmation kept with the MIDI settings
- **Statement**: The relay SHALL use a field of the MIDI settings, optional in their JSON text, for keeping the choice of the confirmation (RQ-SYC-006).
- **Rationale**: These settings are the only ones that the project and the file of the application share. An optional field keeps the format number, hence the earlier files and projects.

### DEC-SYC-006: Deadline read by the sending thread
- **Statement**: The session SHALL use the time given to the sending thread at each of its questions for judging, 500 ms after the program change has left, whether the answer is whole (RQ-SYC-007).
- **Rationale**: This thread already asks again at a given time (DEC-MID-003), so that no timer nor thread is added, and the tests give the time. The answer is whole when the three parts are confirmed (RQ-MID-013). While received messages wait for the message thread, the judgement is put off: they may complete the answer.

## Consequences
- The window follows the JX-10 in both directions without a new thread, port or message type.
- An earlier version of SuperJX reads the new files and ignores the field.
- A selection depends on menus 21 and 22 of the JX-10 for its answer: without it, the window keeps the earlier values, unconfirmed.
- An answer can arrive after a later selection (FACT-HWT-200): the window then shows the earlier Patch for less than half a second, before the last one.
- After a cut answer, the window is right about 700 ms after the choice, and a note held at this moment is cut twice.

## Alternatives Considered
- **Second request without a limit**: a connection that always cuts would load the Patch for ever.
- **Request of the missing part only**: the number of the Tone, sent as a Patch parameter, would load it again but edit the Patch, and the number is not known if its PGR message is lost.
- **PGR message**: ignored by the JX-10 (FACT-HWT-135, FACT-HWT-202).
- **Program change on the Upper and Lower channels for the Tones**: two more settings, and impossible with one channel for everything, the usual case (RQ-STA-005).
- **Selection of the present Patch at the start, to read it**: it loses the edits of the JX-10, and the present number is unknown.
- **Sliders of the Tone numbers kept**: refused by the owner, since each step loads a Tone.
- **Alert window for the question**: not used elsewhere, and some hosts misplace a window that is not theirs.

## Diagram

```mermaid
classDiagram
    class SessionCore {
        +choosePatch(number)
        +chooseTone(tone, number)
        +hasEdits(target)
        +program(target)
    }
    class Sound {
        program
        isUnconfirmed
        isEdited
    }
    class SessionRelay {
        +confirmsLoss()
        +chooseLossConfirmation(isOn)
    }
    class MidiSettings {
        confirmsLoss
    }
    class NumberMenu {
        +numberMenu()
        +lossMenu()
    }
    class SegmentDisplay {
        +setNumber(text)
        +onNumberClick
    }
    SessionCore *-- "3" Sound
    SessionRelay --> SessionCore : through EditorSession
    SessionRelay ..> MidiSettings
    NumberMenu --> SessionRelay
    SegmentDisplay ..> NumberMenu : opens
```

```mermaid
sequenceDiagram
    actor User
    participant Display as SegmentDisplay
    participant Menu as NumberMenu
    participant Session as SessionCore
    participant JX as JX-10
    User->>Display: click on the number
    Display->>Menu: list of the numbers
    User->>Menu: A3
    opt edits, and confirmation on
        Menu->>User: LOSE THE EDITS OF THE SOUND?
        User->>Menu: Load Patch A3
    end
    Menu->>Session: choosePatch(2)
    Session->>JX: C0 02
    JX-->>Session: PGR and APR of the Patch, of Tone A, of Tone B
    opt answer begun but not whole after 500 ms
        Session->>JX: C0 02, once
        JX-->>Session: the whole answer again
    end
    Session-->>Display: names and numbers
```
