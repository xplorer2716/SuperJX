---
name: code-analysis
description: Static analysis of the C++ code of SuperJX with Cppcheck, critical and major findings first. USE FOR - checking code before a commit or a pull request; "analyse the code", "cppcheck", "code quality"; deciding whether a finding is a real fault or a wrong one. Not for compiler warnings, which the build already refuses, nor for running tests - use linux-checks.
---

# Static analysis

Implements TASK-BLD-005 (RQ-BLD-007). Needs Cppcheck (`apt-get install cppcheck` in a cloud session) and one built preset, for
the generated headers.

| Command | Use |
|---|---|
| `bash .claude/skills/code-analysis/scripts/analyse.sh` | Critical (`error`) and major (`warning`) findings; exit code 1 if there is one |
| `... analyse.sh all` | The other severities too: they never fail |
| `... analyse.sh [all] <file or folder>...` | A part of the code only |

## For each critical or major finding

1. Read the code at the line. Say what would go wrong, and with which input.
2. **Real fault**: a test that fails because of it, then the correction. It follows the process: a task, a requirement.
3. **Wrong finding**: check it by the documentation of the function, or by the tests with the detectors of the compiler (below).
   Then silence it at its line, with the reason. Never in the script, nor for a whole file:
   `// cppcheck-suppress <identifier> ; wrong: <reason> (RQ-BLD-007)`
4. Do not rewrite correct code only to please the tool. Minor findings are told to the owner, not corrected unasked.

## Detectors of the compiler

In a folder of the scratchpad, for the lower layers, in about four minutes:

```bash
cmake --preset core -B <folder> -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS" \
    -DFETCHCONTENT_SOURCE_DIR_JUCE=$PWD/build/core/_deps/juce-src -DFETCHCONTENT_SOURCE_DIR_CATCH2=$PWD/build/core/_deps/catch2-src
cmake --build <folder> -j3 && ctest --test-dir <folder> -j4
```

## Known limits

- The headers of JUCE and Catch2 are not read: Cppcheck 2.13 stops at their macros. A fault that depends on them is not seen.
- Cppcheck 2.23 gives 13 wrong `uninitMemberVarNoCtor` findings, on aggregates always created with all their values; 2.13 does not.
- With the project's compilation database, six test files were skipped for this reason: the script does not use it.
