#!/bin/sh
# build.yml: when this run's commit is exactly a released version (a re-run of the run that made the release,
# or the workflow run by hand on it), the run builds that release instead of a nightly. Sets RELEASE_TAG.
tag=$(git describe --tags --exact-match --match 'v[0-9]*' --exclude 'v*-*' HEAD 2>/dev/null) || exit 0
if gh release view "$tag" > /dev/null 2>&1; then
    echo "this commit is release $tag"
    echo "RELEASE_TAG=$tag" >> "$GITHUB_ENV"
fi
