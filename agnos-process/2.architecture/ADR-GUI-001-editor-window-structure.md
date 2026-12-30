# ADR-GUI-001: Editor window structure

## Status
Accepted

## Context
The window (FTR-GUI-001) must show and change the sound that the editing session holds (ADR-MID-001), with the tokens and
components of ADR-DSN-001. Four forces need a decision:

- **The window comes and goes.** A host destroys it at each closing, while the sound, the ports and the messages must go on
  (RQ-MID-007). The session accepts one observer only, which must live longer than itself.
- **The session asks for its messages to be applied** on the message thread, from any thread (DEC-MID-006).
- **The window must follow another description file without a change in its code** (RQ-GUI-002, RQ-GUI-003), and its places
  must be checked by tests (RQ-GUI-001, RQ-GUI-007, RQ-DSN-012).
- **A modal loop is forbidden**: the listener of the ports must not run one (`src/midi_juce/JucePorts.hpp`), and it can
  freeze a host.

Xplorer connects its 234 controls through a registry of bindings on a logical canvas (FACT-XPR-669, FACT-XPA-048), with an
update by event and no permanent timer (FACT-XPR-684). Its window is the whole application, so that it never had to outlive it.

## Decision

### DEC-GUI-001: Editing session owned by the processor
- **Statement**: The plugin processor SHALL own the MIDI ports, the editing session and the relay of DEC-GUI-002 for keeping the sound and the connection while the window is closed.
- **Rationale**: The processor is the only object that lives as long as the plugin, and the saved state will need the session there (DEC-DAW-006). No port is opened before the first choice of the user (DEC-MID-002).

### DEC-GUI-002: Relay between session and window
- **Statement**: The plugin SHALL use one relay, the only observer of the session, for calling `dispatch()` through a `juce::AsyncUpdater`, remembering the state of both ports and telling the window, if there is one.
- **Rationale**: A port can fail while the window is closed: its name and its failure must still be shown at the next opening (RQ-GUI-012). `AsyncUpdater` can be triggered from any thread, joins the requests that wait and cancels them at its destruction, which is what the session asks of its owner. It takes the ports as an interface, so that the tests use the simulated ones (RQ-MID-012).

### DEC-GUI-003: Layout table computed without JUCE
- **Statement**: The window SHALL use a table of controls, with their kind, their parameters and their rectangle, computed from the parameter descriptions and the tokens by functions without JUCE, for placing its components (RQ-GUI-001 to RQ-GUI-003, RQ-GUI-007).
- **Rationale**: Same split as `DisplayLayout`. Both columns come from one computation and one offset, hence identical. The rules are those of the mockup, whose captions are proved to fit. The only knowledge of the code beyond the description is the list of sections in each row (section 5 of FTR-DSN-001), and the two pairs of parameters joined in one control (key mode, bend range).

### DEC-GUI-004: Values read from the session
- **Statement**: Each control SHALL read its value from the session when the relay tells a change of its parameter, and send the gesture of the user to the session only, for never holding a second copy of the sound.
- **Rationale**: The screen then shows what the session accepted, whether the change comes from the user, the link, a copy or the synthesizer. A control set by the session gives no notification back, so no loop is possible (RQ-MID-008). JUCE joins the drawings asked between two frames, so no timer is needed (RQ-GUI-016). To be measured in TASK-GUI-007.

### DEC-GUI-005: Asynchronous menus inside the window
- **Statement**: The window SHALL use `juce::PopupMenu` shown asynchronously, as a child of the canvas, for the choice of the ports and for the confirmation of a copy (RQ-GUI-006, RQ-GUI-014).
- **Rationale**: No modal loop, no second system window that a host could hide behind its own, one appearance and one scale. The question is the title of the menu and names the Tone to be replaced; a click outside, or the Escape key, refuses.

### DEC-GUI-006: Name entry by the display component
- **Statement**: The fluorescent display SHALL take the keyboard itself, with a text state without JUCE that holds the characters and the cursor, for the entry of names (RQ-GUI-011).
- **Rationale**: The characters keep their place and their segments while they are typed. A `juce::TextEditor` above the display would need another typeface, and would hide what it replaces. Some hosts keep keys such as the space bar for themselves: to be checked in the prototype of ADR-DAW-001.

