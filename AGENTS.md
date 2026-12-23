# AGENTS.md

Guidance for AI coding agents working in this repository.
`CLAUDE.md` imports this file, so keep project instructions here.

## Project overview

- **Name:** SuperJX
- **Purpose:** VST3 and standalone editor/librarian for the Roland JX-10 with Vecoven 3.x ROM.
- **Stack:** C++ / JUCE
- **Status:** Experimental

## Commands

| Task | Command |
|---|---|
| Install | `TODO: install command` |
| Build | `TODO: build command` |
| Test | `TODO: test command` |
| Lint / format | `TODO: lint command` |

Run the test and lint commands before proposing a commit.

## Conventions

- Default branch: `dev` (pull request target); `main` only holds releases
- Branch naming: `type/short-description`
- Commit messages: [Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/)
- Versioning: [Semantic Versioning](https://semver.org/spec/v2.0.0.html) — record user-facing changes in `CHANGELOG.md` under `[Unreleased]`.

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
