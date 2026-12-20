# S059 — A version only when a release is closed

- **Status:** Confirmed (Armin with Daniel, in conversation on 2026-12-20, after the review
  `docs/reviews/059-versions-when-a-release-closes-spec.md` and its dispositions; implemented only
  after the planning has moved to GitHub issues for good) ·
  **Order:** 64 · **Size:** M · **Depends on:** S030, S032, S034, S035, S036, S037, S049, planning
  as GitHub issues (ADR 0016, planned; review (spec) O10) ·
  **Decision:** ADR 0010 (to be amended)
- **Basis:** Armin and Daniel plan the work in releases: a release bundles several stories and
  fixes that appear together (a trial of the planning as GitHub issues runs since 2026-12-20, with
  issues of the types Release, Theme, Story and Bug). Today every merge into main with a version
  label becomes a version of its own after its CI on main is green (S030, S035), and "Packaging"
  publishes it at once (S034, S036, S037, S049): from v0.4.0 to v0.18.0 in about six weeks, each
  minor version exactly one feature pull request. A release with several features cannot be
  made that way. ADR 0010 names the case under "Reconsider if": versions that come from something
  other than merges.

## Story

As maintainers who plan in releases, we want a version to be made when we close a release, not
on every merge into main, so that one release bundles several stories and fixes and users get one
update for it.

## Decisions (Armin with Daniel, 2026-12-20)

1. **The labels stay.** Every pull request into main keeps exactly one of `version:major`,
   `version:minor`, `version:patch`, `version:none` and `version:doc`, with the meaning and the
   check of ADR 0010. A merge alone makes no version and no tag.
2. **Builds in between** carry the distance to the last version, as `git describe` gives it today:
   `0.18.1+5.gabc1234`.
3. **Closing a release makes the version.** Closing an issue of the type Release as completed
   ("Close as completed") starts a workflow. It computes the next version from the highest label
   merged since the last version tag: only patches raise the patch number, at least one minor
   raises the minor number, and so on. It tags the newest commit of main whose CI run on main is
   green: merges after it that change only documentation start no CI run on main (S042) and are
   passed over, as they change nothing that is built; if the newest commit with a CI run has a red
   or running one, the release is refused (review (spec) O3). It then starts
   "Packaging" for the tagged commit through its manual trigger (`workflow_dispatch`), which builds
   and publishes the packages as today (GitHub release with the Windows installer, the macOS disk
   image, the Debian package and `SHA256SUMS`; the AUR package), and names the release issue after
   the version. A tag pushed with `GITHUB_TOKEN` starts no workflow, `workflow_dispatch` is the
   exception; "Packaging" stays a workflow of its own that can be run again alone, and only this
   start publishes (review (spec) O2).
