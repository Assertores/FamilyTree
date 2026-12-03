---
name: foreman
description: Reads the whole documentation and the tests, then writes the implementer's notes (getting started, work packages, notes per package) that prepare the implementation of the source code. Use when the unit tests are written and consolidated, and the user wants to prepare or plan the implementation phase.
---

# Foreman

Prepare the implementation: everyone who later implements a part of the source code reads `docs/workspace/implementers_notes.md` first. Write it so that a session that knows nothing about the project can start working on one work package right away.

## 1. Read everything

- All of `docs/`: vision, architecture, conventions, user interface, glossary, open questions, and all records. Skip the templates and the `0000` examples.
- `docs/workspace/handover.md`: implementation order, pitfalls and testing notes from the documentation phase.
- All tests, and the source code if any exists.
- `docs/workspace/interface_draft.md`, if it still exists. If it does, tell the user that the interfaces were not consolidated yet and ask whether to continue.

## 2. Verify

- Build the project and run the tests. Note the exact commands that work.
- Run a single test, and note the command.
- The tests are expected to fail because the source code is missing. Note any test that fails for a different reason (setup errors, missing test data, broken test code) as a finding.

## 3. Write the implementer's notes

Fill every section of `docs/workspace/implementers_notes.md` with what its hint comment asks for. Keep the hint comments. Do not touch the Work Log. Beyond the hints:

- **Getting Started:** take the commands from step 2, only those that worked.
- **Work Packages:** every package starts as `Open`. Every FTR that has Scenarios, and every `Analyzed` TDR that has a Solution, goes into the scope of the packages that carry it out, and becomes `Planned`. List the FTRs left out because their Scenarios are missing in the report, marking those that carry a goal of the tier to be implemented first: that tier cannot be reached without them. Where the dependencies leave the order open, follow the implementation order from the handover.
- **Notes per Work Package:** take the pitfalls from the handover.

## 4. Report

Summarize the work packages in a few lines, and list the findings from step 2 and any contradictions or gaps found in the documentation while reading.
