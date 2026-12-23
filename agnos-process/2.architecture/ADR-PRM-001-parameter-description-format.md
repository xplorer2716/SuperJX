# ADR-PRM-001: Parameter description format

## Status
Accepted

## Context
The 44 Tone and 33 Patch parameters must be described outside the code (RQ-PRM-001 to RQ-PRM-003), checked before use
(RQ-PRM-005), shown as on the JX-10 (RQ-PRM-006), and be the only source for SysEx, NRPN and, later, the user interface and the host automation. A plugin
is loaded from a folder chosen by the host, so a separate file could be missing at run time.

## Decision

### DEC-PRM-001: JSON file for parameter descriptions
- **Statement**: The project SHALL use one JSON file per ROM family, `data/jx10-vecoven3.json`, for describing the parameters (RQ-PRM-001).
- **Rationale**: Readable, comparable in Git, and read by `juce_core` without another dependency. Each entry cites the FACT identifiers of its numbers.

### DEC-PRM-002: Embedding of the file at build
- **Statement**: The build SHALL embed the JSON file in the `jx10` library through a generated source file, for having it always available in the plugin.
- **Rationale**: No path to look for in a host. A CMake script is used, since the binary data tool of JUCE is not built when only its modules are used (RQ-BLD-003).

### DEC-PRM-003: Permanent text identifier for each parameter
- **Statement**: Each parameter SHALL use a permanent text identifier, such as `tone.vcf.cutoff`, for being named in the code, saved states and host automation.
- **Rationale**: A SysEx number may differ in ROM 4.x, and a displayed name may change; saved projects must stay valid.

### DEC-PRM-004: Two value kinds in the descriptions
- **Statement**: Each parameter SHALL use one of two kinds, `range` or `steps`, for describing its values.
- **Rationale**: They cover every row of FACT-VEC-212 to FACT-VEC-245 and FACT-VEC-249 to FACT-VEC-294. The chromatic shift is a `steps` list from -24 to +24, which avoids a third kind.

### DEC-PRM-005: Displayed scale in the range descriptions
- **Statement**: Each `range` parameter SHALL use a `display` field, either two bounds or `note`, for giving the text of its raw values (RQ-PRM-006).
- **Rationale**: The scale depends on the parameter, so it belongs to the data (RQ-PRM-001). With bounds, the displayed value is `from + floor((raw - min) x (to - from + 1) / (max - min + 1))`: equal shares, both ends reached. It is written with two digits, or without padding if the scale goes above 99, and with its sign if the scale has negative values. The raw value stays the only one stored: over the 111 Tones supplied, the parameters shown from 00 to 99 use the 128 raw values, which a storage on 100 values would lose.

### DEC-PRM-006: Starting value in each description
- **Statement**: Each parameter and each name SHALL use an `initial` field, completed by an `undescribed` list for the other bytes, for giving the starting sound (RQ-MID-014).
- **Rationale**: The sound is data of the ROM family, next to the ranges that it must respect: the reading of the file refuses an initial value outside them. A `.syx` file was rejected: it is not readable, and has no place for `33H` and `34H`.

## Consequences
- **Easier**: supporting ROM 4.x; checking the whole table with one test against the facts.
- **Harder**: the compiler does not see a wrong identifier; a test must cover those used in the code.
- **Constrained**: two raw values in a row may show the same number; an identifier never changes once a version is published.

## Alternatives Considered
- **C++ table generated from the spreadsheet**: checked by the compiler, but contrary to specification N3.
- **File read at run time**: editable by the user, but can be missing or altered.
- **ODS sheet used directly**: has no SysEx number nor value, and holds errors.

## Diagram

```mermaid
classDiagram
    class ParameterSet {
        rom
        find(id)
        findBySysex(level, number)
    }
    class Parameter {
        id
        name
        caption
        section
        level
        sysexNumber
        controlNumber
        kind
        displayText(raw)
    }
    class Step {
        value
        label
    }
    ParameterSet "1" --> "77" Parameter
    Parameter "1" --> "0..*" Step
```

```mermaid
sequenceDiagram
    participant Build as CMake
    participant Lib as jx10
    participant Set as ParameterSet
    Build->>Lib: embed jx10-vecoven3.json
    Lib->>Set: read at first use
    Set->>Set: check fields, numbers, values
    alt valid
        Set-->>Lib: 77 parameters
    else invalid
        Set-->>Lib: refusal naming the entry
    end
```