4. **Only maintainers.** Only someone with write access to the repository releases this way; a
   release issue closed as "not planned" starts nothing.
   Closing is the deliberate step, with no further confirmation: a release issue is closed only
   with "Close issue", the project workflow "Auto-close issue" (which closes an issue when the
   project's own field Status becomes Done) stays off, and pull requests never name a release
   issue with a closing keyword such as "Closes" (review (spec) O7).
   The workflow takes from the event only the issue's number, type, reason for closing and the
   person who closed it, each through `env`; it never reads the issue's title or text, and builds
   the new title from the computed version (review (spec) O8).
5. **The version lists what it holds.** A version holds everything merged into main since the last
   version tag, whatever release it was planned for; stories of the release that are not merged yet
   are moved to the next release before it is closed. The GitHub release and a comment on the
   release issue list the pull requests since the last tag, each with its title and label, so that
   the content can be read where people look, also where it differs from the plan (review (spec)
   O1).
6. **Test packages for every merge.** After every green CI on main, "Packaging" still builds the
   packages for that commit, with the version of the build (`0.18.1+5.gabc1234`), but only as
   artifacts of its run: no GitHub release, no tag, no AUR update. Stories are accepted on these
   packages before their release, as they were on the packages of every version until now. How
   long the artifacts are kept, and how the Windows installer replaces an earlier test package of
   the same numeric version, is settled with the implementation (review (spec) O4).

## Acceptance scenarios

**Scenario: a merge makes no version**
- Given a pull request labelled `version:minor` is merged into main
- When the CI on the merge commit is green
- Then no version tag is set and "Packaging" does not publish
- And "Packaging" builds the Windows installer, the macOS disk image and the Debian package of
  that commit as artifacts of its run, and they report the last version plus the distance, such
  as `0.18.1+1.g1234abc`

**Scenario: closing a release makes a minor version**
- Given since `v0.18.1` pull requests labelled `version:minor`, `version:patch` and `version:none`
  were merged
- When a maintainer closes the release issue "next release" as completed, and the CI on the
  current commit of main is green
- Then that commit gets the tag `v0.19.0`, "Packaging" publishes 0.19.0, and the release issue is
  named "0.19.0"
- And the GitHub release 0.19.0 and a comment on the release issue list the three pull requests,
  each with its title and label

**Scenario: only fixes make a patch version**
- Given since `v0.18.1` only pull requests labelled `version:patch` and `version:doc` were merged
- When the release issue is closed as completed
- Then the tag is `v0.18.2`

**Scenario: nothing to release**
- Given since the last version tag only pull requests labelled `version:none` or `version:doc`
  were merged
- When the release issue is closed as completed
- Then no tag is set, nothing is published, and the issue is opened again with a comment that says
  why, so that a closed release issue always stands for a published version (review (spec) O5)

**Scenario: documentation merged after the last green CI**
- Given the CI on main was green for merge x, and after it only a pull request labelled
  `version:doc` was merged, which started no CI run on main
- When the release issue is closed as completed
- Then x gets the tag, and the documentation merge comes with the next version

**Scenario: a merge without exactly one version label**
- Given a pull request merged since the last version tag has no version label any more, or two
- When the release issue is closed as completed
- Then no tag is set, nothing is published, and the issue is opened again with a comment that
  names the pull request; after its label is set right, closing the issue again releases (as the
  tag job stops at such a merge today, ADR 0010; review (spec) O6)

**Scenario: a red CI on main**
- Given the newest commit of main that has a CI run on main has a red or a running one
- When the release issue is closed as completed
- Then no tag is set, the issue is opened again with a comment that names the CI run, and closing
  it again after a green CI releases

**Scenario: no release by others**
- Given a release issue is closed as "not planned", or by someone without write access
- Then no tag is set and nothing is published

## What this replaces (review (spec) O9)

- **S030 and ADR 0010, Mechanics:** the tag job that tags every merge on its own, and its cases in
  `tests/version` (mode `plan`).
- **S035:** decision 1 ("Version" as the last job of the CI on main), decision 2 (a red CI holds
  the tag back, the next green run catches up), decision 4 ("Packaging" publishes after every
  green CI on main; now it only builds test packages there, decision 6 above) and decision 7 with
  its lints in `tests/workflows/s035_wiring_cases.cmake`.
- **S034 and S036, decision 1 each:** publishing after every new version; the releases of S037
  and S049 follow the same plan.
- **Unchanged:** S035 decisions 3, 5 and 6 (CI runs on main are never cancelled, the AUR does not
  decide the colour of the CI, the hand-over of the files), and S034 and S036 decision 2 each (what
  is missing is caught up, compared with the AUR and with the releases).

## Theming

No visible element; nothing to theme.

## Not in this story

Release branches or a fix release that leaves out what is already on main; a changelog; checking
that every story under the release is done.

## To do with the implementation

- Dated amendment to ADR 0010: Decision › Mechanics, the amendment of S035, Consequences.
- `version.yml` and `packaging.yml`; the rule "highest level since the last tag" in
  `scripts/version` with `cmake -P` cases in `tests/version`; lints in `tests/workflows` that show
  the trigger and the conditions, and that the workflow uses no issue title or text; README
  "Versions" and `CLAUDE.md`.
- The workflow reacts only to issues of its own repository: it needs the releases as issues in
  Koto-Factory/hitokoto (planned as ADR 0016), so it cannot be tried in the trial repository.
