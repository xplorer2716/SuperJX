# ADR-MID-001: MIDI message flow

## Status
Accepted

## Context
Edits come from the user, later from the host, and from the synthesizer. They must reach the JX-10 at a limited rate
(RQ-MID-005, RQ-MID-006), without blocking the caller (RQ-MID-011) nor coming back in a loop (RQ-MID-008), with
simulated ports in tests (RQ-MID-012). Xplorer solves the same problem with a worker thread that reads the changed
parameters at each delay (FACT-XPR-179, FACT-XPC-1781) and with injectable ports (FACT-XPC-1934). Some hosts may not
pass SysEx, and a port may already be taken (specification section 7): neither has been tested yet.

## Decision

### DEC-MID-001: Port interfaces with a simulated version
- **Statement**: The `midi` layer SHALL expose interfaces for the input, the output and the list of ports, for replacing the real devices in tests (RQ-MID-012).
- **Rationale**: Proven in Xplorer (FACT-XPC-1934), and leaves the way open to the MIDI channel of the host.

### DEC-MID-002: Direct access to the MIDI devices
- **Statement**: The plugin SHALL use the devices of the system through `juce_audio_devices`, opened and closed on the message thread, for its messages, in the plugin as in the standalone application.
- **Rationale**: Does not depend on the SysEx support of the host. To be confirmed by a prototype in several hosts before the DAW features; DEC-MID-001 limits the cost of a change. JUCE requires the message thread. No port is opened when the plugin is created, since a host also creates it to scan it. JUCE 9.0.7 can share one Windows device between two instances of a process, each with its own delay: `midi_juce` therefore reserves each output for one session per process. A disappearance is read from the list of ports, because a failed SysEx sending is not reported on Windows.

### DEC-MID-003: Single sending thread with a queue of keys
- **Statement**: The `midi` layer SHALL use one queue of keys (target and parameter, or whole target), emptied by one thread that exists only while an output is open, for sending each message with the content it has when it leaves.
- **Rationale**: A key already waiting keeps its place (RQ-MID-006). A whole Tone or Patch removes the waiting keys that it contains, and a parameter it contains adds no key while it waits. The last message sent therefore always holds the current value, whatever the order, the transport or the channel. Ready-made messages in the queue were rejected: an older whole Tone could leave after a newer value. Xplorer instead adds a copy at each delay, which can pile up. The queue takes the time as an argument, so tests need no waiting. The three controllers of an NRPN change are one entry. With the link on, equal waiting values of A and B leave as one A+B number. `std::thread` is used, since `std::jthread` is missing from the macOS compilers before Xcode 26.

### DEC-MID-004: Origin carried by each change
- **Statement**: The `editor` layer SHALL use an origin (`user`, `host`, `synth` or `project`) carried by each change for deciding whether to send it (RQ-MID-008).
- **Rationale**: Xplorer blocks the setting of parameters during an update, which can lose a simultaneous change of the user; an origin loses none. The A+B link applies to the origin `user` only: VST3 forbids an automated parameter from changing another one (RQ-DAW-004). The origin `project` is a reloaded state, sent as a whole sound (DEC-DAW-009).

### DEC-MID-005: Transport strategy for Tone changes
- **Statement**: The `editor` layer SHALL use one encoder per transport, SysEx or NRPN, each declaring what it can send, for choosing the transport and reporting the unavailable functions (RQ-MID-002, RQ-MID-004).
- **Rationale**: The rest of the editor does not know the transport. The choice applies to Tone parameters; what only SysEx can carry is reported as unavailable with NRPN, and an entry that already waits and that NRPN cannot carry is removed when NRPN is chosen: since 2026-12-26, no SysEx message leaves then (owner).

### DEC-MID-006: Message thread as owner of the state
- **Statement**: The `editor` layer SHALL use the message thread for every change of its state, with an inbox for the received messages, except the host values, which the sending thread takes just before it encodes a message.
- **Rationale**: One lock protects the state and the queue between both threads and gives every change a single order. Automation must not stop when the host keeps the message thread busy (DEC-DAW-005). Observers are always called on the message thread. No port and no observer is called with a lock held: JUCE waits for the end of the reception when a port is closed, which would block both threads.

### DEC-MID-007: Priority of the value to send
- **Statement**: The `editor` layer SHALL ignore a received value if one of the same parameter waits, is being sent, or was changed or sent after its reception, for keeping the editor and the synthesizer equal.
- **Rationale**: The sent value reaches the JX-10 last. A change made after the reception is newer even if it is not sent, for lack of an output or of a transport that carries it. A cancelled sending would lose the change of the user if the JX-10 repeated what it receives; the one that was tried does not (FACT-HWT-004).

## Consequences
- **Easier**: complete tests without hardware; adding the MIDI channel of the host later.
- **Harder**: the order of closing matters: input, sending thread, output, then state. On Windows, a blocked SysEx can delay it by several seconds.
- **Constrained**: if the same parameter moves on both sides within a few milliseconds, the editor and the JX-10 can differ until its next change. An output can be used by one session per process, and on Windows perhaps by one program only. With JUCE 9.0.7, the list of devices can stop changing in a host once all the SuperJX instances have been removed and one is added again: an unplugging is then not seen, until the host restarts. A device that leaves and comes back in less than about 500 ms, or while the message thread is busy, is not seen either: its ports are dead until they are closed in all the instances of the process, then opened again. After an unplugging seen by several instances, only the first one gets the input back, the others being told that it is refused. To be tried in the prototype of DEC-MID-002.

## Alternatives Considered
- **MIDI output of the host only**: simple, but depends on the host for SysEx and needs a routing by the user.
- **Sending from the audio thread**: precise, but stops when the host stops, and a wait there breaks the sound.
- **One timer per parameter**: no global delay between messages.

## Diagram

```mermaid
classDiagram
    class EditorSession {
        tones
        patch
        change(parameter, value, origin)
    }
    class Transport {
        <<interface>>
        canSend(parameter)
        encode(change)
    }
    class SendQueue {
        delay
        add(key)
        take(now)
    }
    class MidiOutputPort {
        <<interface>>
        send(message)
    }
    class MidiInputPort {
        <<interface>>
        onMessage
    }
    Transport <|.. SysexTransport
    Transport <|.. NrpnTransport
    MidiOutputPort <|.. SimulatedOutput
    MidiOutputPort <|.. JuceOutput
    MidiInputPort <|.. SimulatedInput
    MidiInputPort <|.. JuceInput
    EditorSession --> Transport
    EditorSession --> SendQueue
    SendingThread --> EditorSession
    SendingThread --> MidiOutputPort
    MidiInputPort --> EditorSession
```

```mermaid
sequenceDiagram
    participant UI as User
    participant S as EditorSession
    participant Q as SendQueue
    participant T as Sending thread
    participant JX as JX-10
    UI->>S: cutoff A = 60 (origin user)
    S->>Q: add(A.cutoff)
    UI->>S: cutoff A = 64 (origin user)
    S->>Q: already waiting, place kept
    T->>S: next(now), delay elapsed
    S->>Q: take(now)
    S-->>T: A.cutoff encoded with 64
    T->>JX: F0 41 36 ... 22 40 F7
    JX->>S: IPR resonance B = 80 (origin synth)
    S-->>UI: notification, nothing queued
```
