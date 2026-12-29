# Release procedure

A push of an exact `vX.Y.Z` tag (at most nine digits per component) whose commit is already in `main` triggers the release workflow. Pre-1.0 tags are published as GitHub prereleases. The workflow never releases commits from a pull request or from manual dispatches. Changes to release tooling, tests or release notes on `main` automatically run a build-only check for v0.0.1. A manual run in Actions → Release → Run workflow (or `gh workflow run release.yml --ref main -f version=v0.0.1` with an authenticated maintainer account) also builds and uploads temporary test artifacts without publishing anything. GitHub ignores path filters on tag pushes.

The runner uses the immutable Blood v0.0.25 release archive and the SHA-256 digest published by GitHub. The complete Blood workspace policy suite runs in the VM with cached verdicts disabled. Both application binaries are built and smoke-tested with actual native headless rendering (including bundled wallpaper lookup), staged in a versioned archive and accompanied by `SHA256SUMS`. No privileged installation, configuration changes or real PAM authentication take place.

For a local equivalent, install the distribution's native build dependencies (including Clang 16+, LLD, PAM headers and Pillow), download the [official Blood release](https://github.com/anomalyco/blood/releases/tag/v0.0.25), and run the following from the checked-out Sangui repository:

```sh
printf '%s  %s\n' '0c5e90877eda2a174500dbe02f37b35b0c5e771a7e60919b3eb42cb517fd7e84' blood-0.0.25-linux-x86_64.tar.gz | sha256sum --check
mkdir -p /tmp/blood-0.0.25
tar -xzf blood-0.0.25-linux-x86_64.tar.gz -C /tmp/blood-0.0.25
bash scripts/build-release.sh v0.0.1 /tmp/blood-0.0.25 /tmp/sangui-release
(cd /tmp/sangui-release && sha256sum --check SHA256SUMS)
```

This produces artifacts only, without tagging or publishing. The archive name uses the explicit tag argument, not workspace-internal Blood package metadata. Inside the archive, `RELEASE-METADATA.txt` records the artifact label, checkout commit, known installed version (blank if unknown), origin and official flag. The compiler embeds the same version/official flag into the shell. Only a clean exact-tag checkout can carry its tag as a version; only the project's verified GitHub tag-push build or the gated automatic main-branch release workflow is marked official. Ordinary branch build-check and manually dispatched validation artifacts always have a blank installed version and official=0, even when building a tagged checkout. These markers describe the build, not a cryptographic signature or authorization to install updates. The archive's `usr/` tree is for manual staging and contains no PAM configuration, system service or privileged install script.

The archive includes the optional Python 3 standard-library user-local [installation helper](local-install.md) under `usr/lib/sangui/sangui-update-apply`. Official release builds embed the SHA-256 of those exact helper bytes in the shell; nonofficial builds leave that pin empty. The helper is never executed from the archive and is not required by the Sangui runtime.

## Automatic patch prereleases

After the automatic workflow has been reviewed and merged into `main`, an
ordinary push to the trusted project's `main` branch may publish the next
patch prerelease. It looks for a conventional `feat:` / `fix:` / `perf:` commit
(including scoped or breaking forms) that changes shipped code, assets or
installation/packaging functionality and still contributes a product file
change since the last release. Documentation, tests (including Blood `*_tests.blood` and fixture files
beside runtime sources), CI, chores and refactors alone do not release. The activation commit itself is the initial boundary, so it
does not publish historical changes or the workflow installation. If no
numeric tag/release exists, the next qualifying push starts at `v0.0.1`.

After a published `v0.MINOR.PATCH`, only PATCH increments automatically.
Larger versions (such as `v0.1.0`) remain manually chosen tags; the separate
tag-triggered Release workflow is unchanged. Automatic releases are always
prereleases and stop if a numeric major-version tag of 1 or higher exists.
Draft, unpublished, mismatched or off-main numeric tags pause allocation
rather than inventing or overwriting a version.

The plan checks the exact main commit and remote tag/release snapshot. All
Arch, Ubuntu and Fedora headless jobs and the native release build/test/archive
gate must succeed for that exact SHA. A local-only tag in the read-only build
job embeds the planned release identity; the write-token job performs no
source checkout or payload execution, checks the same-run archive checksum
and metadata, rechecks main and remote state, then creates the remote tag
without force and publishes the prerelease. The GitHub Actions token's tag
creation does not launch a second Release run. Rapid pushes are serialized:
an outdated run skips publication and the newest pending run can batch
unreleased qualifying changes. A push in the brief interval after the final
check may still get a subsequent patch; no force or deletion is used.

If the final upload fails after tag creation, the exact tag is retained and
future automatic runs pause at that reservation. Do not delete, move or
force-push it. Inspect the failed job and the same run's
`sangui-auto-release` artifact. For a maintainer-approved retry, download
that artifact and verify the checksum and the exact existing tag commit
before publishing the missing release (if a draft already exists, inspect
its assets and finish it explicitly rather than overwriting them):

```sh
# Substitute the existing tag, exact tested commit and failed run ID.
TAG=v0.0.N
COMMIT=EXPECTED_FULL_COMMIT_SHA
RUN_ID=FAILED_RUN_ID
gh run download "$RUN_ID" -R sw1ftin/sangui --name sangui-auto-release --dir verified-release
cd verified-release
test "$(gh api "repos/sw1ftin/sangui/commits/$TAG" --jq .sha)" = "$COMMIT"
sha256sum --check SHA256SUMS
tar -xOf "sangui-$TAG-linux-x86_64.tar.gz" "sangui-$TAG-linux-x86_64/RELEASE-METADATA.txt"
# Inspect the metadata: exact tag/commit, origin=official-release, official=1.
# Only if no release exists for this tag:
gh release create "$TAG" -R sw1ftin/sangui --verify-tag --prerelease --latest=false \
  --notes-file RELEASE-NOTES.md "sangui-$TAG-linux-x86_64.tar.gz" SHA256SUMS
```
