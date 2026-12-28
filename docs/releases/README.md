# Release procedure

A push of an exact `vX.Y.Z` tag whose commit is already in `main` triggers the release workflow. Pre-1.0 tags are published as GitHub prereleases. The workflow never releases commits from a pull request or from manual dispatches. Changes to release tooling, tests or release notes on `main` automatically run a build-only check for v0.0.1. A manual run in Actions → Release → Run workflow (or `gh workflow run release.yml --ref main -f version=v0.0.1` with an authenticated maintainer account) also builds and uploads temporary test artifacts without publishing anything. GitHub ignores path filters on tag pushes.

The runner uses the immutable Blood v0.0.25 release archive and the SHA-256 digest published by GitHub. The complete Blood workspace policy suite runs in the VM with cached verdicts disabled. Both application binaries are built and smoke-tested with actual native headless rendering (including bundled wallpaper lookup), staged in a versioned archive and accompanied by `SHA256SUMS`. No privileged installation, configuration changes or real PAM authentication take place.

For a local equivalent, install the distribution's native build dependencies (including Clang 16+, LLD, PAM headers and Pillow), download the [official Blood release](https://github.com/anomalyco/blood/releases/tag/v0.0.25), and run the following from the checked-out Sangui repository:

```sh
printf '%s  %s\n' '0c5e90877eda2a174500dbe02f37b35b0c5e771a7e60919b3eb42cb517fd7e84' blood-0.0.25-linux-x86_64.tar.gz | sha256sum --check
mkdir -p /tmp/blood-0.0.25
tar -xzf blood-0.0.25-linux-x86_64.tar.gz -C /tmp/blood-0.0.25
bash scripts/build-release.sh v0.0.1 /tmp/blood-0.0.25 /tmp/sangui-release
(cd /tmp/sangui-release && sha256sum --check SHA256SUMS)
```

This produces artifacts only, without tagging or publishing. The archive name uses the explicit tag argument, not workspace-internal Blood package metadata. Inside the archive, `RELEASE-METADATA.txt` records the artifact label, checkout commit, known installed version (blank if unknown), origin and official flag. The compiler embeds the same version/official flag into the shell. Only a clean exact-tag checkout can carry its tag as a version; only the project's verified GitHub tag-push build is marked official. Branch and manual validation artifacts always have a blank installed version and official=0, even when building a tagged checkout. These markers describe the build, not a cryptographic signature or authorization to install updates. The archive's `usr/` tree is for manual staging and contains no PAM configuration, system service or privileged install script.
