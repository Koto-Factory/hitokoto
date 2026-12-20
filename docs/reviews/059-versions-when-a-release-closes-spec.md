---
mode: spec
spec: docs/stories/059-versions-when-a-release-closes.md
reviewer: Advocatus Diaboli (Claude, in the session that drafted the story; not an independent
  subagent)
date: 2026-12-20
objections:
  - id: O1
    category: premise
    severity: major
    title: The release issue plans one set of stories, but the version ships whatever is on main
    disposition: pending
    disposition_rationale: null
  - id: O2
    category: design
    severity: major
    title: A tag pushed by the workflow starts no workflow, so "Packaging as today" has no trigger
    disposition: pending
    disposition_rationale: null
  - id: O3
    category: failure
    severity: major
    title: After a documentation merge the newest commit of main has no CI run to be green
    disposition: pending
    disposition_rationale: null
  - id: O4
    category: operational
    severity: major
    title: Stories are accepted on the packages of every version, which now come only per release
    disposition: pending
    disposition_rationale: null
  - id: O5
    category: failure
    severity: minor
    title: A release closed with nothing to release stays closed without a version
    disposition: pending
    disposition_rationale: null
  - id: O6
    category: failure
    severity: minor
    title: A merge without exactly one version label since the last tag is not handled
    disposition: pending
    disposition_rationale: null
  - id: O7
    category: failure
    severity: minor
    title: One click publishes a version that can be neither moved nor withdrawn
    disposition: pending
    disposition_rationale: null
  - id: O8
    category: threat
    severity: minor
    title: The issue's own text reaches a workflow that may push tags
    disposition: pending
    disposition_rationale: null
  - id: O9
    category: operational
    severity: minor
    title: The story does not name the behaviour and checks of S030, S034 and S035 that it replaces
    disposition: pending
    disposition_rationale: null
  - id: O10
    category: operational
    severity: minor
    title: The move of the planning to GitHub issues is a precondition but not in "Depends on"
    disposition: pending
    disposition_rationale: null
---

# Review (spec) of S059 — A version only when a release is closed

## O1 - premise - major

The story's basis is planning in releases: "a release bundles several stories and fixes that appear
together". Decision 3 tags "the commit of main at that moment" and names the release issue after the
version. What the version holds is everything merged since the last tag, not the stories under the
release issue: a story planned for a later release but already merged ships now, and a story of this
release that is not merged yet does not. "Not in this story" leaves out release branches and the
check that every story of the release is done. Naming the issue "0.19.0" then claims a match between
plan and content that nothing ensures, and the changelog people will read off the issue is wrong
exactly in these cases.

## O2 - design - major

Decision 3 says the workflow "builds and publishes the packages as today". Today "Packaging" starts
by `workflow_run` after a successful "CI" on a push to main (`.github/workflows/packaging.yml`,
lines 33–36; S035 decision 4), not after a tag. ADR 0010, Mechanics, last bullet: a push with
`GITHUB_TOKEN` "starts no other workflow", so a tag set by the new workflow cannot start "Packaging"
through a tag trigger either. The story leaves open whether packaging runs inside the release
workflow, by `workflow_call` or by `workflow_dispatch`, and with that which commit the package jobs
check out: the one thing `packaging.yml` takes care to get right today (its header, "One
workflow_run step only").

## O3 - failure - major

Scenario "a red CI on main" refuses a release while the CI on the current commit of main is red or
still running. Since S042 a push to main that changes only files under `docs/` starts no CI run at
all (`ci.yml`, push paths `!docs/**`; ADR 0010, amendment S042). If the newest commit of main is
such a merge, there is no CI run on it to be green, and every close of the release issue is refused
until some other merge lands. Documentation merges are common right before a release (story status
changes, notes), so this would be the usual case, not a corner case.

## O4 - operational - major

Armin accepts stories on the published packages: S040 was "accepted by Armin on 2026-11-27 on
v0.12.0, Linux and Windows" (story S040, status line). `docs/stories/unrefined.md`, "Packages and
installers for every version", records why packages per version were wanted in the first place:
"every update means building locally, copying the exe and running `windeployqt` by hand". With this
story a merged story gets a package only when its release is closed. Either the stories wait "In
review" until the release (the 12 there today show how long that can be), or Armin builds by hand
again. The story names bundling as the gain and says nothing about how a story is accepted before
its release, for example from the CI's build artifacts or a pre-release.

## O5 - failure - minor

Scenario "nothing to release": no tag, a comment on the issue, but the issue stays closed as
completed. In the planning a closed release then shows as done and its stories as released, without
any version. Scenario "a red CI on main" opens the issue again in the same kind of case; "nothing to
release" does not.

## O6 - failure - minor

Decision 3 computes the version from "the highest label merged since the last version tag". Today
the tag job stops at the first merge without exactly one version label and tags nothing after it
(ADR 0010, Mechanics; `scripts/version/NextVersion.cmake`, mode `plan`). The story does not say what
a release does when one of the merges since the last tag has no label or two: refuse, skip the
merge, or take the others.

## O7 - failure - minor

Closing an issue is a single click in the issue or in the project ("Close issue", default "Close as
completed"); the trial showed how easily a board changes a value without intent (S021's Stage
changed while setting up a view, 2026-12-20). The result cannot be taken back: a version tag is
never moved (ADR 0010, Consequences), and the GitHub releases are immutable (`packaging.yml`,
header, S037: "A release with immutable assets takes no asset later"). The story has no confirmation
step, no dry run and no way to stop between the click and the publish.

## O8 - threat - minor

The new workflow runs on an issue event in a public repository and needs `contents: write` to push
the tag and `issues: write` to rename and comment. The issue's title and body are written by people;
interpolated into a `run:` script with `${{ }}`, they run as shell code. `version.yml` passes event
data only through `env` (the labels in "Check the version label"), but the story's decisions do not
require that for the issue fields, nor that the workflow reads nothing from the issue but its
number, type and state.

## O9 - operational - minor

The story replaces behaviour that other stories fixed and checks: the tag as the last job of the CI
on main (S035 decision 1 and its lints in `tests/workflows/s035_wiring_cases.cmake`), "Packaging"
after every green CI on main (S034 decision 1, S035 decision 4), the tag job's plan per merge (S030,
`tests/version`). "To do with the implementation" lists the files to change but not which scenarios
of S030, S034 and S035 stop holding and which of their tests go or change. Without that list, a lint
that keeps the old wiring is found only when it turns red.

## O10 - operational - minor

The status line says the story is "implemented only after the planning has moved to GitHub issues
for good", and "To do" says the workflow needs the releases as issues in Koto-Factory/hitokoto.
"Depends on" lists S030 to S049 but not this move, because no story or ADR exists for it yet (ADR
0016 is planned). A reader who picks the next story from the backlog by its order and "Depends on"
sees nothing that holds S059 back.

## Explicitly not objecting to

- Keeping the labels and their check: they keep the size of each change visible where it is
  reviewed, and the release only adds them up.
- Builds between releases carrying `X.Y.Z+N.gHASH`: `git describe` already gives that today, and
  only tagged builds are distributed (ADR 0010, Consequences).
- An amendment to ADR 0010 instead of a new ADR: the decision for labels and CI tags stays, and
  "Reconsider if" names this case.
- Closing as "not planned" starting nothing: it gives a way to drop a planned release.
- Naming the release issue after the version once it is made, as such; O1 objects only to what the
  name claims about the content.
