# ADR-DAW-001: Host integration

## Status
Accepted

## Context
The plugin makes no sound, yet a VST3 host must load it, automate it (RQ-DAW-001 to RQ-DAW-005), save its complete
sound (RQ-DAW-006) and give it back so that it is sent to the JX-10 (RQ-DAW-008), slowly (RQ-MID-005), without ever
delaying the audio thread (RQ-DAW-014). Facts checked on 2026-12-23, in the source of JUCE 9.0.7 where a file is named:

- **SysEx through the host is possible but not dependable.** VST3 has a SysEx event
  ([Steinberg](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/About+MIDI/Index.html)),
  and JUCE converts it both ways with `F0` and `F7` since a
  [correction of November 2023](https://github.com/juce-framework/JUCE/commit/123576bb2c9d089949e3392338f8c36c764567fb).
  Steinberg says that it
  [should work in Cubase](https://forums.steinberg.net/t/vst3-midi-sysex-control-change-and-channel-mode-support/201596)
  in both directions; Ableton says that Live transfers SysEx
  [through Max for Live devices](https://help.ableton.com/hc/en-us/articles/360003148640-SysEx-support) (read only as a
  search extract). Nothing was found for most other hosts.
- **VST3 has no MIDI effect category**
  ([list](https://github.com/juce-framework/JUCE/blob/9.0.7/modules/juce_audio_processors_headless/format_types/VST3_SDK/pluginterfaces/vst/ivstaudioprocessor.h#L48-L94)),
  but it has `Instrument|External`, "External Instrument (wrapped Hardware)".
- **A Windows port may accept one program only.** `midiOutOpen` can answer
  ["already allocated"](https://learn.microsoft.com/en-us/windows/win32/api/mmeapi/nf-mmeapi-midioutopen). Since
  [February 2026](https://blogs.windows.com/windowsexperience/2026/02/17/making-music-with-midi-just-got-a-real-boost-in-windows-11/)
  Windows 11 makes every port shareable "regardless of the driver or API used", but it is enabled by steps, and
  [old drivers stay exclusive](https://devblogs.microsoft.com/windows-music-dev/windows-midi-services-rollout-known-issues-and-workarounds).
- **On macOS, ports belong to a system server** that all programs call to reach the devices
  ([Apple](https://developer.apple.com/documentation/coremidi/midi-services)), so several programs should be able to share
  them. A sandboxed host needs an entitlement to reach it
  ([TN2312](https://developer.apple.com/library/archive/technotes/tn2312/_index.html), old document), which a plugin cannot
  add. Neither point was tested.

## Decision

### DEC-DAW-001: External instrument with silent output
- **Statement**: The plugin SHALL use the VST3 category `Instrument|External`, with one event input and one silent stereo output, for being accepted by hosts as an instrument.
- **Rationale**: An instrument with a stereo output is the most common form of plugin, and the category describes hardware. The notes of its event input go to the JX-10 (RQ-DAW-018, DEC-DAW-013). JUCE options: `IS_SYNTH TRUE`, `NEEDS_MIDI_INPUT TRUE`, `NEEDS_MIDI_OUTPUT FALSE`, `IS_MIDI_EFFECT FALSE`. To be confirmed in real hosts (RQ-DAW-016).

### DEC-DAW-002: Infinite tail for continuous processing
- **Statement**: The plugin SHALL return an infinite tail length for keeping the host calling it during silence.
- **Rationale**: Automation reaches a VST3 processor [only through the processing call](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/Parameters+Automation/Index.html), and Cubase has a preference that suspends silent plugins ([Steinberg help](https://archive.steinberg.help/cubase_pro_artist/v9/en/cubase_nuendo/topics/audio_effects/audio_effects_smart_plug_in_processing_c.html), search extract). Steinberg gives [`kInfiniteTail`](https://steinbergmedia.github.io/vst3_dev_portal/pages/FAQ/Processing.html) as a remedy; JUCE returns it when `getTailLengthSeconds()` is infinite.

### DEC-DAW-003: JUCE parameters without value tree
- **Statement**: The plugin SHALL use `juce::AudioParameterInt` and `juce::AudioParameterChoice` objects created from the parameter descriptions, without `AudioProcessorValueTreeState`, for exposing them to the host (RQ-DAW-001, RQ-DAW-002).
- **Rationale**: The sound already lives in the `editor` layer, with bytes that no parameter describes; a value tree would be a second, incomplete copy. Its listeners also [take a lock](https://github.com/juce-framework/JUCE/blob/9.0.7/modules/juce_audio_processors/utilities/juce_AudioProcessorValueTreeState.cpp#L179-L190) on the audio thread. The attachments of JUCE to sliders and lists work without it. `JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS`, first set to 0, is 1 since RQ-DAW-018 (DEC-DAW-014): the event input adds [2080 "MIDI CC" parameters](https://github.com/juce-framework/JUCE/blob/9.0.7/modules/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp#L1793-L1810) (16 channels by 130) to the list of the host.

### DEC-DAW-004: Host identifiers taken from descriptions
- **Statement**: Each host parameter SHALL use as identifier the one of its description, preceded by `a.` or `b.` for a Tone, such as `a.tone.vcf.cutoff`, for staying valid in saved projects (RQ-DAW-003).
- **Rationale**: Extends DEC-PRM-003. JUCE derives the VST3 number from this text by a hash; computed on the 117 identifiers, it gives 117 different numbers. The version hint of `juce::ParameterID` is 1 for all the parameters of the first version, and higher for later additions: it only acts in the Audio Unit format, but cannot be corrected afterwards.

### DEC-DAW-005: Lock-free mailbox for host changes
- **Statement**: The plugin SHALL use a fixed table with one atomic value and one change flag per host parameter for passing the changes from the audio thread to the sending thread (RQ-DAW-014).
- **Rationale**: The audio thread only writes; the sending thread reads the changed entries before each message and applies them with the origin `host`, under the lock of the state (DEC-MID-006). While no output is open there is no sending thread, and the message thread does it. The newest value replaces the previous one, as in RQ-MID-006. JUCE uses the same mechanism in its VST3 wrapper for the opposite direction (`CachedParamValues`). The changes are read in turn, so that none waits for ever (RQ-DAW-015).

### DEC-DAW-006: JSON state with raw message bytes
- **Statement**: The plugin SHALL use a JSON text for the saved state, with a format number, the ROM family, the data bytes of both Tones and of the Patch in hexadecimal, unknown values included as such, and the MIDI settings (RQ-DAW-006, RQ-DAW-007).
- **Rationale**: The bytes are those of the APR messages, whose conversion is proven on real files (RQ-SYX-010), so nothing can be forgotten. The text stays under 1 KB and readable, and `juce_core` already reads JSON for the descriptions. The whole text is checked before any value changes (RQ-DAW-012).

### DEC-DAW-007: System MIDI ports in the hosted plugin
- **Statement**: The plugin SHALL use the MIDI ports of the system in a host as in the standalone application, through WinMM on Windows and CoreMIDI on macOS, for exchanging SysEx.
- **Rationale**: Confirms DEC-MID-002: no host has to pass SysEx. WinMM is the default of JUCE and becomes shareable with the new Windows service without a change; the direct use of Windows MIDI Services needs [packages at build and at run time](https://github.com/juce-framework/JUCE/blob/9.0.7/docs/CMake%20API.md) for MIDI 2.0, useless here. JUCE requires ports to be opened and closed on the message thread. To be confirmed in real hosts.

### DEC-DAW-008: Reservation of an output by one plugin
- **Statement**: The `midi_juce` layer SHALL use one reservation per system output in the process for refusing it to a second plugin (RQ-DAW-013).
- **Rationale**: Same mechanism as in DEC-MID-002. A connection shared by all the plugins was considered: it respects the delay too, but two plugins for one JX-10 would still replace each other's sound. Relying on JUCE is not enough: it shares a WinMM port inside a process, but [its cache](https://github.com/juce-framework/JUCE/blob/9.0.7/modules/juce_audio_devices/native/juce_Midi_windows.cpp#L2606-L2626) does not replace the entry of a port already closed once or refused once: read in the code, not tested.

### DEC-DAW-009: Whole sound as one queue replacement
- **Statement**: The `editor` layer SHALL use one operation that empties the waiting messages of its plugin and queues the whole sound, with a new origin `project`, for sending a reloaded state (RQ-DAW-008).
- **Rationale**: A waiting change belongs to the previous sound. The origin `project` updates the values shown by the host without sending 117 separate messages, which would take 2.3 s. With NRPN chosen, nothing is queued (RQ-DAW-008). The three messages hold 195 bytes (61 for the Patch, 67 for each Tone), thus 62 ms of MIDI transmission.

### DEC-DAW-010: Host notification from the message thread
- **Statement**: The plugin SHALL use the message thread for giving the host the changes of the user and of the synthesizer, and keep the given values until they come back, for at most one second, for ignoring this echo (RQ-DAW-005).
- **Rationale**: VST3 [requires](https://github.com/juce-framework/JUCE/blob/9.0.7/modules/juce_audio_processors_headless/format_types/VST3_SDK/pluginterfaces/vst/ivsteditcontroller.h#L221-L235) edits from the user interface thread, between a start and an end of gesture. Each edit then returns through the audio thread; JUCE ignores it if it equals the current value, but not when an older value arrives during a fast movement: it would be sent to the JX-10. A change without a host parameter uses `withNonParameterStateChanged`, which JUCE turns into a modified project.

### DEC-DAW-011: Steinberg validator among the tests
- **Statement**: The build SHALL use the `validator` program of the VST3 SDK, at the fixed tag `v3.8.0_build_66`, as a test of the `plugin` preset for checking each built plugin (RQ-DAW-016).
- **Rationale**: JUCE includes the SDK without this program. It is under the MIT licence, serves for the tests only and is not distributed. Tried on 2026-12-25 on Linux: it is compiled in 11 s with four cores, without VSTGUI nor the examples, and finds one fault in the present plugin, a program without a name (46 tests passed, 1 failed). Not tried on Windows nor on macOS.

### DEC-DAW-012: Periodic reading of the mailbox
- **Statement**: The sending thread SHALL use a wait of at most one delay while an output is open for reading the changes of the host without being woken by the audio thread.
- **Rationale**: Waking a thread needs a lock or a call to the system, which RQ-DAW-014 excludes from the audio callback. A change waits at most one more delay, which RQ-DAW-015 allows. The cost is about 50 readings of 117 flags per second. Without an open output, a timer of the message thread reads the mailbox (DEC-DAW-005).

### DEC-DAW-013: Lock-free line for the playing of the host
- **Statement**: The plugin SHALL use a line of fixed size with one writer, the audio thread, and one reader, the sending thread, each message having the time at which it must leave, for transmitting the playing of the host.
- **Rationale**: Unlike a parameter (DEC-DAW-005), a note must not replace another one. The reader puts what is due into the played line of DEC-STA-007, which goes before the parameter changes. As in DEC-DAW-012, the audio thread wakes nobody: the sending thread reads the line every 2 ms, and at the time of the next message, once the host has called the plugin; the standalone program, which has no such call, keeps its longer waits. JUCE sets the timer of Windows to 1 ms. A line that is full loses messages, thus ends of notes: RQ-DAW-019 then ends all the held ones.

### DEC-DAW-014: MIDI controllers as parameters of JUCE
- **Statement**: The build SHALL use `JUCE_VST3_EMULATE_MIDI_CC_WITH_PARAMETERS=1` for receiving the controllers, the pitch bend and the aftertouch of a VST3 host.
- **Rationale**: VST3 gives a plugin its notes as events, but these as parameters that it must declare. JUCE declares 16 channels by 130 controllers, 2080 parameters that cannot be automated, after the 117 of SuperJX, whose identifiers do not change (RQ-DAW-003). Accepted by the owner on 2026-12-29: default choice of JUCE, without a change of its code. If the list of a host becomes unreadable, a table reduced to the useful controllers needs a change of the file of JUCE.

## Consequences
- **Easier**: same behaviour in every host, whatever it does with SysEx; projects readable without SuperJX.
- **Harder**: the user must choose a port in the plugin, and free it in the host if Windows does not share it.
- **Constrained**:
  - the JX-10 follows about 50 changes per second: automating many parameters at once gives audible steps;
  - an export faster than real time cannot drive the JX-10, whose sound must be recorded in real time; the infinite
    tail might also lengthen an export: to be tested;
  - a host that puts each plugin in its own process, such as Bitwig Studio in its mode
    ["Individually"](https://bitwig.com/userguide/latest/vst_plug-in_handling_and_options), hides the
    reservation of an output from the other plugins: two of them could then use the same JX-10;
  - the plugin code, the manufacturer code and the identifiers never change after the first published version.
- **Closing**: JUCE can block for several seconds in a SysEx sending if the driver does not answer; removing the plugin then
  waits as long. Accepted, since it is limited in time and needs a faulty driver.

## Alternatives Considered
- **MIDI effect (`IS_MIDI_EFFECT`)**: a notion of Audio Unit without equivalent in VST3; users report that
  [Live does not load such a plugin](https://forum.juce.com/t/vst3-midi-plugins-wont-load-in-ableton-live/36323) (search extract).
- **Audio effect (`Fx`)**: loads everywhere, but on an audio track or an insert, where a synthesizer editor is not
  looked for. It remains the fallback if a host refuses the silent instrument.
- **MIDI output of the host as a second path**: avoids exclusive ports, but depends on SysEx in each host and needs a
  routing by the user, plus another path for reception. DEC-MID-001 leaves it possible, with `NEEDS_MIDI_OUTPUT`.
- **`AudioProcessorValueTreeState`**: usual in JUCE plugins, rejected in DEC-DAW-003.
- **Lock-free list of all the changes**: keeps the values that the delay makes useless, and can be full.
- **Reading of the host parameters by a timer**: runs on the message thread, which hosts block during dialogs and exports.
- **State as a `.syx` file**: no place for the ports, an unknown value and a format number.
- **Real-time-only category (`OnlyRT`)**: would slow every export, even when the JX-10 is already recorded.

## Diagram

```mermaid
classDiagram
    class SuperJxProcessor {
        processBlock()
        getStateInformation()
        setStateInformation()
    }
    class HostParameter {
        identifier
        versionHint
        value
    }
    class HostMailbox {
        write(parameter, value)
        takeChanges()
    }
    class ProjectState {
        format
        rom
        toneA, toneB, patch
        midiSettings
    }
    class EditorSession {
        change(parameter, value, origin)
        load(sound)
    }
    class OutputReservation {
        port
        owner
    }
    SuperJxProcessor "1" --> "117" HostParameter
    SuperJxProcessor --> HostMailbox
    SuperJxProcessor --> ProjectState
    SuperJxProcessor --> EditorSession
    HostMailbox --> EditorSession
    ProjectState --> EditorSession
    EditorSession "1" --> "0..1" OutputReservation
```

```mermaid
sequenceDiagram
    participant H as Host
    participant P as Plugin, message thread
    participant S as EditorSession
    participant T as Sending thread
    participant JX as JX-10
    H->>P: setStateInformation(state)
    P->>P: check the whole text
    P->>P: open the saved ports
    P->>S: load(sound), origin project
    S->>T: empty the waiting messages, queue the sound
    T->>JX: APR Patch
    T->>JX: APR Tone A, APR Tone B
```

```mermaid
sequenceDiagram
    participant H as Host, audio thread
    participant M as HostMailbox
    participant T as Sending thread
    participant S as EditorSession
    participant JX as JX-10
    H->>M: A cutoff = 60
    H->>M: A cutoff = 64, replaces 60
    T->>M: takeChanges, delay elapsed
    M-->>T: A cutoff = 64
    T->>S: change(A cutoff, 64, origin host)
    S-->>T: message for Tone A only
    T->>JX: F0 41 36 00 24 20 01 22 40 F7
```
