---
name: milestone
description: "Concludes a tier of the vision (Must Have, Should Have or Could Have): checks its goals and success criteria, cleans up the documentation and the root README, marks the finished features and technical debt in their READMEs, collects what is unfinished, asks the user what only they know, and overwrites docs/workspace/status.md with where the project stands and where to continue. Use when the user has finished the MVP or another tier, wants to shelve or pause the project, or wants to know whether a tier is done."
argument-hint: "[tier, optional]"
---

# Milestone

## 1. Find the tier

Take the tier from the arguments. Otherwise suggest the lowest tier in `docs/vision.md` whose goals are not all met in the current `docs/workspace/status.md`, and ask the user to confirm.

## 2. Check the tier

1. Read the goals of the tier and the success criteria that belong to them in `docs/vision.md`.
2. For each goal, find the FTRs and REQs that carry it, and their states.
3. Run the whole test suite with the commands from Getting Started in `docs/workspace/implementers_notes.md`. Note how many tests pass, fail and are skipped, and the open question each skipped test waits for.
4. Check each success criterion: from the tests and the states where they show it, otherwise ask the user how it was measured. For a criterion that was measured, but by no test, suggest a REQ with a test for it in the report, e.g. a time limit as a REQ with a test that measures it. A criterion is `Unclear` when nothing shows it either way.

Present the verdict per goal and criterion: `Yes`, `No` or `Unclear`, with what shows it. If anything is `No` or `Unclear`, ask whether to go on: the status is then written with the tier not reached.

## 3. Clean up

1. Run `/check-docs` and settle its findings with the user.
2. List what should not outlive a tier, and ask what to do with each; delete nothing without asking:
    - outlines in `docs/workspace/` and `docs/workspace/interface_draft.md`;
    - spikes that are `Proposed` or `In Progress`;
    - work packages that are `In Progress`;
    - entries in `docs/workspace/handover.md` and `docs/workspace/implementers_notes.md` that the records have caught up with.
3. Compare the root `README.md` with its hint comments, the FTRs, the non-goals of the vision and the TDRs, and suggest the changes.

## 4. Mark what is finished

In `docs/features/README.md` and `docs/issues/README.md`, append a note to the entry of each record that reached a final state and has no such note yet:

- an FTR that is `Done`, or a TDR that is `Resolved`: the tier, e.g. `(MVP)`, or for a TDR `(resolved in MVP)`;
- an FTR or TDR that is `Rejected`: `(rejected)`.

The notes record what the tier delivered, and stay when the state changes later.

## 5. Collect what is unfinished

- Work packages that are `Open` or `In Progress`. Run the tests of the `Open` ones, and mark each one whose tests all pass already: it may be done as a side effect of another package, or its tests may be missing.
- FTRs, TDRs and SPKs that are not `Done`, `Resolved`, `Rejected`, `Concluded` or `Abandoned`.
- Open questions in `docs/open_questions.md`, and the skipped tests that wait for them.
- Goals of the next tier that no FTR or REQ carries yet.

## 6. Ask the user

Ask what only the user knows, **one question at a time**, with a suggested answer where the collected state allows one:

1. What it takes to set up the project that Getting Started does not say, e.g. local tools, credentials, test data.
2. Approaches that were tried and dropped without a spike recording it.
3. Work that was left unfinished outside the records.
4. What comes next and why, starting from the unfinished work of step 5.

## 7. Write the status

Overwrite every section of `docs/workspace/status.md` with what its hint comment asks for, taken from steps 2 to 6. Keep the hint comments. Link to records and work packages instead of repeating them. If a section has nothing to say, write "none". If something from steps 2 to 6 fits no section, point it out in the report.

## 8. Report

Give the verdict in one or two lines. Then point out what the session found that belongs in a record or a workspace document instead of the status, and suggest it, e.g. a dropped approach as an `Abandoned` SPK, a missing setup step in Getting Started, or work packages for the next tier with `/foreman` if it has none. Make these changes only once the user agrees.
