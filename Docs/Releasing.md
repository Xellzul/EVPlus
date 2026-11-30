# Versions, nightlies and releases

## Version numbers

Versions are `MAJOR.MINOR.PATCH`, for example `0.2.0`. They come from the git tags (`v0.2.0`).

In a nightly like `0.2.1-nightly.4+c349909`, `nightly.4` means 4 commits after the last `v*` tag. The part after
`+` is the commit, so a bug report says exactly what was built.

## Commit messages

Every commit message starts with a type:

```
type(scope): what changed
```

The scope is optional.

| Type | Use it for | In the changelog | Next version |
|------|------------|------------------|--------------|
| `feat` | something new a player or plug-in author can see | Features | minor (0.2.0 -> 0.3.0) |
| `fix` | a bug fix | Bug Fixes | patch (0.2.0 -> 0.2.1) |
| `perf` | faster, same behaviour | Performance | patch |
| `refactor` | code change, same behaviour | hidden | none |
| `docs` | documentation | hidden | none |
| `build`, `ci` | build files, GitHub Actions | hidden | none |
| `test`, `chore` | tests, housekeeping | hidden | none |
| `revert` | undoing a commit | hidden | none |

A `!` after the type marks a breaking change, for example a new pilot file format: `feat!: ...`.
Before 1.0 it raises the minor number. Breaking changes are always listed, even with a hidden type.

To keep a change out of the changelog, give it a hidden type (`refactor`, `chore`, ...).
Commits without a type are left out of the changelog and don't change the version.

Git's own `Revert "..."` message is rejected too; write `revert: ...` instead.

The check runs on your computer before the commit is made, once you turn it on:

```
git config core.hooksPath .githooks
```

GitHub Actions also checks pushed commits, but only warns.

With the check on, a merge commit (`Merge branch ...`) is rejected too: rebase instead, or commit the merge with
`--no-verify`.

## Releases

Release Please keeps a pull request open called `chore(main): release X.Y.Z`. After every push to `main` it
updates that pull request:

- the next version number, worked out from the commit types since the last release
- the new `CHANGELOG.md` section for that version

The pull request appears with the first `feat`, `fix` or `perf` commit after a release.

To release:

1. Open the release pull request. To change the wording, edit both the pull request's description (it becomes
   the GitHub release notes) and `CHANGELOG.md` in it. Then merge it before pushing anything else to `main`: a new
   push rebuilds the pull request and drops your edits.
2. Merge it with "Squash and merge".

To force a version:

```
git commit --allow-empty -m "chore: release 1.0.0" -m "Release-As: 1.0.0"
```

### By hand

Only when Release Please is broken.

1. Tag and push:
   ```
   git tag v0.2.0
   git push origin v0.2.0
   ```
   This builds the game and makes the GitHub release. The tag must be on `main`.
2. Close the open release pull request.
3. Commit the new version into `.release-please-manifest.json` (`{".": "0.2.0"}`) and add the version's section
   to `CHANGELOG.md` yourself, with the heading format below.

## The changelog

`CHANGELOG.md` has one section per version, newest first:

```
# Changelog

## [0.2.0](https://github.com/Xellzul/EVPlus/compare/v0.1.5...v0.2.0) (2026-12-01)

### Features

* **map:** show commodity prices on the galaxy map ([c349909](...))
```

Release Please adds the new section on top when the release pull request is merged. It doesn't change older
sections. Keep every section under a `## ` version heading like the one above, with nothing between the title and
the newest version.

One exception, once: the `## Unreleased` section holds the hand-written lines from before Release Please. The first
release's section lands below it. After that release, move those lines into it and delete the `## Unreleased`
heading (`docs: move unreleased lines into 0.2.0`).
