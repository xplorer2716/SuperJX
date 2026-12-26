# Project rules

Rules of this project, added to the AGNOS process.

## Source facts (FTR-IDX-001, ADR-IDX-001)

- `agnos-process/0.facts/` holds the source documents. Each piece of information has a permanent identifier
  `FACT-<TRI>-<NNN>`, where `<TRI>` is its source, not a functional area.
- **Search before reading.** Look for information with the `facts-search` skill before opening a file of `0.facts/`.
- **Cite the facts used.** A requirement, decision, task or code element that rests on a source document cites its
  `FACT` identifiers: in the `Rationale` or `Dependencies` field of an artifact, in a comment in code. A `FACT`
  identifier adds to the requirement identifier and never replaces it.
- **Check OCR facts** on the source page before using a value.
- **Contradictions** between facts are settled by a requirement or a decision that cites them all.
- **Rebuild the index** with the `facts-index` skill when a file of `0.facts/` changes. Never edit the index by hand.
- `FACT` identifiers are not listed in `process.idx.md`.

## Xplorer editor as a reference (RQ-IDX-014, DEC-IDX-010)

- `agnos-process/0.facts/softwares/XplorerEditor/` is an unchanged copy: never edit it nor compile it.
- **Its facts say how an editor can be made**, never how the JX-10 behaves: a JX-10 value cites a JX-10 source.
- **No Xplorer namespace in SuperJX.** Reused code goes into SuperJX's own namespaces: never `xplorer`, `midiapp`,
  `common::midi` or `xpl`, nor include paths of these names.
- **Reused code cites its origin** (`FACT-XPC-NNN`) and the SuperJX requirement it fulfils; Xplorer's own `RQ-`, `ADR-`
  and `DEC-` identifiers are not copied.

## Checks before a task is done (RQ-BLD-001, RQ-SYX-010, TASK-PRC-001)

- **Test a clean copy.** Before the commit of a task that changes code, tests or build files, stage its files, export
  them with `git checkout-index -a --prefix=<empty folder>/`, then configure, build and test the `core` preset there.
  Only this shows a file that is missing from Git, such as one excluded by `.gitignore`. The sources already downloaded
  can be reused: `-DFETCHCONTENT_SOURCE_DIR_JUCE=<path>` and `-DFETCHCONTENT_SOURCE_DIR_CATCH2=<path>`.
- **Compare a requirement with the real files.** A requirement on a message, file or value is compared with the files of
  `0.facts/` that hold it, all of them, before it is presented. A gap between a manual and the files is written in the
  `Rationale`. Without a real file, the requirement says that it is to be validated on the hardware.

## Work given to an agent (TASK-PRC-003)

- **One stage for each request.** An agent gets the specification (FTR, RQ, ADR, plan with its tasks) or the implementation,
  never both. It stops at the end of its stage.
- **No implementation without a specification** committed and accepted by the owner. Its commit hash is in the request.
- **Tests first** in the implementation: the agent reports the failures seen before the code was written.
- **The order is checked, not believed.** Before a merge, the history of the agent's branch shows the specification, then the
  tests, then the code. If not, the work is not merged and the owner is told.
- The model of the agent is chosen for its stage, and told to the owner at the start.

## Windows environment (RQ-BLD-001, TASK-PRC-001)

- **Slash options in Git Bash**: an argument or variable that starts with `/` becomes a path. Write `-MP4`, not `/MP4`.
- **Folder names**: never name a source or test folder `build`, which `.gitignore` excludes everywhere.
- **Current folder**: a `cd` stays in effect for the next commands. Use a subshell, `( cd <folder> && ... )`.

## C++ and JUCE compilation traps (RQ-BLD-005, TASK-PRC-002, TASK-PRC-004)

- **`<iterator>`** is needed for `std::back_inserter`.
- **Deprecated functions are errors**: `AffineTransform::getScaleFactor()` is one.
- **`juce::Slider::SliderLayout`** is written in full in a `LookAndFeel`.
- **Colour channels**: the difference of two channels is an `int`; cast it before it becomes a `float`.
- **Raw visual values**: the test of RQ-DSN-010 refuses `x / 2` inside a drawing call; name the result first.
- **Errors of the editor on new C++ files** ("file not found") come from its missing include paths: only the build counts.
- **GCC, on Linux, refuses code that MSVC accepts**:
  - a new member of an aggregate needs an explicit default, such as `wave{}`, or each older use that omits it is refused;
  - a loop on pairs is written `for (const auto& [a, b] : ...)`: without `&`, each pair is copied;
  - a reference returned by a function must not be kept when an argument is a temporary, such as a literal made into a `std::string`.
