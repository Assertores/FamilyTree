---
name: log-session
description: Writes the work log entry for the current design or implementation session of a work package into the implementer's notes and updates the state of the work package. Use at the end of such a session, or when the user asks to log the session or the work done.
argument-hint: "[work package, optional]"
---

# Log Session

## 1. Gather

1. Read `docs/workspace/implementers_notes.md`.
2. Find the work package of this session: from the arguments, from the conversation, or from the changed files. If it stays unclear, ask.
3. Look at what changed in this session: the conversation, and `git status` and `git diff` (including staged changes).
4. Run the tests of the work package, as listed in its row of the Work Packages table, and note which pass.

## 2. Write the entry

Append one entry at the end of the Work Log, in the form of the template there and with what the hint of the Work Log asks for, dated today, from what step 1 gathered. For a design session, **Implemented** names the ADRs, requirements and tests it produced.

## 3. Update the state

In the Work Packages table, set the package's state:

- `Done` if all of its tests pass, apart from tests the user deliberately deferred.
- Otherwise `In Progress` after an implementation session. A design session leaves the state as it is.

## 4. Point out follow-ups

If the session found something that belongs in the documentation (a wrong requirement, a missing scenario, a design change, new technical debt), list it for the user and suggest the matching record, e.g. a new TDR with `/new-record`. Do not create it without asking. Questions that came up and stayed unanswered go under Open in `docs/open_questions.md`; list them too.

Also check whether the session changed something that `docs/architecture.md`, `docs/conventions.md`, `docs/user_interface.md` or `docs/glossary.md` describes, e.g. a new component, a new naming rule, a window built differently from its wireframe, or a new term. If so, suggest the edit, and make it only once the user agrees.