### DEC-GUI-007: Blocked sending remembered by the relay
- **Statement**: The relay SHALL use one mark, set when a change or a sound stays unsent because of NRPN and removed when SysEx is chosen or, after 2 seconds, when a change is sent, for the warning of RQ-GUI-021.
- **Rationale**: The project is often loaded before the window exists: the mark must live as long as the session (DEC-GUI-001). The canvas reads it with each change and each window that opens, and writes its warning over the edited value, which it keeps to show it again. Without an open output, NRPN is not the cause: the connection state tells it.

### DEC-GUI-012: Help text shown by a component of the canvas
- **Statement**: The canvas SHALL use one component of its own, which reads the pointer ten times per second and asks the canvas for the text at this place, for showing the help texts of RQ-GUI-024.
- **Rationale**: The captions are drawn by their controls or by the panel: they are not components, and a place on the canvas tells them all apart in one function that the tests can call. `juce::TooltipWindow` shows the next text without its delay when the pointer goes from one text to another, against the second asked for by the owner, and its delay cannot be tested without a real pointer. As a child of the canvas, the text has its scale and its look, and no host can hide it behind its window (DEC-GUI-005).

## Consequences
- **Easier**: testing places, relay and name entry without a screen; adding a parameter in the description only; adding the host parameters later as another user of the relay.
- **Harder**: the window must read everything again when it opens, since it was told nothing while closed.
- **Constrained**: one window for each plugin; the relay is used on the message thread only, except the request of `dispatch()`; the settings of the ports are lost when the program closes, until RQ-STA-003 and RQ-DAW-007 are implemented.

## Alternatives Considered
- **Session owned by the window**: the simplest, but closing the window would close the ports and lose the sound.
- **Window as the observer of the session**: the session would need to accept a change of observer, and failures that occur without a window would be lost.
- **Timer that reads the whole session**: no notification to handle, but permanent work for each plugin of a project, and a delay to tune.
- **JUCE parameter attachments**: made for host parameters, which wait for the approval of ADR-DAW-001, and which cannot hold names nor joined parameters. A control that reads the session can stay as it is when they come.
- **Places written by hand in a table**: exact, but it would need a new version for each description, against RQ-GUI-003.
- **Alert window of the system for the copy**: known by users, but its texts follow the language of the system (RQ-GUI-015).

## Diagram

```mermaid
classDiagram
    class Processor {
        ports
        relay
        createEditor()
    }
    class SessionRelay {
        session
        inputState
        outputState
        setListener(window)
        handleAsyncUpdate()
    }
    class EditorSession
    class SessionObserver {
        <<interface>>
        soundChanged(change)
        portFailed(direction, failure)
    }
    class RelayListener {
        <<interface>>
        soundChanged(change)
        connectionChanged()
    }
    class EditorWindow {
        one transform
    }
    class Canvas {
        1440 x 848 units
    }
    class LayoutTable["Layout table (no JUCE)"] {
        kind
        parameters
        rectangle
    }
    class ParameterControl {
        parameters
        refresh()
    }
    class ParameterSet
    Processor *-- SessionRelay
    SessionRelay *-- EditorSession
    SessionObserver <|.. SessionRelay
    RelayListener <|.. EditorWindow
    SessionRelay --> RelayListener : at most one
    EditorWindow *-- Canvas
    Canvas *-- "119 (44 + 44 + 31)" ParameterControl
    Canvas ..> LayoutTable : places
    LayoutTable ..> ParameterSet : reads
    ParameterControl --> SessionRelay : reads and changes
```

```mermaid
sequenceDiagram
    participant JX as Input thread
    participant S as EditorSession
    participant R as SessionRelay
    participant W as Window
    participant C as Control
    actor U as User
    U->>C: moves the slider
    C->>S: change(parameter, value, user)
    S->>R: soundChanged
    R->>W: soundChanged
    W->>C: refresh
    C->>S: value(parameter)
    JX->>S: message received
    S->>R: dispatch request (any thread)
    R->>R: triggerAsyncUpdate
    Note over R: message thread
    R->>S: dispatch()
    S->>R: soundChanged
    alt window open
        R->>W: soundChanged
        W->>C: refresh
    else window closed
        R->>R: nothing to tell, the session keeps the value
    end
```

```mermaid
stateDiagram-v2
    [*] --> NotChosen
    NotChosen --> Open : port chosen
    NotChosen --> Failed : port refused
    Open --> Failed : port refused or disconnected
    Open --> NotChosen : "none" chosen
    Failed --> Open : port chosen
    Failed --> NotChosen : "none" chosen
```
