# Project rules

Added to the AGNOS process.

## Source facts (FTR-IDX-001, ADR-IDX-001)

- `agnos-process/0.facts/` holds the source documents, cited by permanent identifiers `FACT-<TRI>-<NNN>`: `<TRI>` is the source.
  These identifiers are not in `process.idx.md`.
- Search with the `facts-search` skill before opening a file of `0.facts/`.
- Cite the facts used, in `Rationale`, `Dependencies` or a code comment, beside the requirement identifier, never instead of it.
- Check an OCR fact on its source page. Settle a contradiction by a requirement or a decision that cites all its facts.
- After a change in `0.facts/`, rebuild the index with the `facts-index` skill, never by hand.

## Xplorer editor (RQ-IDX-014, DEC-IDX-010)

- `0.facts/softwares/XplorerEditor/`: never edit nor compile it. It shows how to make an editor, never how the JX-10 behaves.
- Reused code goes into SuperJX namespaces and include paths, never `xplorer`, `midiapp`, `common::midi` nor `xpl`. It cites
  `FACT-XPC-NNN` and the SuperJX requirement fulfilled, never Xplorer's own `RQ-`, `ADR-` or `DEC-`.

## Before a task is done (RQ-BLD-001, RQ-SYX-010, TASK-PRC-001, TASK-PRC-006, TASK-PRC-008)

- **Results**: say that a test, build or check passes only after reading its finished output: exit code, passed, failed, skipped.
  Until then, say "running" or "not checked".
- **Clean copy**, before the commit, if code, tests or build files change: stage, `git checkout-index -a --prefix=<empty folder>/`, then configure,
  build and test `core` there. Use a new folder each time, and change no file in it. It shows the files missing from Git. `-DFETCHCONTENT_SOURCE_DIR_JUCE=<path>` and
  `-DFETCHCONTENT_SOURCE_DIR_CATCH2=<path>` reuse the downloaded sources.
- **Real files**: compare a requirement on a message, file or value with all the files of `0.facts/` that hold it,
  before presenting it. Write a gap with a manual in the `Rationale`; without a real file, write "to be validated on the hardware".

## Work given to an agent (TASK-PRC-003)

- One stage for each request: specification (FTR, RQ, ADR, plan with its tasks) or implementation, never both. The agent stops at
  its end.
- An implementation request holds the commit hash of a specification accepted by the owner.
- Tests first: the agent reports their failures seen before the code.
- Before a merge, check in the history: specification, tests, then code. If not, do not merge, and tell the owner.
- Choose the model for the stage, and tell it to the owner at the start.

## Before a merge (TASK-PRC-005)

- An agent that wrote none of the change verifies it: the specification before its code is written, then the code against its
  requirements before the merge. Such a request may cover both stages.
- It changes no file of the project, but may build and run in another folder. It confirms each defect by following the code to its
  end or by running something.
- Correct blocking defects before the merge. Tell the owner of the others, and of any correction not verified again.

## Windows (RQ-BLD-001, TASK-PRC-001, TASK-PRC-007)

- Git Bash turns an argument or a variable that starts with `/` into a path: write `-MP4`, not `/MP4`.
- Never name a source or test folder `build`: `.gitignore` excludes it.
- A `cd` stays in effect: use `( cd <folder> && ... )`.
- Set `PYTHONUTF8=1` for the Python scripts, which spoil « » otherwise. A whole file changed in `git diff --stat` has CRLF line ends: put LF back.
- Clean copy: the path of JUCE is `FETCHCONTENT_SOURCE_DIR_JUCE` in `build/core/CMakeCache.txt`.

## C++ and JUCE traps (RQ-BLD-005, TASK-PRC-002, TASK-PRC-004, TASK-PRC-007)

- `std::back_inserter` needs `<iterator>`. Deprecated functions are errors, such as `AffineTransform::getScaleFactor()`.
- Write `juce::Slider::SliderLayout` in full in a `LookAndFeel`.
- Cast the difference of two colour channels, an `int`, before it becomes a `float`.
- Before naming a constant in a header, search the name in `tests/`: the same name there is ambiguous.
- RQ-DSN-010 refuses `x / 2` inside a drawing call: name the result first.
- "File not found" in the editor on a new C++ file is a wrong error: only the build counts.
- GCC refuses what MSVC accepts: give a new aggregate member an explicit default, such as `wave{}`; write a loop on pairs
  `for (const auto& [a, b] : ...)`, with the `&`; never keep a reference returned by a function that was given a temporary.
