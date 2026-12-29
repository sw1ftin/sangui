# Updates

Settings → Tools & Services → Updates checks the public release list of
`sw1ftin/sangui` only when requested. It includes published v0 alpha/prerelease
tags with both the matching Linux x86_64 archive and SHA256SUMS. Version order
is numerical. Release API requests are time/size bounded and never run in the
render thread. The moving progress bar is indeterminate, not a byte percentage.

The installed version is the validated build tag embedded by release tooling;
unversioned source builds show "Unverified build". System paths and installations
identified by pacman are package/system managed and never self-update. Source
and other unverified locations show manual instructions. A failed/ambiguous
pacman ownership lookup does not enable local staging.

A release built by the official tagged CI, running at exactly
`~/.local/bin/sangui`, may explicitly download a newer release archive. The
download is HTTPS-only, bounded to 32 MiB/90 s, matched to a strict official
tag and filename, and verified against the official SHA256SUMS before writing
a mode-0600 file in a new private temporary directory. During download, the
old executable, assets and configuration are unchanged and no archive is
extracted or run.

An explicit **Install verified update** action appears only if the existing
managed-install receipt is valid and the local helper matches the SHA256
embedded in the running official build. The helper is copied into a sealed
memory file before invocation through /usr/bin/python3 -I, so modified or
symlinked helper files cannot be executed. Release commit metadata is
resolved independently from the pinned repository and checked against the
archive by the helper. Apply rechecks package ownership and receipt, then
publishes only the whitelisted existing managed files with rollback. It
does not install the optional locker or launch the new executable. Rollback
covers publication errors and catchable interruption; a hard system shutdown
is not a durable multi-file transaction, and subsequent receipt checks fail
closed if files differ from their recorded hashes.

The existing source installer and manually copied archive do not establish
that receipt. Their updates remain manual; downloading a verified archive
never changes the installation. After a successful explicit apply, the
existing process remains running. Settings offers **Restart Sangui** when the newly installed executable matches the verified archive SHA-256. The explicit action closes the current shell surfaces and replaces the same process using its verified executable descriptor; if it cannot proceed, Settings tells you to verify and restart manually. It does not reboot the computer. Restart is refused during active display rollback, input Apply/Undo, recording or plugin operations; retry after they finish. The held ELF descriptor is rechecked immediately before execution; it prevents pathname replacement, not arbitrary same-user modification of an inode after verification.
No silent sudo, shell commands or package-manager changes.

The changelog shows bounded plain-text notes and release dates, with an installed-version badge and continuous scrolling. The last successful public release metadata remains available offline; cached metadata cannot enable a download.

Native offline fixtures use inert bytes only:
```sh
cc tests/updates_test.c native/update_helper.c $(pkg-config --cflags --libs gio-2.0 json-c) -pthread -o updates-test
./updates-test
python3 tests/updates_visual.py ./sangui
```

The check requires `curl` at /usr/bin/curl. On Arch, the optional pacman
ownership query also requires /usr/bin/timeout; ambiguous or unavailable
ownership information fails closed.

For the combined release installer integration, compile the inert C fixture with
the current reviewed helper digest and official test tag, then run in a private
temporary HOME (never the installed shell):

```sh
digest=$(sha256sum scripts/local-release-install.py | cut -d' ' -f1)
cc -DSANGUI_BUILD_VERSION='"v0.0.1"' -DSANGUI_BUILD_OFFICIAL_RELEASE=1 \
  "-DSANGUI_UPDATE_HELPER_SHA256=\"$digest\"" tests/updates_apply_test.c native/update_helper.c \
  $(pkg-config --cflags --libs gio-2.0 json-c) -pthread -o updates-apply-test
python3 tests/updates_apply_integration.py ./updates-apply-test
```
