<!-- AGNOS:BEGIN - written by agnos-init, do not edit: call agnos-init again to update -->
## AGNOS process

This project follows the AGNOS process, installed as a plugin.

Before any other action, invoke the skill named `agnos-instructions` and follow it. Run its START SESSION ACTION only when the user asks to start a session.
After a compaction, invoke `agnos-instructions` again before going on, even if it seems loaded.

<!--
Notes for developers on how the process stays in the agent's context. Claude Code strips these comments; GitHub Copilot may not.

This same block is in CLAUDE.md and AGENTS.md. The process itself is not in this file: it is the skill
`agnos-instructions`, which lives only in the conversation once invoked. This file is reloaded; the skill is not.

Claude Code (reads CLAUDE.md, and AGENTS.md only when there is no CLAUDE.md):
- Session start, new conversation or /clear: CLAUDE.md is loaded, the skill is gone; this block orders it invoked again.
- Compaction, automatic or /compact: CLAUDE.md is re-read from disk. An automatic compaction re-attaches only the first
  5,000 tokens of each skill, within 25,000 tokens for all skills; the process skill is longer, so its end is cut.
  The documentation does not say whether /compact does the same. Hence the order above to invoke it again.

GitHub Copilot (reads AGENTS.md, and CLAUDE.md too when chat.useClaudeMdFile is on):
- Session start or new chat: the instruction files are included, the skill is loaded again only when invoked.
- Long chats are summarised; the documentation does not say what happens to a loaded skill, so the same order applies.

To check that the process is loaded, ask the agent to quote a rule from its end, such as the Error Recovery Protocol.
-->

- If that skill is not available, stop and tell the user to install the AGNOS plugin.
- Read `agnos-process/project-rules.md` when it exists: this project's own rules, added to the process. `agnos-process/project-rules.md` is the improvement target: the process's improvements go into it, never into a file of the plugin.
- Run the commands from this project's root, where `agnos-process/` is.
- Where the process asks the user a question, use the built-in user-question tool (`askQuestion` on GitHub Copilot, `AskUserQuestion` on Claude Code), or ask in chat and wait for the answer.
<!-- AGNOS:END -->
# AGENTS.md

Guidance for AI coding agents working in this repository.
`CLAUDE.md` imports this file, so keep project instructions here.

## Project overview

- **Name:** SuperJX
- **Purpose:** VST3 and standalone editor/librarian for the Roland JX-10 with Vecoven 3.x ROM.
- **Stack:** C++ / JUCE
- **Status:** Tested with a real JX-10 on Windows; first release on 2026-12-28

## Commands

| Task | Command |
|---|---|
| Install | `cmake --preset core` |
| Build | `cmake --build --preset core` (`plugin` for the VST3 and the standalone program) |
| Test | `ctest --preset core` |
| Lint / format | None: the build treats warnings as errors |

Run the build and test commands before proposing a commit.

## Conventions

- Language: write everything in the project in English (documentation, code comments, identifiers, commit messages, process artifacts), whatever language the conversation uses.
- Default branch: `dev` (pull request target); `main` only holds releases
- Branch naming: `type/short-description`
- Commit messages: [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/)
- Versioning: the date and the time of the commit in UTC, never typed (`CONTRIBUTING.md`, "Versions"). Record user-facing changes in `CHANGELOG.md`, without a version.

## Working with issues and pull requests

The forms in `.github/ISSUE_TEMPLATE/` and `.github/PULL_REQUEST_TEMPLATE.md` define
the information the project needs. When a user asks you to open an issue or a PR:

1. Pick the matching form (bug, feature, documentation, PR).
2. Fill in what you can from the conversation and the code (diff, logs, commands run).
3. **Ask the user** for every required field you cannot answer from facts — for example
   expected vs. actual behavior, reproduction steps, motivation, or how the change was
   tested. Do not fabricate answers.
4. Keep the section headings of the template in the final text.

## Security

Never commit secrets. Report vulnerabilities as described in `SECURITY.md`, never in a
public issue.


