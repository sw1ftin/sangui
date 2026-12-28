#!/usr/bin/env bash
# Produce stable build metadata. The marker is informational, not authentication.
set -euo pipefail
if [[ $# != 2 ]]; then
    echo "Usage: $0 CHECKOUT vX.Y.Z" >&2
    exit 2
fi
repo=$1
tag=$2
[[ $tag =~ ^v(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})\.(0|[1-9][0-9]{0,8})$ ]] || { echo 'Expected vX.Y.Z' >&2; exit 2; }
commit=$(git -C "$repo" rev-parse --verify HEAD)
tagged=$(git -C "$repo" rev-parse --verify --quiet "refs/tags/$tag^{commit}" || true)
dirty=$(git -C "$repo" status --porcelain --untracked-files=normal)
version=
origin=build-check
official=0

if [[ ${GITHUB_ACTIONS:-} == true ]]; then
    # A branch/manual build never claims that its artifact label is the
    # installed version, even if the checkout happens to match a local tag.
    if [[ ${GITHUB_EVENT_NAME:-} == push && ${GITHUB_REF:-} == refs/tags/* &&
          ${GITHUB_REPOSITORY:-} == sw1ftin/sangui ]]; then
        [[ $GITHUB_REF == "refs/tags/$tag" && $tagged == "$commit" && -z $dirty ]] ||
            { echo 'Official release requires the clean exact tagged checkout' >&2; exit 1; }
        [[ ${GITHUB_SHA:-} =~ ^[0-9a-f]{40}$ ]] &&
            [[ $(git -C "$repo" rev-parse --verify --quiet "$GITHUB_SHA^{commit}") == "$commit" ]] &&
            git -C "$repo" merge-base --is-ancestor HEAD origin/main ||
            { echo 'Official release requires matching event SHA and main ancestry' >&2; exit 1; }
        version=$tag
        origin=official-release
        official=1
    elif [[ -n ${SANGUI_AUTORELEASE_TAG:-} ]]; then
        # The approved main-only auto workflow builds with a local-only tag;
        # its separate publisher creates the remote tag only after all gates.
        [[ ${GITHUB_EVENT_NAME:-} == push && ${GITHUB_REF:-} == refs/heads/main &&
           ${GITHUB_REPOSITORY:-} == sw1ftin/sangui &&
           ${GITHUB_WORKFLOW_REF:-} == sw1ftin/sangui/.github/workflows/auto-release.yml@refs/heads/main &&
           $SANGUI_AUTORELEASE_TAG == "$tag" && $tag == v0.* &&
           ${GITHUB_SHA:-} == "$commit" && $tagged == "$commit" && -z $dirty ]] &&
            git -C "$repo" merge-base --is-ancestor HEAD origin/main ||
            { echo 'Automatic release requires its trusted workflow and local exact tag' >&2; exit 1; }
        version=$tag
        origin=official-release
        official=1
    fi
elif [[ $tagged == "$commit" && -z $dirty ]]; then
    version=$tag
    origin=local-tag
fi
printf 'artifact_tag=%s\nversion=%s\ncommit=%s\norigin=%s\nofficial=%s\n' "$tag" "$version" "$commit" "$origin" "$official"
