---
name: check-docs
description: Checks the documentation in docs/ for broken links, links to replaced records, records missing from their README, leftover placeholders, mismatched IDs, broken HTML comments, terms missing from the glossary, concluded spikes whose results were not carried over, and workspace notes that contradict the records. Use when the user asks to check, lint, validate or clean up the documentation.
argument-hint: "[README topic, optional]"
---

# Check Docs

Find what slowly breaks as the documentation grows. Only report; change nothing unless the user asks for fixes afterwards.

Read every Markdown file in `docs/`. Links and placeholders inside HTML comments and code blocks are templates, not content: ignore them, except for the comment check below. Templates (`*_template.md`) are only checked for broken comments. If arguments name a README topic, only check the records listed under it and the documents they link to.

## 1. Structure

| Check | Severity |
| ---: | :--- |
| A relative link points to a file that does not exist, or to a heading that does not exist in that file | Error |
| A `-->` inside what is meant to be an HTML comment (e.g. a Mermaid arrow in a commented-out template) closes the comment early | Error |
| The `ID` in a record's header does not match its file name, e.g. `REQ 0007` in `req_0007.md` | Error |
| A link points to a record whose `Replaced by` names a different record | Warning |
| A link between records that `CLAUDE.md` requires both ways, e.g. `Replaces` and `Replaced by`, is missing on one side | Error |
| A record (`<prefix>_<number>.md`) is not listed in its folder's README | Warning |
| Two questions in `docs/open_questions.md` have the same `OQ` ID | Error |
| An outline (`docs/workspace/outline_*`) exists, so a design is unfinished or its outline was left behind | Warning |
| A header field still holds a placeholder starting with `#`, e.g. `Author: #NAME` | Warning |

## 2. Content

- **Glossary:** terms that have a specific meaning in this project, are used in several documents, and are missing from `docs/glossary.md`. Also terms used with different meanings in different documents.
- **Requirement Statements:** definitions or links inside a `## Requirement Statement` section; these are not allowed.
- **States:** records whose state does not match its definition in their hint comment, or whose template marks a section "Must be filled in" that state while it is empty, e.g. a `Planned` FTR without Scenarios, a `Concluded` SPK without Consequences, or a `Planned` TDR that no work package names in its scope. While the Work Packages table in `docs/workspace/implementers_notes.md` holds packages, also FTRs that are `Proposed` with Scenarios and TDRs that are `Analyzed` with a Solution.
- **Features:** REQs that clearly constrain a feature but are missing from its Requirements table. FTRs that are `Planned` or later without any REQ in their Requirements table.
- **User interface:** windows in `docs/user_interface.md` without a scenario, messages without a scenario, windows missing from the Window Map or a Window Map naming a window without a subsection, and rules in it that the user can observe or that concern the data, without a scenario or REQ that tells them.
- **Workspace documents:** entries in `docs/workspace/handover.md` and `docs/workspace/implementers_notes.md` that contradict the records, e.g. a pitfall about behavior that a newer ADR changed. Name both places and suggest which one to update. The `## Work Log` of the implementer's notes is a history and is not checked. Also handover entries that only repeat what a record already says. Skip a document that holds no entries yet.
- **Spikes:** `Concluded` SPKs whose Consequences do not list each TDR and FTR under their `Raised by`. TDRs under the `Raised by` of a `Concluded` SPK without a Solution or a Justification. Open questions under the `Raised by` of a `Concluded` SPK that are still under Open.
- **Technical debt:** `Planned` TDRs whose work packages are all `Done`.
- **Open questions:** questions under Open in `docs/open_questions.md` that are already answered somewhere in the documentation, e.g. by a `Concluded` spike.

Only report what you are confident about. No findings is a good result.

## 3. Report

Group the findings by file, errors first. For each finding, say in one line what is wrong and what the fix would be. Ask whether to apply the fixes.
