# S059 — A version only when a release is closed

- **Status:** Confirmed (Armin with Daniel, in conversation on 2026-12-20; implemented only after
  the planning has moved to GitHub issues for good; review (spec) before the implementation) ·
  **Order:** 64 · **Size:** M · **Depends on:** S030, S032, S034, S035, S036, S037, S049 ·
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
   raises the minor number, and so on. It tags the commit of main at that moment, builds and
   publishes the packages as today (GitHub release with the Windows installer, the macOS disk
   image, the Debian package and `SHA256SUMS`; the AUR package) and names the release issue after
   the version.
4. **Only maintainers.** Only someone with write access to the repository releases this way; a
   release issue closed as "not planned" starts nothing.

## Acceptance scenarios

**Scenario: a merge makes no version**
- Given a pull request labelled `version:minor` is merged into main
- When the CI on the merge commit is green
- Then no version tag is set and "Packaging" does not publish
- And a build of that commit reports the last version plus the distance, such as
  `0.18.1+1.g1234abc`

**Scenario: closing a release makes a minor version**
- Given since `v0.18.1` pull requests labelled `version:minor`, `version:patch` and `version:none`
  were merged
- When a maintainer closes the release issue "next release" as completed, and the CI on the
  current commit of main is green
- Then that commit gets the tag `v0.19.0`, "Packaging" publishes 0.19.0, and the release issue is
  named "0.19.0"

**Scenario: only fixes make a patch version**
- Given since `v0.18.1` only pull requests labelled `version:patch` and `version:doc` were merged
- When the release issue is closed as completed
- Then the tag is `v0.18.2`

**Scenario: nothing to release**
- Given since the last version tag only pull requests labelled `version:none` or `version:doc`
  were merged
- When the release issue is closed as completed
- Then no tag is set, nothing is published, and a comment on the issue says why

**Scenario: a red CI on main**
- Given the CI on the current commit of main is red or still running
- When the release issue is closed as completed
- Then no tag is set, the issue is opened again with a comment that names the CI run, and closing
  it again after a green CI releases

**Scenario: no release by others**
- Given a release issue is closed as "not planned", or by someone without write access
- Then no tag is set and nothing is published

## Theming

No visible element; nothing to theme.

## Not in this story

Release branches or a fix release that leaves out what is already on main; a changelog; checking
that every story under the release is done.

## To do with the implementation

- Dated amendment to ADR 0010: Decision › Mechanics, the amendment of S035, Consequences.
- `version.yml` and `packaging.yml`; the rule "highest level since the last tag" in
  `scripts/version` with `cmake -P` cases in `tests/version`; lints in `tests/workflows` that show
  the trigger and the conditions; README "Versions" and `CLAUDE.md`.
- The workflow reacts only to issues of its own repository: it needs the releases as issues in
  Koto-Factory/hitokoto (planned as ADR 0016), so it cannot be tried in the trial repository.
