---
name: implement
description: Implements a work package from the implementer's notes, starting from the ADRs, requirements and tests that exist, until the package's tests pass. Use when the user wants to start or continue implementing a work package.
argument-hint: "[work package, optional]"
---

# Implement

The design of the package is assumed to be done: the ADRs, the requirements, the tests and the package's notes say what to build.

## 1. Pick the work package

1. Read `docs/workspace/implementers_notes.md`.
2. Take the work package from the arguments. Otherwise suggest the first package in the Work Packages table that is `In Progress`, or else the first that is `Open` and whose dependencies are `Done`, and ask the user to confirm.
3. Set its state to `In Progress`, and update the `State` of every FTR in its scope.

## 2. Read

- The package's row in the Work Packages table, its notes, and the General Notes.
- The Work Log entries of the packages it depends on, and earlier entries of this package.
- Every document in the package's scope, and the records under their `Extended by` and `Investigated in`; the architecture, the glossary, the conventions and the user interface.
- The package's tests, and the source code it builds on.
- Whether the package's tests already pass. If they all do, say so before anything else and ask whether the work was done by another package, then run `/log-session` for this package, naming that package in the entry, or whether tests or scope are missing, then suggest `/design-package`.
- Skipped tests, in this package and in packages that are `Done`, whose open question is listed under Answered in `docs/open_questions.md`: their question was answered, so they are part of this session's work. Ask the user whether to bring them back.

If the documents leave a really big gap, e.g. a main part of the package has no structure in any ADR, its tests contradict each other in many places, or an outline of one of its parts is still in `docs/workspace/`, which means its design was not finished, say so and suggest a `/design-package` session first. Continue only if the user prefers to.

## 3. Plan

Summarize in a few lines how the package will be implemented: the ADRs it follows, the modules and functions, the order, which tests should pass after each step, and which tests are deferred. Ask the user to confirm the plan.

## 4. Implement

- Follow `docs/conventions.md` and the ADRs, and build windows as `docs/user_interface.md` describes them.
- Work in small steps and run the package's tests after each one.
- Before finishing, run the whole test suite. If tests of other packages fail, point them out: either this package broke them, or a new requirement changed behavior they rely on. Either way, decide with the user how to resolve it.
- If a test turns out to be wrong, stop and point it out. Change it only once the user agrees, and fix the documentation first if that is where the error is.
- If a new uncertainty comes up, ask the user before guessing, one question at a time. Say that it is a gap in the design, and note it under Quirks in the Work Log entry.
- A decision the documents miss is recorded with `/new-record` once the user agrees. A missing requirement is closed, and a question that cannot be answered yet is deferred, as `.claude/skills/design-package/SKILL.md` describes under "Closing a gap in the requirements" and "Deferring a question".

## 5. Finish

When the package's tests pass, apart from the deferred ones, or the session has to end, run `/log-session`.

Then update the `State` of every FTR in the package's scope. For every FTR that became `Implemented`, suggest the update of the root `README.md` that shows users how to use it and what to do when one of its error scenarios happens to them, and make it once the user agrees.

For every `Planned` TDR in the package's scope whose work packages are all `Done`: check its Symptoms with the user, e.g. by running the example the Symptoms name. If they are gone, or taken over by another record as its hint comment allows, set it to `Resolved`, and add to its Solution what was done differently from the plan, if anything. If they remain, keep it `Planned` and point out what is left.
