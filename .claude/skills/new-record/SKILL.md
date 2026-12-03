---
name: new-record
description: Creates a new documentation record (REQ, ADR, FTR, DEP, TDR or SPK) from its template with the next free number, today's date and the author, and lists it in the folder's README. Can also create a record that replaces an existing one. Use when the user wants to add a new requirement, decision, feature, dependency, technical debt or spike record, or to change, revise or replace an existing REQ, ADR, DEP, FTR or SPK, or to add a decision on top of an existing ADR.
argument-hint: "<req|adr|ftr|dep|tdr|spk> <title> [replaces <IDs> | extends <IDs>] [content to draft]"
---

# New Record

## 1. Find the record type

If the type or the title is missing from the arguments, ask for it. The folder of each type is in the Records table of `CLAUDE.md`. The initial state is `Proposed` for an FTR or SPK, and `Identified` for a TDR; the other types have no state.

**Changing a record:** if the user wants to change a frozen record (e.g. "replaces REQ 0003", or "REQ 0003 needs to change"), compare the request with what the old record says, even when the user asked for a replacement, and suggest what the rules in `CLAUDE.md` call for:

- **It changes what the old record says:** a replacement.
- **It changes only part of it:** a split, in which one new record takes the unchanged part as it is and another takes the changed part.
- **It adds something without changing anything the old record says:** for an ADR an extension (e.g. "extends ADR 0004"), for other types a new record that links to the old one in its See Also section.
- **It holds more than one decision, requirement or feature:** one record for each.

Tell the user which case you see and why, and ask before going on. A record that is not frozen is edited directly instead. A split creates its records in one go, with consecutive numbers; ask for the titles if they are not given. A merge replaces several old records with one new record.

## 2. Create the file

1. **Number:** the highest number used for this record type plus one, four digits (`0000` is the example, so the first real record is `0001`). Look at the folder in the working tree and on every local and remote branch, so that records created on other branches are not numbered twice, e.g. for REQs:
    ```
    git for-each-ref --format='%(refname)' refs/heads refs/remotes | xargs -I{} git ls-tree --name-only {} docs/requirements/
    ```
2. **File:** copy `<prefix>_template.md` to `<prefix>_<number>.md`.
3. **Header:**
    - `ID`: e.g. `REQ 0007`. `State`: the initial state. `Author`: the output of `git config user.name`. `Created at` and `Last reviewed`: today.
    - The link lists start empty, except `Replaces`, which lists each old record of a replacement, e.g. `- "[REQ 0003](req_0003.md)"`, `Extends`, which lists each extended ADR, and `Raised by` of a SPK: one link per record or open question that made the spike necessary, e.g. `- "[TDR 0004](../issues/tdr_0004.md)"` or `- "[OQ 0003](../open_questions.md)"`; take them from the arguments or the conversation, otherwise ask.
    - `Scope` (DEP): ask whether it is Runtime or Development, unless the arguments make it clear.
    - A replacement takes `Scope` and `Raised by` from the old record.
4. **Title:** replace `<!-- TITLE --> TEMPLATE` with the title. For a replacement without a new title, use the old record's title.
5. **Body:**
    - New record: if the arguments contain content, draft the sections from it and leave the rest empty.
    - Replacement: start from the old records' content and apply the change the user described. In a split, each new record takes only the part of the old content it is responsible for, and together they must cover everything the old record said, unless the user dropped something on purpose. Explain the change in the Context section, if the record has one. Do not copy the old record's Discussions.
    - Extension: the body holds only the new decision. Name the extended ADR in the Context section, and do not repeat what it decides.
    - Never invent content the user did not give.

## 3. Update the linked records

Add the back link to the new record to each record it links to: to the `Replaced by` list of each replaced record, to the `Extended by` list of each extended ADR, and to the `Investigated in` list of each TDR and FTR under a spike's `Raised by`, e.g. `- "[SPK 0012](../spikes/spk_0012.md)"`; for a replaced spike, replace the link to the old spike there instead. Remove placeholders and links to the record itself from these lists first. Change nothing else in a replaced or extended record.

## 4. Update the README

Add `- [<ID>](<file>) <title>` to the folder's `README.md`:

- Under the matching `## <topic>` heading. If no topic fits, ask the user whether to create a new topic or which one to use. A replacement goes under the old record's topic, an extension under the topic of the ADR it extends.
- For dependencies, under `## Runtime` or `## Development` according to the scope.
- Replacement: append ` (replaced by [<new ID>](<new file>))` to each old record's README entry, listing all new records separated by commas. If the entry already has such a note, extend it instead of adding a second one.

## 5. Add a feature to the work packages (FTR only)

Skip this step if the Work Packages table in `docs/workspace/implementers_notes.md` is still empty, or if the feature has no Scenarios yet, e.g. while it is unclear how it will behave or whether it can be built; once its Scenarios are written, offer to run this step.

1. Suggest which work packages implement the feature, based on its Scenarios and its Requirements table, as the Workflow in `CLAUDE.md` describes, and ask the user to confirm. The tests a package gets for the feature are the tests of the REQs in its Requirements table; its end-to-end tests come once it is `Implemented`.
2. Add a link to the FTR to the scope of each confirmed package, and the work it needs to the package's notes. For a replacement, replace the links to the old FTR instead.
3. Set the FTR's `State` by the work packages that implement it.

## 6. Report

Name the created file and the README entry in one or two lines. For a replacement, also list the other documents that link to the old record (e.g. FTRs listing a replaced REQ), and for a replaced FTR the tests that reference its scenarios, and ask whether to point them to the new record. For a replaced ADR, also list the ADRs under its `Extended by`: ask whether each of them now extends the new ADR, or has to change too.

Then point out what else the new record may affect, and suggest the changes; make them only once the user agrees:

- ADR or DEP: whether `docs/architecture.md` or `docs/conventions.md` describes something the record changes.
- SPK: it stays `Proposed` until the user starts it; once the Outcome is decided, close it with `/conclude-spike <ID>`.
- REQ: the wording is often refined with the user first. Only once the user says the requirement is settled, suggest checking it against the other requirements with `/check-requirements <ID>` and writing its tests with `/requirements-to-tests <ID>`, unless `/design-package` or `/implement` already does both.
- FTR: if its Requirements table names no REQ, ask whether REQs are missing, and propose some from its User Story and Scenarios, e.g. the rules a scenario implies. Each one is created with `/new-record` once the user agrees. A feature that no REQ constrains has nothing its work package can test before its end-to-end tests exist. If its Scenarios take place in windows of `docs/user_interface.md`, add them to the line of scenarios of those windows.
- Any record: terms it uses with a specific meaning that are missing from `docs/glossary.md`.
