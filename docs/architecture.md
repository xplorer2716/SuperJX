# SuperJX architecture

How SuperJX is built and how its parts work together, for whoever changes its code. It implements RQ-DOC-004 to RQ-DOC-006.

- **What it describes**: the code. Where an ADR says something else, [section 7](#7-differences-between-the-adrs-and-the-code) tells it.
- **What it does not repeat**: the reasons of the decisions, which are in the [ADRs](../agnos-process/2.architecture/), and the exact
  text of the requirements, in [1.requirements](../agnos-process/1.requirements/). Search an identifier in
  [process.idx.md](../agnos-process/process.idx.md) to find its document.
- **How it stays true**: the four large pictures and the [table of section 8](#8-traceability) are made from the code, by the skill
  [`architecture-doc`](../.claude/skills/architecture-doc/SKILL.md), which also checks the names cited here (ADR-DOC-001).

**Contents**: [1 Context](#1-context) · [2 Layers](#2-layers-and-deliverables) · [3 Classes](#3-classes) ·
[4 Threads and locks](#4-threads-and-locks) · [5 Data](#5-data) · [6 Scenarios](#6-scenarios) ·
[7 Differences](#7-differences-between-the-adrs-and-the-code) · [8 Traceability](#8-traceability)

## 1. Context

SuperJX edits the sound of a Roland JX-10 with the Vecoven 3.x ROM. It makes no sound: it shows the two Tones and the Patch, sends
each change to the synthesizer and follows the changes made on it.

```mermaid
flowchart LR
    user(["User"])
    subgraph computer["Computer"]
        host["VST3 host"]
        plugin["SuperJX<br/>VST3 plugin"]
        app["SuperJX<br/>standalone program"]
        project[("Project of the host")]
        settings[("settings.json")]
    end
    jx["JX-10<br/>Vecoven 3.x ROM"]
    keys["Keyboard, controller<br/>or DAW port"]

    user --> plugin
    user --> app
    host -->|"automation, saved state"| plugin
    plugin -->|"changes to record"| host
    host --- project
    app --- settings
    plugin <-->|"SysEx or NRPN<br/>system MIDI ports"| jx
    app <-->|"SysEx or NRPN<br/>system MIDI ports"| jx
    keys -->|"notes, controllers, program changes"| app
```

| What shapes the architecture | Requirements | Answer |
|---|---|---|
| The JX-10 accepts messages slowly: 20 ms between two changes | RQ-MID-005, RQ-MID-006 | One queue of keys, not of messages, emptied by one thread (DEC-MID-003) |
| Four sources change the same sound: window, host, JX-10, controller | RQ-MID-007, RQ-MID-008, RQ-DAW-004, RQ-STA-007 | Each change carries its origin (DEC-MID-004, DEC-STA-010) |
| The audio thread must never wait | RQ-DAW-014 | Lock-free mailbox (DEC-DAW-005) |
| A played note cannot wait for the changes | RQ-STA-005, RQ-STA-015 | Separate line, sent first and without a pause (DEC-STA-007) |
| Hosts do not all pass SysEx | RQ-MID-001, RQ-DAW-008 | The plugin opens the ports of the system itself (DEC-MID-002, DEC-DAW-007) |
| No JX-10 is available to the tests | RQ-MID-012, RQ-BLD-003 | Ports behind interfaces, layers without user interface (DEC-MID-001, DEC-BLD-003) |

## 2. Layers and deliverables

One static library per layer (DEC-BLD-003), so that a forbidden dependency does not link. The test
`tests/structure/LayerIncludesTests.cpp` reads the includes too (RQ-BLD-004).

![Layers of SuperJX and the number of includes between them](images/architecture/layers.svg)

| Layer | Knows | Does not know | Decisions |
|---|---|---|---|
| `src/jx10` | Parameters of the ROM, SysEx messages | Ports, threads | DEC-PRM-001 to DEC-PRM-006 |
| `src/midi` | Ports, paced sending | The synthesizer, JUCE | DEC-MID-001, DEC-MID-003 |
| `src/editor` | The sound being edited, the transports | JUCE, the devices | DEC-MID-004 to DEC-MID-007, DEC-STA-007 to DEC-STA-012 |
| `src/midi_juce` | MIDI devices of the system, through JUCE | The synthesizer | DEC-MID-002, DEC-DAW-008 |
| `src/design` | Visual values, generated from `data/design-tokens.json` | Everything else | DEC-DSN-001 to DEC-DSN-004 |
| `src/plugin` | Host, settings, life of the session | — | ADR-DAW-001, ADR-STA-001 |
| `src/plugin/ui` | Drawing and gestures, names of the ports | Messages, opening of the ports | ADR-GUI-001, ADR-DSN-001 |

`src/plugin` and `src/plugin/ui` include each other: they are two folders of **one** target. `Processor` creates the window, which reads the
relay. The number of files counts headers and sources; `Tokens.hpp`, generated in the build folder, is not among them.

```mermaid
flowchart BT
    params["data/jx10-vecoven3.json"] -->|"EmbedFile.cmake"| jx10["superjx_jx10"]
    tokens["data/design-tokens.json"] -->|"DesignTokens.cmake"| design["superjx_design<br/>(headers only)"]
    font["Arimo typeface"] --> fontdata["superjx_fontdata"]
    midi["superjx_midi"]
    midi --> midijuce["superjx_midi_juce"]
    midi --> editor["superjx_editor"]
    jx10 --> editor
    midijuce --> shared["SuperJX<br/>(shared code)"]
    editor --> shared
    design --> shared
    fontdata --> shared
    shared --> vst["VST3 plugin"]
    shared --> standalone["Standalone program"]
    own["StandaloneApp, SettingsFile,<br/>ApplicationContent, SettingsView"] --> standalone
```

- The four sources at the bottom right are compiled in the program only: the plugin has no code to read its settings (RQ-STA-018, DEC-STA-005).
- The `core` preset builds the layers that need no device nor window: neither `midi_juce` nor the plugin; `plugin` builds everything (RQ-BLD-002, RQ-BLD-003). Each layer has its test
  program; the Steinberg validator checks the plugin (RQ-DAW-016, DEC-DAW-011).
- JUCE and Catch2 come at fixed versions (RQ-BLD-001, DEC-BLD-001, DEC-BLD-002, DEC-BLD-006).

A build becomes a delivery on GitHub. Each of the 15 workflows makes one archive, for one system in one configuration
(RQ-CIN-008 to RQ-CIN-010, DEC-CIN-010, DEC-CIN-011):

```mermaid
flowchart LR
    commit["Commit"] -->|"resolve-version"| version["Version<br/>date of the commit, stream"]
    version -->|"build-app"| build["Plugin, program, tests"]
    build -->|"package-deployment"| archive["Archive of one system<br/>and one configuration"]
    archive -->|"other branch, pull request"| run["Kept with the run"]
    archive -->|"push to dev"| pre["Pre-release"]
    archive -->|"tag"| release["Release"]
    cut["cut-deployment<br/>started by the owner on main"] -->|"sets the tag"| release
```

The version is compiled in the shared code, with an inventory of the third-party components in the SPDX format: the About window shows
both (RQ-BLD-009, RQ-BLD-011, DEC-BLD-007, DEC-BLD-010).

## 3. Classes

Relations read in the code by tree-sitter (DEC-DOC-002): "holds" is a member by value or by a smart pointer, "refers to" a member that
is a reference or a pointer. «interface» marks a class with pure virtual functions only, «abstract» one that has code too.

### 3.1 Whole program

![Main classes of SuperJX by layer](images/architecture/classes-overview.svg)

| Class | Role | Traceability |
|---|---|---|
| `Processor` | What the host sees. Holds the ports, the host parameters and the relay, for as long as the plugin lives | DEC-DAW-001, DEC-GUI-001 |
| `SessionRelay` | Only observer of the session. Brings the calls to the message thread, remembers the chosen ports and their failures, loads and saves projects, tells the window if there is one | DEC-GUI-002, DEC-GUI-007, RQ-GUI-012 |
| `EditorSession` | The sound being edited, seen from the message thread. Opens and closes the ports and the sending thread | DEC-MID-006, RQ-MID-001 |
| `SessionCore` | State of the session under one lock: values, queue, inbox, played line. No port, no thread, no clock | DEC-MID-003, DEC-MID-006, DEC-MID-007 |
| `SendingThread` | Only user of an open output. Asks its `MessageSource` what to send | DEC-MID-003, RQ-MID-011 |
| `HostParameters` | The 117 parameters of the host, with the exchange in both directions | DEC-DAW-003, DEC-DAW-004, DEC-DAW-010 |
| `SettingsKeeper` | Restores the settings of the program, then saves each choice | RQ-STA-003, DEC-STA-004 |

Four interfaces turn the dependencies around, so that the low layers know nothing of those above:

| Interface | Declared in | Implemented by | Purpose |
|---|---|---|---|
| `Ports`, `InputPort`, `OutputPort` | `src/midi` | `JucePorts`, `SimulatedPorts` | Tests without a device (DEC-MID-001) |
| `MessageSource` | `src/midi` | `SessionCore` | The thread does not know what it sends |
| `HostChanges` | `src/editor` | `HostParameters` | The session does not know the host (DEC-DAW-005) |
| `HostPlaying` | `src/editor` | `HostNotes` | The same for what the host plays (DEC-DAW-013) |
| `SessionObserver`, `RelayListener` | `src/editor`, `src/plugin` | `SessionRelay`, `EditorWindow` | The window can come and go (DEC-GUI-002) |

### 3.2 Session, sending and ports

![Classes of the editing session, of the sending and of the ports](images/architecture/classes-core.svg)

- The sound is three `SessionCore::Sound`: Tone A, Tone B, Patch. Each value is a `SessionCore::Cell`, found by its SysEx number, with the
  moment of its last change or sending, which decides whether a received value is older (DEC-MID-007).
- A `Key` of the queue names a value or a whole Tone or Patch, never its content. The message is made when it leaves, so it always holds
  the last value (RQ-MID-006, DEC-MID-003).
- `SysExEncoder` and `NrpnEncoder` say what they can carry; the rest of the program does not know the transport (DEC-MID-005).
- One `NrpnReader` for each input, for the numbers that come in several controllers (DEC-STA-009).
- `JucePorts::Output` holds a `Reservation`: two plugins of one process cannot use the same output (RQ-DAW-013, DEC-DAW-008).

### 3.3 Window

![Classes of the window](images/architecture/classes-window.svg)

- `ApplicationContent` holds the `EditorWindow` in the program, and the host holds it in a plugin. Both know it as a
  `juce::AudioProcessorEditor`, so the pictures have no arrow for it.
- `EditorWindow` is the only one that knows the scale; `Canvas` has a fixed logical size (RQ-DSN-008, DEC-DSN-007).
- No control holds a value: `ParameterControl` reads the session and gives it the gestures of the user (DEC-GUI-004).
- The places are computed from the parameter descriptions and the tokens, without JUCE, in `src/plugin/ui/ControlLayout.cpp` (DEC-GUI-003).
- The numbers of the Patch and of the Tones belong to their `SegmentDisplay`. The functions of `src/plugin/ui/NumberMenu.cpp` open the list,
  then the question before a loss, as asynchronous menus (DEC-SYC-004).
- `EditorWindow` holds the `AboutWindow`, in the program and in the plugin. It shows the version and the addresses, then the list of the
  third-party components, read in the inventory of the build (RQ-GUI-022, RQ-GUI-023, RQ-BLD-011).
  `InfoWindow` knows its content as a `juce::Component`, so the picture has no arrow to `AboutView` nor to `DependenciesView`.
- `StandaloneWindow`, `SettingsWindow`, `ApplicationContent` and `SettingsView` exist in the program only (DEC-STA-001, DEC-STA-014).

## 4. Threads and locks

```mermaid
flowchart LR
    subgraph audio["Audio thread of the host"]
        put["HostMailbox::put()"]
    end
    subgraph input["Thread of each MIDI input"]
        receive["SessionCore::receive()"]
        receivectl["SessionCore::receiveController()"]
    end
    subgraph core["SessionCore, under its lock"]
        values["Values"]
        queue["Queue of keys"]
        inbox["Inbox"]
        played["Played line"]
    end
    subgraph sending["Sending thread"]
        next["SessionCore::next()"]
        send["OutputPort::send()"]
    end
    subgraph message["Message thread"]
        dispatch["EditorSession::dispatch()"]
        window["Window, menus"]
        relay["SessionRelay"]
    end
    mailbox["HostMailbox<br/>atomic values"]

    put --> mailbox
    mailbox --> next
    receive --> inbox
    receivectl --> inbox
    receivectl --> played
    inbox --> dispatch
    dispatch --> values
    dispatch --> relay
    window --> values
    values --> queue
    queue --> next
    played --> next
    next --> send
    relay --> window
```

| Thread | Life | May | Must not |
|---|---|---|---|
| Message | The program or the host | Change the sound, open and close ports, draw | Wait for the queue. Closing or changing the output waits for the played messages, 100 ms at most, then for the current message |
| Sending | While an output is open (RQ-MID-009) | Call `OutputPort::send()`, which can block; apply the changes of the host | Call the window or the observer |
| MIDI input, one for each port | While the port is open | Fill the inbox and the played line | Wait for the message thread (DEC-STA-008) |
| Audio | The host | Write in the mailbox | Allocate, lock, call a device (RQ-DAW-014) |

**Who owns the state.** The message thread makes every change of the sound, except those of the host, which wait in the mailbox and are
applied under the lock by the first of three threads:

- the sending thread, just before it encodes a message, so that automation goes on when the message thread is busy (DEC-MID-006, DEC-DAW-005);
- the thread on which the host asks for the state of the project, whatever it is: `SessionCore::sound()` applies them first, so that
  the project holds the last values (RQ-DAW-006). DEC-MID-006 does not name this case (section 7);
- the message thread, every 20 ms, while no output is open, hence no sending thread (DEC-DAW-005).

In all cases, the window is told on the message thread.

**Locks.** An arrow means "can be taken while the first is held". There is no cycle.

```mermaid
flowchart LR
    chosen["SessionRelay::chosenMutex"] --> core["SessionCore::mutex"]
    core --> host["HostParameters::mutex"]
    core --> thread["SendingThread::mutex"]
    used["UsedOutputs::mutex<br/>(alone)"]
```

No port and no observer is called with the lock of `SessionCore` held: closing a port waits for the end of a reception, which needs this
lock (DEC-MID-006).

**Order of closing** in `EditorSession`: controller input, output with its thread, synthesizer input, then the state. The last played
messages have 100 ms at most to leave (RQ-STA-012, DEC-STA-015).

**Timers of the message thread**: 20 ms in `SessionRelay::HostReader`, useful only without an open output (DEC-DAW-005); 10 times per second in `HelpTip`, which reads the pointer (DEC-GUI-012); 25 times per
second for the lights of the ports, while the window is open (DEC-STA-016); 500 ms after the last change of size of the program
(DEC-STA-006); one retry after 100 ms when the program quits with a menu open.

## 5. Data

### 5.1 Description of the parameters

`data/jx10-vecoven3.json` holds the 44 Tone and 33 Patch parameters of the ROM, both names and 7 bytes without a description. It is
embedded at build and read by `ParameterSet` at first use (RQ-PRM-001 to RQ-PRM-003, DEC-PRM-002). It is the only source for the
SysEx numbers, the NRPN numbers, the texts of the window, the host parameters and the starting sound (RQ-MID-014).

```mermaid
classDiagram
    class ParameterSet {
        find(identifier)
        findBySysex(level, number)
        findByControl(number)
    }
    class Parameter {
        id
        sysexNumber
        controlNumber
        minimum, maximum, initial
        displayText(raw)
    }
    class SoundChoice {
        target
        identifier()
        changeAt(position)
    }
    class HostParameter
    class ControllerAssignment {
        controller
    }
    ParameterSet "1" *-- "77" Parameter
    SoundChoice --> "1..2" Parameter : described, extension
    SoundChoice <|-- HostParameter
    ControllerAssignment *-- SoundChoice
```

The 117 `SoundChoice` are the 44 parameters of each Tone and those of the Patch, less its Tone numbers; a key mode or a bend range is
one choice for two parameters (RQ-DAW-002, DEC-STA-012).

### 5.2 What is saved

| Data | Where | Written by | Content | Traceability |
|---|---|---|---|---|
| `ProjectState` | Project of the host | `Processor::getStateInformation()` | JSON: format, ROM, bytes of both Tones and of the Patch in hexadecimal, `MidiSettings` | RQ-DAW-006, RQ-DAW-007, DEC-DAW-006 |
| `MidiSettings`, `ControllerSettings`, width of the window | `SuperJX/settings.json` in the data folder of the user | `SettingsKeeper` | JSON: ports, channel, transport, delay, confirmation of the loss of edits, then the optional parts of the program | RQ-STA-003, RQ-STA-019, RQ-SYC-006, DEC-STA-004, DEC-STA-006, DEC-STA-013 |

```mermaid
classDiagram
    direction LR
    class ProjectState {
        sound
        settings
    }
    class MidiSettings {
        input, output
        channel
        transport
        delay
        confirmsLoss
    }
    class LoadedSettings {
        settings
        windowWidth
        controller
    }
    class ControllerSettings {
        port
        playingChannel
        releasesNotes
        assignments
    }
    class PortInfo {
        identifier
        name
    }
    ProjectState *-- MidiSettings
    LoadedSettings *-- MidiSettings
    LoadedSettings *-- ControllerSettings
    MidiSettings o-- "0..2" PortInfo
    ControllerSettings o-- "0..1" PortInfo
```

`LoadedSettings` is what `settings.json` gives. A port is saved with its identifier and its name, to be found again (6.1).

A text is checked whole before anything changes: a fault refuses it all (RQ-DAW-012, RQ-STA-004). A project never holds the
controller settings (RQ-STA-018). SuperJX has no library of sounds yet.

### 5.3 Messages of the JX-10

| Message | Carries | Sent for | Received from |
|---|---|---|---|
| IPR (`ParameterMessage`) | One or more values | One change, with SysEx | JX-10, controller |
| APR (`SoundMessage`) | A whole Tone or Patch | Copy of a Tone, whole sound of a project or on request, sound received from the controller | JX-10, controller |
| PGR (`ProgramMessage`) | A program number | Never | JX-10 |
| BLD (`BulkToneMessage`) | A Tone of the memory | Never | Decoded, then ignored by the session |
| NRPN | One value of a Tone, or of both, in three controllers | One change, with NRPN; one for both Tones when A+B is on | JX-10, controller |

RQ-SYX-001 to RQ-SYX-008, RQ-MID-003, RQ-MID-015, RQ-STA-020, RQ-STA-021.

## 6. Scenarios

The coloured boxes are the threads. `SessionCore` stands apart: every thread calls it, one at a time, under its lock. Each scenario names
its functions as they are in the code.

### 6.1 Start of the standalone program

Restores the ports without sending anything: the sound of the JX-10 is not touched (RQ-STA-003, RQ-STA-004, RQ-DAW-010).

```mermaid
sequenceDiagram
    autonumber
    box rgb(253,232,215) Message thread
        participant A as StandaloneApp
        participant K as SettingsKeeper
        participant R as SessionRelay
        participant S as EditorSession
        participant P as JucePorts
        participant W as StandaloneWindow
    end
    box rgb(220,235,250) Under its lock
        participant C as SessionCore
    end
    A->>R: Processor(), which holds the ports and the relay
    R->>S: constructor, no port is opened
    S->>C: starting sound, unconfirmed
    A->>K: constructor
    K->>K: SettingsFile::load()
    K->>R: applySettings()
    R->>S: channel, transport, delay
    R->>P: inputs(), outputs()
    Note over R: port found by identifier, else by its only name
    alt saved port not in the list
        R->>R: failure kept under the saved name, nothing is opened
    else found
        R->>S: chooseInput(), chooseOutput()
        S->>P: openInput(), openOutput()
        alt output opened
            S->>S: SendingThread created
            S->>C: startOutput()
        else refused
            S-->>R: portFailed(), kept for the window
        end
    end
    K->>R: applyController(), third port and assignments
    opt file refused
        K-->>A: report(), shown later, the initial settings are in use
    end
    K->>R: onChoice(), each later choice is saved
    A->>W: constructor
    W->>R: offerController()
    W->>W: Canvas reads the whole state and shows it
    W->>R: setListener(), by EditorWindow
```

Decisions: DEC-STA-001, DEC-STA-004, DEC-STA-013, DEC-GUI-002, DEC-MID-002. In a host, the same `Processor` is created without
`SettingsKeeper`, and the ports come from the project (6.5).

### 6.2 Change made by the user

The slider never waits for the MIDI cable (RQ-MID-011), and only the last value leaves (RQ-MID-006).

```mermaid
sequenceDiagram
    autonumber
    actor U as User
    box rgb(253,243,207) Message thread
        participant G as ParameterControl
        participant S as EditorSession
        participant R as SessionRelay
        participant W as EditorWindow
    end
    box rgb(220,235,250) Under its lock
        participant C as SessionCore
    end
    box rgb(220,243,228) Sending thread
        participant T as SendingThread
        participant O as OutputPort
    end
    U->>G: moves the cutoff of Tone A to 60
    G->>S: change(cutoff, 60, user)
    S->>C: change()
    C->>C: value written, key queued if the transport carries it
    C-->>S: what to tell, both Tones if A+B is on
    S->>T: wake()
    S->>R: soundChanged()
    R->>R: report() to the host, see 6.4
    R->>W: soundChanged(), the control reads the value again
    U->>G: 64, before the message has left
    G->>S: change(cutoff, 64, user)
    S->>C: change(), the key keeps its place
    T->>C: next(now)
    alt pause of 20 ms over
        C-->>T: message made now, with 64
        T->>O: send()
        T->>C: sent(), the pause starts at the end of the last byte
    else
        C-->>T: time of the next question
        T->>T: waits, or is woken
    end
```

RQ-TON-001, RQ-TON-003, RQ-MID-005, RQ-GUI-016; DEC-MID-003, DEC-MID-004, DEC-GUI-004. The A+B link acts for the origin `user` only.
Without an open output, the value is kept and nothing is queued (RQ-MID-009).

### 6.3 Change made on the JX-10

```mermaid
sequenceDiagram
    autonumber
    participant JX as JX-10
    box rgb(213,240,239) Input thread
        participant I as JucePorts::Input
    end
    box rgb(220,235,250) Under its lock
        participant C as SessionCore
    end
    box rgb(253,232,215) Message thread
        participant R as SessionRelay
        participant S as EditorSession
        participant W as EditorWindow
    end
    JX->>I: IPR, APR, PGR or NRPN
    I->>C: receive(opening, bytes)
    C->>C: decoded, then put in the inbox with its moment
    C->>R: dispatch asked, once until it starts
    Note over R: AsyncUpdater, on the message thread
    R->>S: dispatch()
    S->>C: startDispatch(), number of messages to apply
    loop each message
        S->>C: applyNext()
        alt value waits, is leaving, or was changed or sent later
            C-->>S: nothing, the value of the editor wins
        else
            C-->>S: SoundChange, origin synth
            S->>R: soundChanged(), nothing is queued
            R->>W: soundChanged()
        end
    end
```

- No loop: a value with the origin `synth` is never sent back (RQ-MID-008, DEC-MID-004).
- The editor wins over a value received before its own change, since its message reaches the JX-10 last (DEC-MID-007).
- A program change gives a number, not values: the Tone, or the Patch with both Tones, is marked as unconfirmed until its APR message
  comes (RQ-MID-013).
- The inbox holds 4096 messages. Beyond, the oldest is lost; if it came from the present synthesizer input, the whole sound
  becomes unconfirmed.

### 6.4 Automation by the host

```mermaid
sequenceDiagram
    autonumber
    participant H as VST3 host
    box rgb(255,228,230) Audio thread
        participant M as HostMailbox
    end
    box rgb(220,243,228) Sending thread
        participant T as SendingThread
        participant O as OutputPort
    end
    box rgb(220,235,250) Each under its lock
        participant C as SessionCore
        participant P as HostParameters
    end
    box rgb(253,232,215) Message thread
        participant R as SessionRelay
        participant W as EditorWindow
    end
    H->>M: parameter set, put(), two atomic writes
    H->>M: newer value, replaces the first
    T->>C: next(now), after one delay at most
    C->>P: take()
    P->>M: take(), each parameter in turn
    P->>P: takeEcho(), drops what comes back from report()
    P-->>C: changes, origin host
    C->>C: written and queued, without the A+B link
    C->>R: dispatch asked
    C-->>T: oldest key encoded
    T->>O: send()
    R->>W: soundChanged(), by dispatch()
    Note over H,W: the other direction
    R->>P: report(), after a change of the user, the JX-10 or a project
    P->>H: setValueNotifyingHost(), within a gesture, its lock released
    H->>M: the same value comes back
    Note over P: known for one second, ignored by takeEcho()
```

RQ-DAW-001 to RQ-DAW-005, RQ-DAW-014, RQ-DAW-015; DEC-DAW-005, DEC-DAW-010, DEC-DAW-012. A change that has no host parameter, such as a
name, only marks the project as modified (`Processor::tellModified()`). Without an open output there is no sending thread: `SessionRelay::HostReader` calls `EditorSession::readHostChanges()` every 20 ms.

The notes, controllers, pitch bend and aftertouch of the track take another way: `Processor::processBlock()` gives them to `HostNotes::add()`,
a line without a lock, and `SessionCore::next()` reads it every millisecond on the sending thread. They then leave before the parameter
changes, like what the controller input plays (RQ-DAW-018, RQ-DAW-020, DEC-DAW-013).

### 6.5 Reload of a project

```mermaid
sequenceDiagram
    autonumber
    participant H as VST3 host
    box rgb(253,232,215) Message thread
        participant P as Processor
        participant R as SessionRelay
        participant S as EditorSession
    end
    box rgb(220,235,250) Under its lock
        participant C as SessionCore
    end
    box rgb(220,243,228) Sending thread
        participant T as SendingThread
    end
    participant JX as JX-10
    H->>P: setStateInformation()
    P->>R: loadProject(text)
    R->>R: projectStateFromJson(), the whole text is checked
    alt fault
        R-->>P: false, nothing has changed, reason kept
    else valid
        R->>S: replaceSound(), before any port opens
        S->>C: replaceSound(), queue emptied, sound unconfirmed
        S-->>R: soundChanged(), origin project
        R->>R: applySettings(), channel, transport, delay, then ports as in 6.1
        R->>S: sendSound()
        S->>C: sendSound()
        alt SysEx chosen and output open
            C->>C: Patch, Tone A, Tone B queued
            S->>T: wake()
            T->>C: next(now)
            T->>JX: APR Patch, APR Tone A, APR Tone B
        else output chosen, but not open or with NRPN
            C-->>S: nothing queued
            R->>R: UnsentSound, with its reason, and the warning of 6.7 if NRPN is the only one
        else no output chosen
            C-->>S: nothing queued, nothing to report
        end
    end
```

- The Patch goes first, because its Tone numbers could make the JX-10 load its own Tones after those of the project (RQ-DAW-008).
- The sound comes before the ports, so that nothing of the earlier sound can leave by the output of the project.
- `UnsentSound` stays until the sound is sent on request (RQ-DAW-011, RQ-DAW-017). The memory of the JX-10 is not written (RQ-DAW-009).
- Saving is the other way: `Processor::getStateInformation()` calls `SessionRelay::projectText()`, from any thread.

DEC-DAW-006, DEC-DAW-009.

### 6.6 Note and program change from the controller

Standalone program only (RQ-STA-018).

```mermaid
sequenceDiagram
    autonumber
    participant K as Keyboard
    box rgb(213,240,239) Controller input thread
        participant I as JucePorts::Input
    end
    box rgb(220,235,250) Under its lock
        participant C as SessionCore
    end
    box rgb(220,243,228) Sending thread
        participant T as SendingThread
    end
    box rgb(253,232,215) Message thread
        participant R as SessionRelay
        participant S as EditorSession
    end
    participant JX as JX-10
    K->>I: note on
    I->>C: receiveController()
    C->>C: play(), on the playing channel
    C->>T: wake()
    T->>C: next(now), the played line goes before the queue
    T->>JX: note on, without any pause
    K->>I: program change
    I->>C: receiveController()
    C->>C: selectPatch(), waiting changes dropped
    opt release of the notes chosen
        C->>C: all notes off, played first
    end
    C->>R: dispatch asked
    R->>S: dispatch()
    T->>JX: program change, on the control channel
    S->>C: applyNext()
    C-->>S: Patch and both Tones unconfirmed
    K->>I: assigned controller
    I->>C: receiveController(), put in the inbox
    C->>R: dispatch asked
    R->>S: dispatch()
    S->>C: applyNext(), change with the origin user
    S->>T: wake()
    T->>JX: IPR or NRPN, after the pause
```

- A note never waits for the message thread, nor for the pause between two changes (RQ-STA-005, RQ-STA-015, DEC-STA-007, DEC-STA-008).
- What waited for the earlier Patch must not change the new one (RQ-STA-006, DEC-STA-011).
- A Patch chosen in the window takes the same way, from `choosePatch()` on (RQ-SYC-002, DEC-SYC-001). Its Tone numbers are unknown until the
  PGR messages of the answer (RQ-SYC-004). A Tone is chosen by a Patch parameter, through the queue (RQ-SYC-003, DEC-SYC-002).
- The sending thread judges the answer to this choice 500 ms after the program change: begun but not whole, and without any edit, the Patch is
  asked once more by `judgeAnswer()` (RQ-SYC-007, DEC-SYC-006).
- While this answer is expected, an edit is one if it is newer than the program change, not than the answer (DEC-SYC-003).
- An edit mark for each of the three parts says what a choice would lose; it is computed again at each PGR and APR (RQ-SYC-005, DEC-SYC-003).
- A controller is looked for in the assignments first, then as a part of an NRPN change, else it is played (RQ-STA-007, RQ-STA-009, RQ-STA-021).
- A SysEx or NRPN change keeps its Tone, whatever the link: origin `controller` (RQ-STA-020, DEC-STA-010).
- The pointer wins over a controller on the same parameter (RQ-STA-010).

### 6.7 Function without a transport

NRPN reaches the Tone parameters only (RQ-MID-004). What it cannot carry is shown, never lost silently (RQ-GUI-013, RQ-GUI-021).

```mermaid
sequenceDiagram
    autonumber
    actor U as User
    participant H as VST3 host
    box rgb(253,232,215) Message thread
        participant R as SessionRelay
        participant S as EditorSession
        participant W as Canvas
    end
    box rgb(220,235,250) Under its lock
        participant C as SessionCore
    end
    U->>R: chooseTransport(nrpn)
    R->>S: chooseTransport()
    S->>C: chooseTransport(), drops the keys that NRPN cannot carry
    C-->>R: true if something was dropped
    R->>W: connectionChanged()
    W->>S: unavailability() of each control
    W->>W: Patch, names and copies greyed
    H->>C: Patch parameter automated by 6.4, kept but not queued
    S->>R: soundChanged()
    R->>S: unavailability()
    R->>R: noteSending(), sending blocked if an output is open
    R->>W: soundChanged()
    W->>W: "NOT SENT: NEEDS SYSEX"
    alt SysEx chosen
        U->>R: chooseTransport(sysEx)
        R->>W: connectionChanged(), warning removed
    else another change leaves, 2 seconds later at least
        R->>W: soundChanged(), warning removed
    end
```

DEC-MID-005, DEC-GUI-007. Choosing SysEx again does not send the values that were blocked.

### 6.8 Loss of a port, then closing

```mermaid
sequenceDiagram
    autonumber
    participant Y as System
    box rgb(253,232,215) Message thread
        participant L as ListWatch
        participant S as EditorSession
        participant R as SessionRelay
        participant W as EditorWindow
    end
    box rgb(220,235,250) Under its lock
        participant C as SessionCore
    end
    box rgb(220,243,228) Sending thread
        participant T as SendingThread
        participant O as JucePorts::Output
    end
    Y->>L: list of devices changed, listChanged()
    L->>O: marked as gone, send() will refuse
    L->>S: closeMissingPorts()
    S->>C: finishOutput(), 100 ms at most, then stopOutput()
    S->>T: destroyed, waits for the end of the current message
    T->>O: closed, its reservation ends
    S->>R: portFailed(output, disconnected)
    R->>W: connectionChanged(), name and failure shown
    Note over S,R: the session goes on, and the port stays the chosen one
    opt the sending fails before the list changes
        O-->>T: send() is false
        T->>C: failed(), the thread ends
        C->>R: dispatch asked
        R->>S: dispatch(), takeFailure(), closeOutput()
        S->>R: portFailed()
    end
    Note over Y,O: end of the program or of the plugin
    R->>S: destroyed
    S->>S: closeController(), then closeOutput()
    S->>S: input closed, then the state
```

RQ-MID-010, RQ-MID-009, RQ-STA-012; DEC-MID-002, DEC-STA-015. The state of a side of the connection, kept by `SessionRelay`:

```mermaid
stateDiagram-v2
    [*] --> notChosen
    notChosen --> open : choosePort()
    notChosen --> failed : port refused or missing
    open --> failed : portFailed()
    open --> notChosen : closePort()
    failed --> open : choosePort()
    failed --> notChosen : closePort()
```

## 7. Differences between the ADRs and the code

The decisions are followed, except on one point: DEC-MID-006 names the sending thread as the only one, beside the message thread, that
applies the values of the host, whereas `SessionCore::sound()` applies them too, on the thread that asks for the state of the project.

Some names and details of the ADR diagrams, drawn before the code, are not those of the code:

| ADR | In its diagrams | In the code |
|---|---|---|
| ADR-MID-001 | Interface "Transport", with "SysexTransport" and "NrpnTransport" | Interface `Encoder`, with `SysExEncoder` and `NrpnEncoder`; `Transport` is the enumeration of the choice |
| ADR-MID-001 | The sending thread and the queue are linked to `EditorSession` | `SessionCore` holds the queue and is the `MessageSource` of the thread |
| ADR-MID-001 | "MidiInputPort", "MidiOutputPort", "JuceInput", "JuceOutput", "SimulatedInput", "SimulatedOutput" | `InputPort`, `OutputPort`, `JucePorts::Input`, `JucePorts::Output`, `SimulatedPorts::Input`, `SimulatedPorts::Output` |
| ADR-GUI-001 | `ParameterControl` is linked to the relay, and held by `Canvas` | It refers to `EditorSession`, and `ControlSections` holds it, in a `ToneColumn` or in the `PatchArea` |
| ADR-DAW-001 | "SuperJxProcessor" holds the mailbox, which has "write" and "takeChanges" and gives its changes to the session | `Processor` holds `HostParameters`, which holds `HostMailbox`, with `HostMailbox::put()` and `HostMailbox::take()`; the session asks for the changes through `HostChanges` |
| ADR-DAW-001 | The ports are opened before the sound is loaded, by "load(sound)" | `replaceSound()` comes before the ports, then `sendSound()` (6.5) |
| ADR-DAW-001 | "OutputReservation", linked to the session | `Reservation`, held by `JucePorts::Output` |
| ADR-STA-001 | The application holds `SettingsFile`, the window holds `MainMenu` | `SettingsKeeper` holds the file, `ApplicationContent` holds the menu |
| ADR-STA-002 | Classes "PlayedLine" and "Inbox" | Members of `SessionCore` |
| ADR-STA-002 | "positionFor", in `SoundChoice` | `SoundChoice::changeFor()` |

Points that the architecture leaves open:

- **Two hosts tried**: the plugin works in FL Studio and in Cubase on Windows; the keyboard focus and the other hosts are to be confirmed
  (TASK-DAW-003).
- **Reservation inside one process only**: a host that gives each plugin its own process hides it (ADR-DAW-001).
- **A device that leaves and comes back in less than about 500 ms** is not seen, and its ports stay dead until they are opened again (ADR-MID-001).

## 8. Traceability

The table comes from the identifiers written in the ADRs, in the comments of the code and in the tests (DEC-DOC-005). A file without a
folder prefix is in `src/` or `tests/`, as the column says; the others are given from the root.

The column of the decisions gives those that cite the requirement or that it cites; if there is none, the ADRs whose text cites it. A dash
means that no ADR does; a comment of the code can name a decision all the same, as DEC-MID-002 for RQ-MID-010.

A requirement without code or without test is not always a fault:

| Requirement | Gap | Reason |
|---|---|---|
| RQ-GUI-019 | No code | Withdrawn by the owner; a test proves that the drawings are gone |
| RQ-SYX-010 | No code | Property of the conversions, proved by the tests on real files |
| RQ-BLD-001, RQ-BLD-005 | No test | Proved by the build itself |
| RQ-BLD-008 | No code, no test | Answered by `build-superjx-release-no-tests.bat`, a kind of file that the table does not read; run by hand |

The features about the project itself (FTR-DOC-001, FTR-IDX-001) are not in the table.

<!-- traceability: written by the skill architecture-doc, never by hand -->

<details>
<summary><b>FTR-BLD-001</b> Project build (13 requirements)</summary>

Source: [FTR-BLD-001-project-build.md](../agnos-process/1.requirements/FTR-BLD-001-project-build.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-BLD-001** Dependency retrieval at fixed versions | DEC-BLD-001 | `.claude/skills/linux-checks/scripts/checks.sh`, `CMakeLists.txt` | — |
| **RQ-BLD-002** Plugin and standalone deliverables | ADR-BLD-001 | `.claude/skills/linux-checks/SKILL.md`, `.claude/skills/linux-checks/scripts/checks.sh`, `plugin/CMakeLists.txt`, `plugin/Processor.cpp`, `plugin/StandaloneApp.cpp` | `plugin/ProcessorTests.cpp` |
| **RQ-BLD-003** Test execution without user interface | DEC-CIN-005, DEC-DSN-004, DEC-PRM-002 | `.claude/skills/linux-checks/SKILL.md`, `.claude/skills/linux-checks/scripts/checks.sh`, `.github/workflows/linux-headless-release.yml`, `CMakeLists.txt` | `CMakeLists.txt`, `design/DocumentText.hpp`, `design/LayoutTests.cpp`, `structure/IntegrationWorkflowTests.cpp` |
| **RQ-BLD-008** Deliverable build by one Windows script | — | — | — |
| **RQ-BLD-009** Version derivation from the commit | DEC-BLD-007 | `.github/actions/build-app/action.yml`, `.github/actions/resolve-version/action.yml`, `.github/actions/resolve-version/resolve-version.sh`, `CMakeLists.txt`, `plugin/CMakeLists.txt` | `CMakeLists.txt`, `plugin/VersionTests.cpp`, `structure/VersionTests.cpp`, `workflows/ResolveVersionTests.sh` |
| **RQ-BLD-010** Version identity of the deliverables | DEC-BLD-009 | `plugin/CMakeLists.txt`, `plugin/StandaloneApp.cpp`, `plugin/ui/AboutView.cpp` | `CMakeLists.txt`, `plugin/VersionTests.cpp`, `ui/AboutTests.cpp` |
| **RQ-BLD-011** Component inventory of the program | DEC-BLD-010 | `CMakeLists.txt`, `plugin/CMakeLists.txt`, `plugin/Inventory.cpp` | `CMakeLists.txt`, `plugin/InventoryTests.cpp`, `structure/Dependencies.cpp`, `structure/InventoryTests.cpp`, `ui/ComponentListTests.cpp` |
| **RQ-BLD-012** Icon of the program | DEC-BLD-012 | `CMakeLists.txt`, `plugin/CMakeLists.txt`, `plugin/StandaloneApp.cpp` | `CMakeLists.txt` |
| **RQ-BLD-013** Start without an installed runtime | DEC-BLD-011 | `CMakeLists.txt` | `CMakeLists.txt`, `plugin/WindowsImportsTest.cmake` |
| **RQ-BLD-004** Dependency direction between layers | DEC-BLD-003, DEC-DSN-004 | `CMakeLists.txt`, `design/CMakeLists.txt`, `tools/hardware_check/CMakeLists.txt` | `design/TokensTests.cpp`, `structure/LayerIncludes.cpp`, `structure/LayerIncludesTests.cpp` |
| **RQ-BLD-005** Compiler warning count | DEC-BLD-004, DEC-CIN-004, DEC-CIN-014 | `CMakeLists.txt` | — |
| **RQ-BLD-006** Licence compatibility of dependencies | DEC-BLD-002, DEC-BLD-010, DEC-DSN-009 | `CMakeLists.txt`, `plugin/CMakeLists.txt`, `plugin/ui/SegmentShapes.cpp` | `structure/Dependencies.cpp`, `structure/DependenciesTests.cpp`, `structure/InventoryTests.cpp`, `ui/FontsTests.cpp` |
| **RQ-BLD-007** Static analysis finding count | — | `.claude/skills/code-analysis/SKILL.md`, `.claude/skills/code-analysis/scripts/analyse.sh`, `jx10/SysEx.cpp`, `tools/hardware_check/StreamTerminal.cpp` | `ui/ControlsTests.cpp` |

</details>

<details>
<summary><b>FTR-CIN-001</b> Continuous integration (14 requirements)</summary>

Source: [FTR-CIN-001-continuous-integration.md](../agnos-process/1.requirements/FTR-CIN-001-continuous-integration.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-CIN-001** Build check at each push | DEC-CIN-001, DEC-CIN-002, DEC-CIN-003, DEC-CIN-017 | `.github/actions/build-app/action.yml`, `tools/workflows/generate_workflows.py` | `CMakeLists.txt`, `structure/IntegrationWorkflowTests.cpp` |
| **RQ-CIN-002** Check of the lower layers by hand | DEC-CIN-001, DEC-CIN-002 | `.github/workflows/linux-headless-release.yml` | `PendingMessages.cpp`, `structure/IntegrationWorkflowTests.cpp` |
| **RQ-CIN-003** Cancellation of outdated checks | DEC-CIN-002, DEC-CIN-017 | `.github/workflows/linux-headless-release.yml`, `.github/workflows/linux-x64-debug-canary.yml`, `.github/workflows/linux-x64-debug-preprod.yml`, `.github/workflows/linux-x64-release-canary.yml`, `.github/workflows/linux-x64-release-preprod.yml`, `.github/workflows/macos-arm64-debug-canary.yml`, `.github/workflows/macos-arm64-debug-preprod.yml`, `.github/workflows/macos-arm64-release-canary.yml`, `.github/workflows/macos-arm64-release-preprod.yml`, `.github/workflows/windows-x64-debug-canary.yml`, `.github/workflows/windows-x64-debug-preprod.yml`, `.github/workflows/windows-x64-release-canary.yml`, `.github/workflows/windows-x64-release-preprod.yml`, `tools/workflows/generate_workflows.py` | `structure/IntegrationWorkflowTests.cpp` |
| **RQ-CIN-004** Refusal of skipped tests | DEC-CIN-006 | `.github/actions/build-app/action.yml`, `.github/workflows/linux-headless-release.yml` | `structure/IntegrationWorkflowTests.cpp` |
| **RQ-CIN-005** Failure details in the check log | DEC-CIN-001 | `.github/actions/build-app/action.yml` | `structure/IntegrationWorkflowTests.cpp` |
| **RQ-CIN-008** Pre-release at each change of dev | DEC-CIN-013, DEC-CIN-018 | `.github/actions/publish-deployment/action.yml`, `.github/actions/publish-deployment/publish-deployment.sh`, `tools/workflows/generate_workflows.py` | `CMakeLists.txt`, `structure/IntegrationWorkflowTests.cpp`, `workflows/PublishDeploymentTests.sh` |
| **RQ-CIN-009** Production release from main on request | DEC-CIN-018 | `.github/actions/publish-deployment/action.yml`, `.github/actions/publish-deployment/publish-deployment.sh`, `.github/workflows/cut-deployment.yml`, `tools/workflows/generate_workflows.py` | `CMakeLists.txt`, `structure/IntegrationWorkflowTests.cpp`, `workflows/PublishDeploymentTests.sh` |
| **RQ-CIN-010** Content of a delivery archive | DEC-CIN-016 | `.github/actions/package-deployment/action.yml`, `.github/actions/package-deployment/package-deployment.sh` | `CMakeLists.txt`, `workflows/PackageDeploymentTests.sh` |
| **RQ-CIN-011** Notes of a release | — | `.github/actions/publish-deployment/action.yml`, `.github/actions/publish-deployment/publish-deployment.sh`, `tools/workflows/generate_workflows.py` | `CMakeLists.txt`, `workflows/PublishDeploymentTests.sh` |
| **RQ-CIN-012** Provenance of a published archive | DEC-CIN-015 | `tools/workflows/generate_workflows.py` | `structure/IntegrationWorkflowTests.cpp` |
| **RQ-CIN-013** Start check of the macOS program | — | `.github/actions/screenshot-macos-app/action.yml`, `tools/workflows/generate_workflows.py` | `structure/IntegrationWorkflowTests.cpp` |
| **RQ-CIN-014** User manual beside the archives | ADR-DOC-002 | — | — |
| **RQ-CIN-006** Highest price of a check | DEC-CIN-003, DEC-CIN-007 | `tools/workflows/generate_workflows.py` | `structure/IntegrationWorkflowTests.cpp` |
| **RQ-CIN-007** Rights of the workflows | DEC-CIN-009, DEC-CIN-015 | `.github/workflows/cut-deployment.yml`, `tools/workflows/generate_workflows.py` | `structure/IntegrationWorkflowTests.cpp` |

</details>

<details>
<summary><b>FTR-DAW-001</b> Host integration (20 requirements)</summary>

Source: [FTR-DAW-001-host-integration.md](../agnos-process/1.requirements/FTR-DAW-001-host-integration.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-DAW-001** Automation of Tone parameters | DEC-DAW-003, DEC-STA-012 | `editor/SoundChoices.cpp`, `jx10/ParameterSet.cpp`, `plugin/HostParameters.cpp`, `plugin/Processor.cpp` | `editor/SoundChoicesTests.cpp`, `jx10/ParameterSetTests.cpp`, `plugin/HostBench.hpp`, `plugin/HostParametersTests.cpp` |
| **RQ-DAW-002** Automation of Patch parameters | DEC-DAW-003 | `editor/SessionCore.cpp`, `editor/SoundChoices.cpp`, `jx10/ParameterSet.cpp`, `plugin/HostParameters.cpp` | `editor/HostChangesTests.cpp`, `editor/SoundChoicesTests.cpp`, `jx10/ParameterSetTests.cpp`, `plugin/HostAutomationTests.cpp`, `plugin/HostParametersTests.cpp` |
| **RQ-DAW-003** Permanence of automation identifiers | DEC-DAW-004, DEC-DAW-014 | `editor/SoundChoices.cpp` | `plugin/HostBench.hpp`, `plugin/HostParametersTests.cpp`, `plugin/host_parameters.txt` |
| **RQ-DAW-004** Sending of host changes | DEC-MID-004 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `editor/SoundChoices.cpp`, `plugin/HostParameters.cpp`, `plugin/SessionRelay.cpp` | `editor/HostChangesTests.cpp`, `plugin/HostAutomationTests.cpp`, `plugin/HostBench.hpp` |
| **RQ-DAW-005** Report of changes to the host | DEC-DAW-010 | `editor/SoundChoices.cpp`, `plugin/HostParameters.cpp`, `plugin/Processor.cpp`, `plugin/SessionRelay.cpp` | `plugin/HostBench.hpp`, `plugin/HostReportTests.cpp`, `plugin/ProjectStateTests.cpp` |
| **RQ-DAW-006** Sound saved in the project | DEC-DAW-006 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/HostParameters.cpp`, `plugin/Processor.cpp`, `plugin/ProjectState.cpp`, `plugin/SessionRelay.cpp` | `editor/WholeSoundTests.cpp`, `plugin/ProjectSendingTests.cpp`, `plugin/ProjectStateTests.cpp` |
| **RQ-DAW-007** MIDI settings saved in the project | DEC-DAW-006, DEC-STA-004 | `plugin/JsonText.cpp`, `plugin/Processor.cpp`, `plugin/ProjectState.cpp`, `plugin/SessionRelay.cpp` | `plugin/ProjectSendingTests.cpp`, `plugin/ProjectStateTests.cpp` |
| **RQ-DAW-008** Sound sent on project reload | DEC-DAW-009 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp` | `editor/WholeSoundTests.cpp`, `plugin/ProjectSendingTests.cpp` |
| **RQ-DAW-009** Preservation of the synthesizer memory | — | `editor/SessionCore.cpp` | `editor/WholeSoundTests.cpp`, `plugin/ProjectSendingTests.cpp` |
| **RQ-DAW-010** Silence without a saved state | — | `plugin/SessionRelay.cpp` | `plugin/ProjectSendingTests.cpp`, `plugin/SessionRelayTests.cpp` |
| **RQ-DAW-011** Reload without an available output | — | `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp` | `plugin/ProjectSendingTests.cpp`, `ui/ConnectionPanelTests.cpp` |
| **RQ-DAW-012** Rejection of an unreadable state | DEC-DAW-006 | `plugin/JsonText.cpp`, `plugin/Processor.cpp`, `plugin/ProjectState.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp` | `plugin/ProcessorTests.cpp`, `plugin/ProjectStateTests.cpp`, `ui/ConnectionPanelTests.cpp` |
| **RQ-DAW-013** Single plugin per MIDI output | DEC-DAW-008 | `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp` | `plugin/ProjectSendingTests.cpp` |
| **RQ-DAW-017** Sound sending on request | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp` | `editor/WholeSoundTests.cpp`, `plugin/ProjectSendingTests.cpp`, `ui/ConnectionPanelTests.cpp` |
| **RQ-DAW-018** Transmission of the playing of the host | DEC-DAW-001, DEC-DAW-003 | `editor/SessionCore.cpp`, `plugin/HostNotes.cpp`, `plugin/Processor.cpp` | `editor/HostPlayingTests.cpp`, `plugin/HostAutomationTests.cpp`, `plugin/HostNotesTests.cpp` |
| **RQ-DAW-019** End of the notes held by the host | DEC-DAW-013 | `editor/SessionCore.cpp`, `plugin/HostNotes.cpp` | `editor/HostPlayingTests.cpp`, `plugin/HostNotesTests.cpp` |
| **RQ-DAW-014** Audio thread load | DEC-DAW-005, DEC-DAW-012 | `plugin/HostMailbox.cpp`, `plugin/HostNotes.cpp`, `plugin/HostParameters.cpp` | `editor/HostChangesTests.cpp`, `plugin/HostAutomationTests.cpp` |
| **RQ-DAW-015** Delay of automated changes | DEC-DAW-005, DEC-DAW-012 | `editor/SessionCore.cpp` | `editor/HostChangesTests.cpp` |
| **RQ-DAW-016** Acceptance by VST3 hosts | DEC-DAW-001, DEC-DAW-011 | `CMakeLists.txt`, `plugin/Processor.cpp` | `CMakeLists.txt` |
| **RQ-DAW-020** Delay of the playing of the host | — | `editor/SessionCore.cpp`, `plugin/HostNotes.cpp` | `editor/HostPlayingTests.cpp`, `plugin/HostNotesTests.cpp` |

</details>

<details>
<summary><b>FTR-DSN-001</b> SuperJX design system (15 requirements)</summary>

Source: [FTR-DSN-001-design-system.md](../agnos-process/1.requirements/FTR-DSN-001-design-system.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-DSN-001** Single source of visual values | DEC-DSN-001 | `.claude/skills/linux-checks/scripts/checks.sh` | `design/TokensTests.cpp` |
| **RQ-DSN-002** Separation of token tiers | DEC-DSN-002 | `cmake/DesignTokens.cmake` | `design/TokenScriptTest.cmake`, `design/TokensTests.cpp` |
| **RQ-DSN-003** Token names in the source code | DEC-DSN-003 | `cmake/DesignTokens.cmake`, `design/CMakeLists.txt`, `design/Colour.hpp`, `plugin/ui/AboutView.cpp`, `plugin/ui/Colours.hpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/DependenciesView.cpp`, `plugin/ui/SettingsView.cpp` | `design/TokenScriptTest.cmake`, `design/TokensTests.cpp`, `ui/CommandStripTests.cpp`, `ui/SegmentDisplayTests.cpp` |
| **RQ-DSN-004** Rejection of an invalid token | DEC-DSN-003 | `cmake/DesignTokens.cmake` | `CMakeLists.txt`, `design/TokenScriptTest.cmake` |
| **RQ-DSN-005** Shared control states | DEC-DSN-005 | `plugin/ui/AboutView.cpp`, `plugin/ui/AlphaDial.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/Controls.cpp`, `plugin/ui/HelpTip.cpp`, `plugin/ui/Light.cpp`, `plugin/ui/PlotDisplay.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/SettingsView.cpp`, `tools/component_sheet/Main.cpp` | `ui/ConnectionPanelTests.cpp`, `ui/ControlsTests.cpp`, `ui/EnvelopeDisplayTests.cpp`, `ui/MainMenuTests.cpp`, `ui/NameEntryTests.cpp`, `ui/PatchAreaTests.cpp`, `ui/SegmentDisplayTests.cpp` |
| **RQ-DSN-006** Visual identity of each Tone | — | `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/Controls.cpp`, `plugin/ui/ToneColumn.cpp`, `tools/component_sheet/Main.cpp` | `ui/ControlsTests.cpp`, `ui/PatchAreaTests.cpp`, `ui/ToneColumnTests.cpp` |
| **RQ-DSN-007** Appearance of the fluorescent display | DEC-DSN-008 | `data/design-tokens.json`, `plugin/ui/Blur.cpp`, `plugin/ui/CharacterPainter.cpp`, `plugin/ui/DisplayLayout.cpp`, `plugin/ui/Glass.cpp`, `plugin/ui/PlotDisplay.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/SegmentShapes.cpp` | `design/LayoutTests.cpp`, `ui/EnvelopeDisplayTests.cpp`, `ui/SegmentDisplayTests.cpp` |
| **RQ-DSN-008** Uniform scaling of the window | DEC-DSN-007, DEC-DSN-008, DEC-STA-003 | `plugin/SettingsFile.cpp`, `plugin/StandaloneApp.cpp`, `plugin/ui/ApplicationContent.cpp`, `plugin/ui/Blur.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/CharacterPainter.cpp`, `plugin/ui/CommandStrip.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/ControlLayout.cpp`, `plugin/ui/DisplayLayout.cpp`, `plugin/ui/EditorWindow.cpp`, `plugin/ui/Panel.cpp`, `plugin/ui/PixelImage.cpp`, `plugin/ui/SegmentDisplay.cpp` | `design/LayoutTests.cpp`, `ui/EditorWindowTests.cpp`, `ui/MainMenuTests.cpp`, `ui/SegmentDisplayTests.cpp` |
| **RQ-DSN-009** Typeface independent of the system | DEC-DSN-009 | `.claude/skills/linux-checks/scripts/checks.sh`, `.claude/skills/linux-checks/scripts/compare_edges.py`, `plugin/CMakeLists.txt`, `plugin/ui/AboutView.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/Fonts.cpp`, `plugin/ui/HelpTip.cpp`, `plugin/ui/SettingsView.cpp` | `ui/ConnectionPanelTests.cpp`, `ui/FontsTests.cpp`, `ui/HelpTipTests.cpp` |
| **RQ-DSN-013** Appearance of the JX-10 panel | DEC-DSN-010 | `data/design-tokens.json`, `plugin/ui/AboutView.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/DisplayLayout.cpp`, `plugin/ui/EditorWindow.cpp`, `plugin/ui/Glass.cpp`, `plugin/ui/Grain.cpp`, `plugin/ui/Light.cpp`, `plugin/ui/Panel.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/Wordmark.cpp` | `ui/EditorWindowTests.cpp`, `ui/SegmentDisplayTests.cpp`, `ui/WordmarkTests.cpp` |
| **RQ-DSN-014** Distinction between controls and marks | — | `plugin/ui/AlphaDial.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/Glass.cpp`, `plugin/ui/PlotDisplay.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/ToneColumn.cpp` | `design/LayoutTests.cpp`, `ui/AlphaDialTests.cpp`, `ui/EnvelopeDisplayTests.cpp`, `ui/SegmentDisplayTests.cpp`, `ui/ToneColumnTests.cpp` |
| **RQ-DSN-010** Raw visual value count | DEC-DSN-006 | `plugin/ui/Colours.hpp` | `design/RawValues.{cpp,hpp}`, `design/RawValuesTests.cpp`, `ui/SegmentDisplayTests.cpp` |
| **RQ-DSN-011** Contrast ratio of the texts | DEC-DSN-006 | `data/design-tokens.json` | `design/Contrast.{cpp,hpp}`, `design/ContrastTests.cpp` |
| **RQ-DSN-012** Pointer target size | DEC-DSN-006 | `plugin/ui/AboutView.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/ControlLayout.cpp`, `plugin/ui/Controls.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/SettingsView.cpp` | `design/LayoutTests.cpp`, `ui/ConnectionPanelTests.cpp`, `ui/ControlLayoutTests.cpp`, `ui/ControlsTests.cpp`, `ui/NumberMenuTests.cpp` |
| **RQ-DSN-015** Menu text size | — | `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/Fonts.cpp` | `ui/MainMenuTests.cpp` |

</details>

<details>
<summary><b>FTR-GUI-001</b> Editor window (24 requirements)</summary>

Source: [FTR-GUI-001-editor-window.md](../agnos-process/1.requirements/FTR-GUI-001-editor-window.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-GUI-001** Display of both Tones side by side | DEC-GUI-003 | `plugin/ui/Canvas.cpp`, `plugin/ui/ControlLayout.cpp`, `plugin/ui/ToneColumn.cpp` | `ui/ControlLayoutTests.cpp`, `ui/ControlsTests.cpp`, `ui/ToneColumnTests.cpp`, `ui/WindowBench.{cpp,hpp}` |
| **RQ-GUI-002** Sections of a Tone | DEC-GUI-003 | `plugin/ui/Canvas.cpp`, `plugin/ui/ControlLayout.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/ToneColumn.cpp`, `tools/component_sheet/Main.cpp` | `ui/ControlLayoutTests.cpp`, `ui/ToneColumnTests.cpp`, `ui/WindowBench.cpp` |
| **RQ-GUI-003** Control type from the parameter description | DEC-GUI-003 | `jx10/ParameterSet.cpp`, `plugin/ui/ControlLayout.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/Controls.cpp`, `plugin/ui/ParameterControl.cpp`, `tools/component_sheet/Main.cpp` | `jx10/ParameterSetTests.cpp`, `ui/ControlLayoutTests.cpp`, `ui/ControlsTests.cpp`, `ui/FontsTests.cpp`, `ui/PatchAreaTests.cpp`, `ui/ToneColumnTests.cpp`, `ui/WindowBench.{cpp,hpp}` |
| **RQ-GUI-004** Drawing of the envelopes | — | `plugin/ui/ControlLayout.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/EnvelopeDisplay.cpp`, `plugin/ui/EnvelopeShape.cpp`, `plugin/ui/PlotDisplay.cpp`, `plugin/ui/ToneColumn.cpp`, `tools/component_sheet/Main.cpp` | `ui/EnvelopeDisplayTests.cpp`, `ui/ToneColumnTests.cpp` |
| **RQ-GUI-019** Drawing of the LFOs | — | — | `ui/ToneColumnTests.cpp` |
| **RQ-GUI-020** Drawing of the waves on their keys | — | `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/Controls.cpp`, `plugin/ui/WaveShapes.cpp` | `ui/ControlsTests.cpp` |
| **RQ-GUI-005** Link command | — | `plugin/ui/Canvas.cpp`, `plugin/ui/CommandStrip.cpp`, `tools/component_sheet/Main.cpp` | `ui/CommandStripTests.cpp` |
| **RQ-GUI-006** Copy commands | DEC-GUI-005, DEC-SYC-004 | `plugin/ui/Canvas.cpp`, `plugin/ui/CommandStrip.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/CopyMenu.cpp`, `tools/component_sheet/Main.cpp` | `ui/CommandStripTests.cpp` |
| **RQ-GUI-007** Patch area | DEC-GUI-003 | `jx10/ParameterSet.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/ControlLayout.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/ParameterControl.cpp`, `plugin/ui/PatchArea.cpp` | `ui/ControlLayoutTests.cpp`, `ui/FontsTests.cpp`, `ui/PatchAreaTests.cpp`, `ui/WindowBench.cpp` |
| **RQ-GUI-008** Names on the fluorescent display | — | `plugin/ui/Canvas.cpp`, `plugin/ui/DisplayLayout.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/SoundText.cpp`, `plugin/ui/ToneColumn.cpp`, `tools/component_sheet/Main.cpp` | `ui/DisplaysTests.cpp`, `ui/NumberMenuTests.cpp`, `ui/SegmentDisplayTests.cpp` |
| **RQ-GUI-009** Last edited value on the display | — | `plugin/ui/Canvas.cpp`, `plugin/ui/ParameterControl.cpp`, `plugin/ui/SoundText.cpp` | `ui/AlphaDialTests.cpp`, `ui/DisplaysTests.cpp` |
| **RQ-GUI-010** Character coverage of the display | DEC-DSN-008 | `plugin/ui/CharacterPainter.cpp`, `plugin/ui/SegmentShapes.cpp` | `ui/SegmentDisplayTests.cpp` |
| **RQ-GUI-011** Name entry on the display | DEC-GUI-006 | `plugin/ui/Canvas.cpp`, `plugin/ui/NameEntry.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/SegmentShapes.cpp`, `plugin/ui/SoundText.cpp`, `plugin/ui/ToneColumn.cpp`, `tools/component_sheet/Main.cpp` | `ui/HelpTipTests.cpp`, `ui/NameEntryTests.cpp`, `ui/NumberMenuTests.cpp` |
| **RQ-GUI-012** Connection state | DEC-GUI-002 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ApplicationContent.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/ConnectionText.cpp`, `plugin/ui/EditorWindow.cpp`, `plugin/ui/SegmentDisplay.cpp`, `tools/component_sheet/Main.cpp` | `plugin/HostBench.hpp`, `plugin/SessionRelayTests.cpp`, `ui/ConnectionPanelTests.cpp`, `ui/ControlsTests.cpp`, `ui/MainMenuTests.cpp`, `ui/SettingsTests.cpp` |
| **RQ-GUI-013** Unavailable functions greyed | — | `plugin/ui/AlphaDial.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/CommandStrip.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/ParameterControl.cpp`, `plugin/ui/PatchArea.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/SoundText.cpp`, `plugin/ui/ToneColumn.cpp`, `tools/component_sheet/Main.cpp` | `ui/AlphaDialTests.cpp`, `ui/CommandStripTests.cpp`, `ui/NameEntryTests.cpp`, `ui/PatchAreaTests.cpp` |
| **RQ-GUI-014** Choice of MIDI settings | DEC-GUI-005, DEC-STA-002 | `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/ControlLookAndFeel.cpp` | `plugin/ProjectStateTests.cpp`, `ui/AboutTests.cpp`, `ui/ConnectionPanelTests.cpp`, `ui/NumberMenuTests.cpp`, `ui/SettingsTests.cpp` |
| **RQ-GUI-015** Language of the interface | ADR-GUI-001, ADR-GUI-002 | `plugin/ui/Canvas.cpp`, `plugin/ui/CommandStrip.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/ConnectionText.cpp`, `plugin/ui/CopyMenu.cpp`, `plugin/ui/NumberMenu.cpp` | `ui/CommandStripTests.cpp`, `ui/ConnectionPanelTests.cpp`, `ui/EditorWindowTests.cpp`, `ui/NumberMenuTests.cpp` |
| **RQ-GUI-017** Value change with the alpha dial | — | `plugin/ui/AlphaDial.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/ParameterControl.cpp`, `tools/component_sheet/Main.cpp` | `ui/AlphaDialTests.cpp`, `ui/ControlsTests.cpp` |
| **RQ-GUI-018** Choice of the transport | — | `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionPanel.cpp`, `tools/component_sheet/Main.cpp` | `ui/ConnectionPanelTests.cpp`, `ui/SettingsTests.cpp` |
| **RQ-GUI-021** Warning of a blocked sending | DEC-GUI-005, DEC-GUI-007 | `plugin/SessionRelay.cpp`, `plugin/ui/Canvas.cpp` | `plugin/ControllerSettingsTests.cpp`, `plugin/ProjectSendingTests.cpp`, `plugin/SessionRelayTests.cpp`, `ui/DisplaysTests.cpp` |
| **RQ-GUI-022** About window | DEC-GUI-009 | `plugin/ui/AboutView.cpp`, `plugin/ui/AboutWindow.cpp`, `plugin/ui/ApplicationContent.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/EditorWindow.cpp`, `plugin/ui/Fonts.cpp`, `plugin/ui/InfoWindow.cpp`, `plugin/ui/MainMenu.cpp`, `plugin/ui/Wordmark.cpp` | `ui/AboutTests.cpp`, `ui/WordmarkTests.cpp` |
| **RQ-GUI-023** List of the third-party components | ADR-GUI-002 | `plugin/ComponentList.cpp`, `plugin/ui/AboutWindow.cpp`, `plugin/ui/DependenciesView.cpp`, `plugin/ui/InfoWindow.cpp` | `ui/AboutTests.cpp`, `ui/ComponentListTests.cpp` |
| **RQ-GUI-024** Help texts on the captions | DEC-GUI-012 | `plugin/ui/AlphaDial.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/CommandStrip.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/Controls.cpp`, `plugin/ui/HelpTip.cpp`, `plugin/ui/ParameterControl.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/ToneColumn.cpp`, `tools/component_sheet/Main.cpp` | `ui/HelpTipTests.cpp` |
| **RQ-GUI-016** Update time of the window | DEC-DSN-010, DEC-GUI-004 | `plugin/ui/CharacterPainter.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/EnvelopeDisplay.cpp`, `plugin/ui/SegmentDisplay.cpp`, `tools/window_timing/CMakeLists.txt`, `tools/window_timing/Main.cpp` | `ui/EditorWindowTests.cpp`, `ui/EnvelopeDisplayTests.cpp`, `ui/SegmentDisplayTests.cpp`, `ui/WindowBench.{cpp,hpp}` |

</details>

<details>
<summary><b>FTR-MID-001</b> MIDI communication (15 requirements)</summary>

Source: [FTR-MID-001-midi-communication.md](../agnos-process/1.requirements/FTR-MID-001-midi-communication.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-MID-001** Choice of ports and channel | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `midi/SendingThread.cpp`, `midi/SimulatedPorts.cpp`, `midi_juce/JucePorts.cpp`, `midi_juce/Reservation.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/SettingsView.cpp`, `tools/hardware_check/CMakeLists.txt`, `tools/hardware_check/Describe.cpp`, `tools/hardware_check/HardwareCheck.cpp`, `tools/hardware_check/Main.cpp`, `tools/hardware_check/RecordingPorts.cpp` | `editor/CoreBench.hpp`, `editor/EditorSessionTests.cpp`, `editor/HostChangesTests.cpp`, `editor/SessionCoreTests.cpp`, `hardware_check/CheckBench.cpp`, `hardware_check/HardwareCheckTests.cpp`, `hardware_check/JournalTests.cpp`, `midi/SendingThreadTests.cpp`, `midi/SimulatedPortsTests.cpp`, `midi_juce/JucePortsTests.cpp`, `midi_juce/ReservationTests.cpp`, `plugin/SessionRelayTests.cpp` |
| **RQ-MID-002** Choice of editing transport | DEC-MID-005 | `editor/EditorSession.cpp`, `editor/Encoder.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp`, `tools/hardware_check/CMakeLists.txt`, `tools/hardware_check/HardwareCheck.cpp` | `editor/EditorSessionTests.cpp`, `editor/EncoderTests.cpp`, `editor/SessionCoreTests.cpp`, `hardware_check/CheckBench.cpp`, `hardware_check/HardwareCheckTests.cpp`, `plugin/SessionRelayTests.cpp`, `ui/ConnectionPanelTests.cpp` |
| **RQ-MID-003** NRPN number for each target | DEC-STA-009 | `editor/Encoder.cpp`, `editor/NrpnReader.cpp`, `editor/SessionCore.cpp`, `tools/hardware_check/CMakeLists.txt`, `tools/hardware_check/Describe.cpp`, `tools/hardware_check/HardwareCheck.cpp` | `editor/EncoderTests.cpp`, `editor/NrpnReaderTests.cpp`, `editor/SessionCoreTests.cpp`, `editor/ToneEditingTests.cpp`, `hardware_check/CheckBench.cpp`, `hardware_check/HardwareCheckTests.cpp` |
| **RQ-MID-004** Report of functions without transport | DEC-MID-005 | `editor/EditorSession.cpp`, `editor/Encoder.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/CommandStrip.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/ControlSections.cpp`, `plugin/ui/NumberMenu.cpp`, `plugin/ui/ParameterControl.cpp`, `plugin/ui/PatchArea.cpp`, `plugin/ui/SoundText.cpp`, `plugin/ui/ToneColumn.cpp` | `editor/EditorSessionTests.cpp`, `editor/EncoderTests.cpp`, `editor/PatchEditingTests.cpp`, `editor/SessionCoreTests.cpp`, `editor/ToneEditingTests.cpp`, `editor/WholeSoundTests.cpp`, `plugin/ProjectSendingTests.cpp`, `plugin/SessionRelayTests.cpp`, `ui/CommandStripTests.cpp`, `ui/ConnectionPanelTests.cpp`, `ui/NameEntryTests.cpp`, `ui/PatchAreaTests.cpp` |
| **RQ-MID-005** Delay between outgoing messages | DEC-STA-007 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `midi/SendQueue.cpp`, `midi/SendingThread.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp`, `tools/window_timing/Main.cpp` | `editor/CoreBench.hpp`, `editor/EditorSessionTests.cpp`, `editor/HostChangesTests.cpp`, `editor/PlayedMessagesTests.cpp`, `editor/SessionCoreTests.cpp`, `midi/SendQueueTests.cpp`, `midi/SendingThreadTests.cpp`, `ui/ConnectionPanelTests.cpp` |
| **RQ-MID-006** Replacement of outdated waiting values | DEC-DAW-005, DEC-MID-003, DEC-SYC-002 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `midi/SendQueue.cpp`, `tools/hardware_check/HardwareCheck.cpp` | `editor/EditorSessionTests.cpp`, `editor/HostChangesTests.cpp`, `editor/PatchEditingTests.cpp`, `editor/SessionCoreTests.cpp`, `editor/ToneEditingTests.cpp`, `midi/SendQueueTests.cpp` |
| **RQ-MID-007** Following of changes made on the synthesizer | ADR-GUI-001, ADR-SYC-001 | `editor/Change.cpp`, `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp`, `tools/hardware_check/Describe.cpp`, `tools/hardware_check/HardwareCheck.cpp`, `tools/hardware_check/Journal.cpp`, `tools/hardware_check/Main.cpp`, `tools/hardware_check/RecordingPorts.cpp` | `editor/ChangeTests.cpp`, `editor/CoreBench.hpp`, `editor/EditorSessionTests.cpp`, `editor/NrpnReceptionTests.cpp`, `editor/ProgramSelectionTests.cpp`, `editor/SessionCoreTests.cpp`, `editor/ToneEditingTests.cpp`, `hardware_check/CheckBench.cpp`, `hardware_check/DescribeTests.cpp`, `hardware_check/HardwareCheckTests.cpp`, `plugin/HostBench.hpp`, `plugin/SessionRelayTests.cpp`, `ui/PatchAreaTests.cpp`, `ui/ToneColumnTests.cpp`, `ui/WindowBench.cpp` |
| **RQ-MID-008** Loop prevention | DEC-GUI-004, DEC-MID-004 | `editor/Change.cpp`, `editor/SessionCore.cpp`, `plugin/HostParameters.cpp`, `plugin/ui/ParameterControl.cpp`, `tools/hardware_check/HardwareCheck.cpp`, `tools/hardware_check/Journal.cpp` | `editor/EditorSessionTests.cpp`, `editor/NrpnReceptionTests.cpp`, `editor/SessionCoreTests.cpp`, `editor/ToneEditingTests.cpp`, `hardware_check/HardwareCheckTests.cpp`, `hardware_check/JournalTests.cpp`, `plugin/HostReportTests.cpp`, `ui/ToneColumnTests.cpp` |
| **RQ-MID-009** Operation without a synthesizer | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `midi/SendingThread.cpp`, `plugin/SessionRelay.cpp` | `editor/EditorSessionTests.cpp`, `editor/SessionCoreTests.cpp`, `editor/ToneEditingTests.cpp`, `midi/SendingThreadTests.cpp` |
| **RQ-MID-010** Report of a port failure | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `midi/SendingThread.cpp`, `midi/SimulatedPorts.cpp`, `midi_juce/JucePorts.cpp`, `midi_juce/ListWatch.cpp`, `midi_juce/Messages.cpp`, `midi_juce/Reservation.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/SettingsView.cpp`, `tools/hardware_check/HardwareCheck.cpp`, `tools/hardware_check/Journal.cpp`, `tools/hardware_check/Main.cpp`, `tools/hardware_check/RecordingPorts.cpp`, `tools/hardware_check/StreamTerminal.cpp` | `editor/ControllerPortTests.cpp`, `editor/EditorSessionTests.cpp`, `editor/HostChangesTests.cpp`, `editor/SessionCoreTests.cpp`, `hardware_check/HardwareCheckTests.cpp`, `hardware_check/JournalTests.cpp`, `midi/SendingThreadTests.cpp`, `midi/SimulatedPortsTests.cpp`, `midi_juce/JucePortsTests.cpp`, `midi_juce/ListWatchTests.cpp`, `midi_juce/MessagesTests.cpp`, `midi_juce/ReservationTests.cpp`, `plugin/ControllerSettingsTests.cpp`, `plugin/ProcessorTests.cpp`, `plugin/SessionRelayTests.cpp`, `ui/ConnectionPanelTests.cpp`, `ui/SettingsTests.cpp`, `ui/SettingsViewTests.cpp` |
| **RQ-MID-013** Report of an unconfirmed program change | DEC-SYC-006 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp` | `editor/CoreBench.hpp`, `editor/ProgramSelectionTests.cpp`, `editor/SessionCoreTests.cpp` |
| **RQ-MID-014** Neutral starting sound | DEC-PRM-006 | `editor/SessionCore.cpp`, `jx10/ParameterSet.cpp` | `editor/SessionCoreTests.cpp`, `editor/SoundMessages.hpp`, `jx10/ParameterSetTests.cpp` |
| **RQ-MID-015** Following of NRPN changes from the synthesizer | DEC-STA-009 | `editor/NrpnReader.cpp`, `editor/SessionCore.cpp`, `jx10/ParameterSet.cpp` | `editor/NrpnReaderTests.cpp`, `editor/NrpnReceptionTests.cpp` |
| **RQ-MID-011** Duration of a change request | ADR-MID-001 | `editor/EditorSession.cpp`, `midi/SendingThread.cpp`, `midi/SimulatedPorts.cpp`, `plugin/SessionRelay.cpp` | `editor/EditorSessionTests.cpp`, `editor/SessionCoreTests.cpp`, `midi/SendingThreadTests.cpp`, `midi/SimulatedPortsTests.cpp` |
| **RQ-MID-012** Test coverage without hardware | DEC-GUI-002, DEC-MID-001 | `midi/SendQueue.cpp`, `midi/SimulatedPorts.cpp` | `CMakeLists.txt`, `PendingMessages.cpp`, `editor/CoreBench.hpp`, `editor/EditorSessionTests.cpp`, `editor/SoundMessages.cpp`, `hardware_check/CheckBench.cpp`, `hardware_check/HardwareCheckTests.cpp`, `hardware_check/JournalTests.cpp`, `hardware_check/StreamTerminalTests.cpp`, `midi/SendQueueTests.cpp`, `midi/SendingThreadTests.cpp`, `midi/SimulatedPortsTests.cpp`, `midi_juce/JucePortsTests.cpp`, `plugin/HostBench.hpp`, `plugin/ProcessorTests.cpp`, `plugin/SessionRelayTests.cpp`, `ui/WindowBench.{cpp,hpp}` |

</details>

<details>
<summary><b>FTR-PAT-001</b> Patch editing (5 requirements)</summary>

Source: [FTR-PAT-001-patch-editing.md](../agnos-process/1.requirements/FTR-PAT-001-patch-editing.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-PAT-001** Patch parameter editing | — | `plugin/ui/ParameterControl.cpp` | `editor/PatchEditingTests.cpp`, `ui/PatchAreaTests.cpp`, `ui/WindowBench.cpp` |
| **RQ-PAT-002** Key mode selection | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `jx10/ParameterSet.cpp`, `plugin/ui/ParameterControl.cpp` | `editor/EditorSessionTests.cpp`, `editor/PatchEditingTests.cpp`, `jx10/ParameterSetTests.cpp`, `ui/PatchAreaTests.cpp` |
| **RQ-PAT-003** Bend range selection | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `jx10/ParameterSet.cpp`, `plugin/ui/ParameterControl.cpp` | `editor/EditorSessionTests.cpp`, `editor/PatchEditingTests.cpp`, `jx10/ParameterSetTests.cpp`, `ui/PatchAreaTests.cpp` |
| **RQ-PAT-004** Sending of a complete Patch | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `tools/hardware_check/HardwareCheck.cpp` | `editor/EditorSessionTests.cpp`, `editor/PatchEditingTests.cpp`, `hardware_check/HardwareCheckTests.cpp`, `plugin/ProjectStateTests.cpp` |
| **RQ-PAT-005** Patch naming | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `jx10/ParameterSet.cpp`, `plugin/ui/NameEntry.cpp`, `plugin/ui/SoundText.cpp` | `editor/PatchEditingTests.cpp`, `ui/NameEntryTests.cpp` |

</details>

<details>
<summary><b>FTR-PRM-001</b> JX-10 parameter descriptions (7 requirements)</summary>

Source: [FTR-PRM-001-parameter-descriptions.md](../agnos-process/1.requirements/FTR-PRM-001-parameter-descriptions.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-PRM-001** Parameter description outside the code | DEC-PRM-001, DEC-PRM-005 | `jx10/ParameterSet.cpp`, `plugin/SessionRelay.cpp` | `jx10/ParameterSetTests.cpp`, `plugin/HostReportTests.cpp` |
| **RQ-PRM-002** Tone parameter coverage | ADR-PRM-001 | `jx10/ParameterSet.cpp` | `jx10/ParameterFactsTests.cpp`, `jx10/ParameterSetTests.cpp`, `jx10/SoundDataTests.cpp` |
| **RQ-PRM-003** Patch parameter coverage | ADR-PRM-001 | `jx10/ParameterSet.cpp` | `jx10/ParameterFactsTests.cpp`, `jx10/ParameterSetTests.cpp` |
| **RQ-PRM-004** Position of stepped values | — | `jx10/ParameterSet.cpp`, `plugin/HostParameters.cpp`, `plugin/ui/ParameterControl.cpp` | `jx10/ParameterSetTests.cpp`, `ui/PatchAreaTests.cpp`, `ui/ToneColumnTests.cpp` |
| **RQ-PRM-006** Displayed scale of continuous values | DEC-PRM-005 | `jx10/ParameterSet.cpp`, `plugin/HostParameters.cpp`, `plugin/ui/ParameterControl.cpp` | `jx10/ParameterSetTests.cpp`, `plugin/HostParametersTests.cpp`, `ui/AlphaDialTests.cpp`, `ui/DisplaysTests.cpp` |
| **RQ-PRM-007** Help text of each parameter | — | `jx10/ParameterSet.cpp` | `ui/HelpTipTests.cpp` |
| **RQ-PRM-005** Rejection of an invalid description | ADR-PRM-001 | `jx10/ParameterSet.cpp`, `jx10/Protocol.cpp`, `jx10/SysEx.cpp` | `jx10/ParameterSetTests.cpp`, `jx10/ProtocolTests.cpp` |

</details>

<details>
<summary><b>FTR-STA-001</b> Standalone operation (21 requirements)</summary>

Source: [FTR-STA-001-standalone-operation.md](../agnos-process/1.requirements/FTR-STA-001-standalone-operation.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-STA-001** Choice of the application ports | DEC-STA-014 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp`, `plugin/StandaloneApp.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/SettingsView.cpp` | `editor/ControllerChangesTests.cpp`, `editor/ControllerPortTests.cpp`, `editor/PlayedMessagesTests.cpp`, `plugin/ControllerSettingsTests.cpp`, `ui/SettingsTests.cpp`, `ui/SettingsViewTests.cpp` |
| **RQ-STA-002** Rejection of a shared input port | DEC-STA-014 | `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/SettingsView.cpp` | `plugin/ControllerSettingsTests.cpp`, `ui/SettingsTests.cpp`, `ui/SettingsViewTests.cpp` |
| **RQ-STA-003** Restoration of the MIDI settings | DEC-STA-013 | `editor/SessionCore.cpp`, `plugin/ControllerSettings.cpp`, `plugin/JsonText.cpp`, `plugin/MidiSettings.cpp`, `plugin/SessionRelay.cpp`, `plugin/SettingsFile.cpp`, `plugin/StandaloneApp.cpp` | `editor/ControllerPortTests.cpp`, `plugin/ControllerSettingsTests.cpp`, `ui/SettingsTests.cpp` |
| **RQ-STA-004** Start without readable settings | — | `plugin/ControllerSettings.cpp`, `plugin/JsonText.cpp`, `plugin/MidiSettings.cpp`, `plugin/SessionRelay.cpp`, `plugin/SettingsFile.cpp`, `plugin/StandaloneApp.cpp` | `ui/SettingsTests.cpp` |
| **RQ-STA-005** Transmission of played messages | ADR-STA-002, ADR-SYC-001 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/SettingsView.cpp` | `editor/ControllerChangesTests.cpp`, `editor/ControllerPortTests.cpp`, `editor/PlayedMessagesTests.cpp` |
| **RQ-STA-006** Patch selection from the controller | DEC-STA-011 | `editor/SessionCore.cpp` | `editor/PlayedMessagesTests.cpp`, `editor/ProgramSelectionTests.cpp` |
| **RQ-STA-007** Parameter changes by assigned controllers | DEC-STA-010 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp` | `editor/ControllerAssignmentTests.cpp`, `editor/ControllerPortTests.cpp` |
| **RQ-STA-008** Conversion of controller values | — | `editor/SessionCore.cpp`, `editor/SoundChoices.cpp` | `editor/SoundChoicesTests.cpp` |
| **RQ-STA-009** Assignment of controllers to parameters | DEC-STA-012 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `editor/SoundChoices.cpp`, `plugin/ControllerSettings.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/SettingsView.cpp` | `editor/ControllerAssignmentTests.cpp`, `editor/SoundChoicesTests.cpp`, `plugin/ControllerSettingsTests.cpp`, `ui/SettingsViewTests.cpp` |
| **RQ-STA-010** Priority of the pointer over a controller | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `editor/SoundChoices.cpp`, `plugin/ui/ParameterControl.cpp` | `editor/ControllerAssignmentTests.cpp`, `ui/ToneColumnTests.cpp` |
| **RQ-STA-011** Transmission of system messages | ADR-STA-002 | `editor/SessionCore.cpp` | `editor/PlayedMessagesTests.cpp` |
| **RQ-STA-020** Parameter changes by controller SysEx | DEC-STA-010 | `editor/Change.cpp`, `editor/EditorSession.cpp`, `editor/SessionCore.cpp` | `editor/ControllerChangesTests.cpp`, `editor/ControllerPortTests.cpp`, `plugin/ControllerSettingsTests.cpp` |
| **RQ-STA-021** Parameter changes by controller NRPN | DEC-STA-009, DEC-STA-010 | `editor/EditorSession.cpp`, `editor/NrpnReader.cpp`, `editor/SessionCore.cpp`, `jx10/ParameterSet.cpp` | `editor/ControllerChangesTests.cpp`, `editor/ControllerPortTests.cpp`, `editor/NrpnReaderTests.cpp` |
| **RQ-STA-012** Release of held notes | DEC-STA-015 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/SessionRelay.cpp` | `editor/ControllerPortTests.cpp`, `editor/PlayedMessagesTests.cpp`, `plugin/ControllerSettingsTests.cpp` |
| **RQ-STA-013** MIDI settings window | ADR-STA-001 | `plugin/SessionRelay.cpp`, `plugin/StandaloneApp.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/MainMenu.cpp`, `plugin/ui/SettingsView.cpp` | `structure/StandaloneSourcesTests.cpp`, `ui/MainMenuTests.cpp`, `ui/SettingsViewTests.cpp` |
| **RQ-STA-014** Display of the port activity | DEC-STA-016 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/Light.cpp` | `ui/ConnectionPanelTests.cpp` |
| **RQ-STA-016** Menu bar of the application | DEC-STA-014 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `midi/SendQueue.cpp`, `plugin/CMakeLists.txt`, `plugin/Processor.cpp`, `plugin/SessionRelay.cpp`, `plugin/StandaloneApp.cpp`, `plugin/ui/ApplicationContent.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/ControlLookAndFeel.cpp`, `plugin/ui/MainMenu.cpp` | `editor/EditorSessionTests.cpp`, `ui/AboutTests.cpp`, `ui/ConnectionPanelTests.cpp`, `ui/JuceLifetime.cpp`, `ui/MainMenuTests.cpp`, `ui/SettingsTests.cpp` |
| **RQ-STA-017** Absence of audio | ADR-STA-001 | `plugin/CMakeLists.txt`, `plugin/StandaloneApp.cpp` | `ui/MainMenuTests.cpp` |
| **RQ-STA-018** Separation from the hosted plugin | DEC-GUI-005, DEC-STA-005, DEC-STA-013 | `plugin/CMakeLists.txt`, `plugin/SessionRelay.cpp`, `plugin/SettingsFile.cpp`, `plugin/ui/ApplicationContent.cpp`, `plugin/ui/ConnectionPanel.cpp`, `plugin/ui/SettingsView.cpp` | `CMakeLists.txt`, `structure/StandaloneSourcesTests.cpp`, `ui/MainMenuTests.cpp`, `ui/SettingsTests.cpp` |
| **RQ-STA-019** Restoration of the window size | DEC-STA-006 | `plugin/SettingsFile.cpp`, `plugin/StandaloneApp.cpp`, `plugin/ui/ApplicationContent.cpp` | `ui/SettingsTests.cpp` |
| **RQ-STA-015** Transmission time of played messages | ADR-STA-002 | `editor/SessionCore.cpp` | `editor/ControllerPortTests.cpp`, `editor/PlayedMessagesTests.cpp` |

</details>

<details>
<summary><b>FTR-SYC-001</b> Program number synchronisation (9 requirements)</summary>

Source: [FTR-SYC-001-program-numbers.md](../agnos-process/1.requirements/FTR-SYC-001-program-numbers.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-SYC-001** Display of the program numbers | — | `editor/SessionCore.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/DisplayLayout.cpp`, `plugin/ui/NumberMenu.cpp`, `plugin/ui/SegmentDisplay.cpp`, `plugin/ui/SoundText.cpp`, `plugin/ui/ToneColumn.cpp` | `editor/ProgramSelectionTests.cpp`, `ui/NumberMenuTests.cpp` |
| **RQ-SYC-002** Patch selection from the window | DEC-SYC-001 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/ui/Canvas.cpp`, `plugin/ui/NumberMenu.cpp`, `plugin/ui/SegmentDisplay.cpp` | `editor/HostChangesTests.cpp`, `editor/ProgramSelectionTests.cpp`, `ui/HelpTipTests.cpp`, `ui/NumberMenuTests.cpp` |
| **RQ-SYC-003** Tone selection from the window | DEC-SYC-002 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/ui/ControlLayout.cpp`, `plugin/ui/NumberMenu.cpp`, `plugin/ui/SegmentDisplay.cpp` | `editor/ProgramSelectionTests.cpp`, `ui/HelpTipTests.cpp`, `ui/NumberMenuTests.cpp` |
| **RQ-SYC-004** Following of a selection made elsewhere | DEC-SYC-001 | `editor/SessionCore.cpp` | `editor/ProgramSelectionTests.cpp`, `ui/NumberMenuTests.cpp` |
| **RQ-SYC-005** Confirmation before a loss of edits | DEC-SYC-003, DEC-SYC-004 | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/ui/CommandStrip.cpp`, `plugin/ui/NumberMenu.cpp` | `editor/HostChangesTests.cpp`, `editor/ProgramSelectionTests.cpp`, `ui/NumberMenuTests.cpp` |
| **RQ-SYC-006** Choice of the confirmation | DEC-SYC-005 | `plugin/MidiSettings.cpp`, `plugin/SessionRelay.cpp`, `plugin/ui/ConnectionMenu.cpp`, `plugin/ui/MainMenu.cpp`, `plugin/ui/NumberMenu.cpp` | `ui/NumberMenuTests.cpp`, `ui/SettingsTests.cpp` |
| **RQ-SYC-007** Second request after a cut answer | DEC-SYC-006 | `editor/SessionCore.cpp` | `editor/ProgramSelectionTests.cpp` |
| **RQ-SYC-008** Patch change by step | — | `plugin/ui/Canvas.cpp`, `plugin/ui/CommandStrip.cpp` | `ui/NumberMenuTests.cpp` |
| **RQ-SYC-009** First Patch once both ports are open | — | `plugin/SessionRelay.cpp` | `plugin/ControllerSettingsTests.cpp`, `plugin/SessionRelayTests.cpp`, `ui/ConnectionPanelTests.cpp`, `ui/WindowBench.cpp` |

</details>

<details>
<summary><b>FTR-SYX-001</b> JX-10 SysEx messages (10 requirements)</summary>

Source: [FTR-SYX-001-sysex-messages.md](../agnos-process/1.requirements/FTR-SYX-001-sysex-messages.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-SYX-001** Encoding of one parameter | — | `editor/Change.cpp`, `editor/Encoder.cpp`, `jx10/SysEx.cpp` | `editor/ChangeTests.cpp`, `editor/EncoderTests.cpp`, `editor/SoundMessages.cpp`, `editor/ToneEditingTests.cpp`, `jx10/SoundDataTests.cpp`, `jx10/SysExTests.cpp` |
| **RQ-SYX-002** Decoding of parameter changes | — | `jx10/SysEx.cpp`, `tools/hardware_check/Describe.cpp` | `hardware_check/DescribeTests.cpp`, `jx10/SysExTests.cpp` |
| **RQ-SYX-003** Conversion of a whole Tone | — | `editor/Encoder.cpp`, `jx10/SysEx.cpp`, `tools/hardware_check/Describe.cpp` | `editor/SoundMessages.cpp`, `hardware_check/DescribeTests.cpp`, `jx10/SoundDataTests.cpp`, `ui/DisplaysTests.cpp` |
| **RQ-SYX-004** Conversion of a whole Patch | — | `editor/Encoder.cpp`, `editor/SessionCore.cpp`, `jx10/SysEx.cpp`, `plugin/ProjectState.cpp`, `tools/hardware_check/Describe.cpp`, `tools/hardware_check/HardwareCheck.cpp` | `editor/PatchEditingTests.cpp`, `editor/SessionCoreTests.cpp`, `editor/SoundMessages.cpp`, `hardware_check/DescribeTests.cpp`, `hardware_check/HardwareCheckTests.cpp`, `jx10/SoundDataTests.cpp`, `ui/PatchAreaTests.cpp` |
| **RQ-SYX-005** Conversion of program numbers | — | `jx10/SysEx.cpp`, `tools/hardware_check/Describe.cpp`, `tools/hardware_check/HardwareCheck.cpp` | `editor/SoundMessages.cpp`, `hardware_check/HardwareCheckTests.cpp`, `jx10/SoundDataTests.cpp`, `jx10/SysExTests.cpp` |
| **RQ-SYX-006** Decoding of Tones in a bulk dump | — | `jx10/SysEx.cpp`, `tools/hardware_check/Describe.cpp` | `editor/SessionCoreTests.cpp`, `jx10/SoundDataTests.cpp` |
| **RQ-SYX-007** Conservation of undescribed bytes | — | `editor/SessionCore.cpp`, `jx10/SysEx.cpp` | `jx10/ParameterSetTests.cpp`, `jx10/SoundDataTests.cpp`, `plugin/ProjectStateTests.cpp` |
| **RQ-SYX-008** Rejection of an unsupported message | — | `jx10/Protocol.cpp`, `jx10/SysEx.cpp` | `editor/SessionCoreTests.cpp`, `jx10/ProtocolTests.cpp`, `jx10/SoundDataTests.cpp`, `jx10/SysExTests.cpp` |
| **RQ-SYX-009** Message separation in a byte stream | — | `jx10/SysEx.cpp` | `jx10/SoundDataTests.cpp`, `jx10/SysExTests.cpp` |
| **RQ-SYX-010** Accuracy on real patch files | DEC-DAW-006 | — | `jx10/SoundDataTests.cpp` |

</details>

<details>
<summary><b>FTR-TON-001</b> Tone editing (4 requirements)</summary>

Source: [FTR-TON-001-tone-editing.md](../agnos-process/1.requirements/FTR-TON-001-tone-editing.md)

| Requirement | Decisions | Code (in `src/`) | Tests (in `tests/`) |
|---|---|---|---|
| **RQ-TON-001** Independent editing of both Tones | — | `editor/Change.cpp`, `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `plugin/ui/ParameterControl.cpp` | `editor/ChangeTests.cpp`, `editor/CoreBench.hpp`, `editor/EditorSessionTests.cpp`, `editor/EncoderTests.cpp`, `editor/SessionCoreTests.cpp`, `ui/ToneColumnTests.cpp`, `ui/WindowBench.cpp` |
| **RQ-TON-002** Copy between Tones | — | `editor/Change.cpp`, `editor/EditorSession.cpp`, `editor/Encoder.cpp`, `editor/SessionCore.cpp`, `plugin/ui/CopyMenu.cpp` | `editor/EditorSessionTests.cpp`, `editor/EncoderTests.cpp`, `editor/ToneEditingTests.cpp`, `ui/CommandStripTests.cpp`, `ui/EnvelopeDisplayTests.cpp` |
| **RQ-TON-003** Linked editing of both Tones | — | `editor/Change.cpp`, `editor/EditorSession.cpp`, `editor/Encoder.cpp`, `editor/SessionCore.cpp`, `plugin/ui/CommandStrip.cpp`, `plugin/ui/SoundText.cpp` | `editor/EditorSessionTests.cpp`, `editor/EncoderTests.cpp`, `editor/ToneEditingTests.cpp`, `ui/CommandStripTests.cpp` |
| **RQ-TON-004** Tone naming | — | `editor/EditorSession.cpp`, `editor/SessionCore.cpp`, `jx10/ParameterSet.cpp`, `plugin/ui/NameEntry.cpp`, `plugin/ui/SoundText.cpp` | `editor/EditorSessionTests.cpp`, `editor/ToneEditingTests.cpp`, `jx10/ParameterSetTests.cpp`, `ui/NameEntryTests.cpp` |

</details>

<!-- end of traceability -->
