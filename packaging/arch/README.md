# AUR packaging

Package name: `sangui`, version taken from a verified GitHub release tag, with
`pkgrel=1` for each new upstream version. The recipe builds from tag source. `sangui-git` would be a separate
rolling development package; it is not needed for this release. The compiled
release tarball is not the source of this package. The package embeds its
validated tag version for Settings, but always identifies itself as
nonofficial/package-managed: updates remain the package manager’s responsibility,
and the user-local update helper is neither installed nor trusted by this build.

The AUR listed `blood-lang` **0.0.30-2** (anomalyco Blood) on 2027-01-02; recheck the listing before using it. Install
that build dependency first if makepkg cannot resolve it automatically. The
similarly named `blood-bin` is an unrelated shell. `blood-lang-bin` is currently
older and cannot satisfy the pinned compiler. Review AUR recipes before building;
if this compiler pin ceases to be available, coordinate an update or publish a
separately maintained versioned compiler dependency before updating the recipe.

## Package contents and dependencies

The package installs three unprivileged binaries: `/usr/bin/sangui`,
`/usr/bin/sangui-lock` and `/usr/bin/sangui-plugin-host`. The plugin host must
be next to the resolved shell executable, not a random PATH helper. It remains
disabled until a real target-system sandbox probe succeeds; `bubblewrap` is
optional. The locker requires the linked `pam` library, but **no PAM policy**
is installed by this package. The separate, reviewed
[locker setup](../../lockscreen/README.md#secure-lock-experimental) is required before
enabling the locker. There are no system service hooks, privilege changes,
user configuration edits or bundled self-updater. Blood release builds do not
contain debug information; the recipe disables only Arch's automatic empty
debug split package and retains normal binary stripping. The gate intentionally
requires exactly one package.

Required: `glibc cairo freetype2 fontconfig wayland libxkbcommon glib2 json-c gdk-pixbuf2 librsvg
ttf-dejavu hicolor-icon-theme shared-mime-info pam`. These cover linked native libraries,
SVG/icon and fallback font rendering. Geist is embedded; its original OFL-1.1
notice ships alongside the other licenses. `python-pillow` is only a check
dependency for the native lockscreen and animated avatar preview. FFmpeg is a
check dependency to exercise the optional avatar importer, not a required
runtime dependency. No Python runtime is required.
On Arch, GdkPixbuf uses Glycin loader configuration as well as the shared MIME
database. The package check adapts only a temporary copy of older bundled-asset
fixtures to expose the official `/usr/share/glycin-loaders` registry while
keeping Sangui data isolated and every original decoded-image assertion intact.
The exact Blood compiler ABI is a build
dependency, not a runtime dependency. Optional features use the following
packages only when selected and available:

| Feature | Arch package(s) |
| --- | --- |
| Display and keyboard brightness | `brightnessctl`; external DDC/CI displays: `ddcutil` |
| Audio mixer | `wireplumber` (wpctl), `libpulse` (pactl), `pipewire-pulse` or compatible PulseAudio service |
| Wireless and wired networking | `networkmanager` |
| Bluetooth | `bluez` |
| Battery and profiles | `upower`, `power-profiles-daemon` |
| Screenshot and copy | `grim`, `slurp`, `wl-clipboard` |
| Open files/links and external file chooser | `xdg-utils`, `xdg-desktop-portal` and a compatible FileChooser provider |
| Screen recording | `wf-recorder` |
| Live wallpapers | `mpvpaper` (AUR) |
| Plugin isolation | `bubblewrap` (real isolation probe must pass) |
| Release metadata check, opt-in Weather and Wallhaven | `curl`, `ca-certificates` |
| Google Calendar and Tasks (opt-in) | `curl`, `libsecret`, an existing Secret Service provider |
| Local animated avatar import | `ffmpeg` |
| Local WebP wallpaper decoding | `webp-pixbuf-loader` |

Optional packages do not enable or configure services. Respect existing audio,
network and power stacks rather than replacing them automatically. Features
may be unavailable on particular compositors or hardware. Re-audit the
manifest on the final release. The Google transport dynamically loads curl and
libsecret at runtime; their Arch development headers are installed for the
build, with their runtime backends optional. Network requests remain explicitly
opt-in; no AUR package automatically configures credentials or grants access.

See the official [Arch package database](https://archlinux.org/packages/) and
[AUR package database](https://aur.archlinux.org/packages) before preparing
each release. Do not add a compiler or daemon merely because a pending branch
might use it.

## Prepare and test (after creating the release)

1. Verify the chosen release tag in GitHub points to the intended release commit.
2. Download its source archive by tag, then generate the actual recipe and
   metadata. The committed `PKGBUILD.in` deliberately has no usable source hash
   until the tag archive exists. The generator requires Python 3 and makepkg on
Arch/CachyOS; it checks the archive root and regular member paths before
recording the SHA-256. Do not publish the template directly.

   ```sh
   version=0.0.32 # replace with the reviewed release version
   curl -fL "https://github.com/sw1ftin/sangui/archive/refs/tags/v$version.tar.gz" -o "/tmp/sangui-$version.tar.gz"
   ./packaging/arch/prepare-aur.sh "/tmp/sangui-$version.tar.gz" /tmp/sangui-aur-recipe
   cd /tmp/sangui-aur-recipe
   makepkg --verifysource
   ```

3. Install Arch's build tools (`base-devel`, `devtools`, `namcap`) and prepare a
   reviewed `blood-lang` compiler package. Test Sangui as a normal user in a clean
   Arch chroot (AUR dependencies have to be built and supplied explicitly):

   ```sh
   # Set BLOOD_PKG to the reviewed, locally built blood-lang 0.0.30 package file.
   mkarchroot ~/sangui-chroot/root base-devel
   makechrootpkg -c -r ~/sangui-chroot -I "$BLOOD_PKG"
   namcap PKGBUILD "sangui-$version-1-x86_64.pkg.tar.zst"
   pacman -Qlp "sangui-$version-1-x86_64.pkg.tar.zst"
   ```

   If needed, use `makepkg -s` in a disposable Arch environment with the compiler
   already installed. A clean chroot is preferred. Confirm the headless preview,
   desktop-file validation, binary dependencies and package paths for **all three executables**. No
   compiler, build cache, local-update helper, PAM policy, sandbox fixture
   executable or user configuration belongs in this package. On a disposable
   target Wayland session test the package before publication. Test the locker
   and plugin separately, without changing your everyday session.

## Manual clean Arch CI gate (validated on v0.0.45)

The existing Linux headless CI covers source builds on the official
`archlinux:base` container; it is **not** an AUR package build. Keep the
package gate manual, separate and read-only with respect to the repository.
Do not trigger it on fork PRs, and do not provide AUR/GitHub write tokens or
SSH credentials. Use the same official image, pinned to its independently
verified immutable registry digest; for example, the official registry index
verified on 2026-12-29 was
`docker.io/library/archlinux@sha256:2ae190ae22928877ca9c8c3b6f4843db3462597fea2c376958402e05715f731c`
(linux/amd64 manifest
`sha256:9ccca94ec58f71476b79d64470ced56034830c287dc83008586feb05140bc2ba`).
Record the image digest and installed package versions in the result. The
existing headless workflow uses a moving image tag. The separate pinned gate
passed on v0.0.45 (see evidence below). Revalidate the official image before
executing it for a new release.

1. In a disposable clean Arch container, verify the release tag points to
   the reviewed commit, obtain its **source** archive (not the compiled
   release), and compare it with an independently recorded SHA-256 for that
   exact tagged source. The binary release SHA is a different value. Place
   the source archive, reviewed package recipe checkout and a separately
   reviewed `blood-lang` 0.0.30 package in the container; verify that compiler
   package's independently recorded checksum before any installation. The AUR
   source recipe builds tag 0.0.30 (not the precompiled official compiler archive)
   from a separately pinned 0.0.29 bootstrap seed. Review and verify both source
   digests before its unprivileged build in a separate clean environment; only
   then use the resulting package as the vetted compiler input.
2. Provision only official build/check dependencies as root in the
   disposable container, then the vetted compiler package. No permission
   changes on the host or automatic PAM policy, system services or user
   configuration. Example root setup **inside the container**:

   ```sh
   pacman -Syu --noconfirm --needed base-devel clang lld pkgconf python python-pillow \
     desktop-file-utils namcap curl libsecret ffmpeg git zstd wayland cairo freetype2 fontconfig libxkbcommon \
     glib2 json-c gdk-pixbuf2 librsvg ttf-dejavu hicolor-icon-theme shared-mime-info pam
   # BLOOD_PKG and BLOOD_SHA256 refer to reviewed local inputs, not arbitrary URLs.
   # RECIPE is the reviewed checkout. Only install inside this disposable container.
   vetted=$(mktemp -d)
   install -m 600 "$BLOOD_PKG" "$vetted/blood-lang-0.0.30-2-x86_64.pkg.tar.zst"
   package="$vetted/blood-lang-0.0.30-2-x86_64.pkg.tar.zst"
   printf '%s  %s\n' "$BLOOD_SHA256" "$package" | sha256sum -c -
   (ulimit -f 2097152; zstd -dc -- "$package" > "$vetted/compiler.tar")
   python3 "$RECIPE/packaging/arch/verify-compiler-archive.py" "$vetted/compiler.tar"
   rm -- "$vetted/compiler.tar"
   [[ $(pacman -Qp "$package") == 'blood-lang 0.0.30-2' ]]
   pacman -U --noconfirm "$package"
   useradd --create-home --shell /bin/bash sangui-package-ci
   install -d -m 700 -o sangui-package-ci -g sangui-package-ci /home/sangui-package-ci/work
   ```

3. Run the package gate as that unprivileged user with a clean environment.
   `RECIPE`, `SOURCE_ARCHIVE` and `SOURCE_SHA256` are the reviewed local
   checkout, source archive and expected SHA-256. Make the inputs readable
   to the build user; no host-home mount, desktop socket or credential
   passthrough. If the official container runner supports disabling outbound
   network after provisioning and acquisition, do so for this step.

   ```sh
   setpriv --reuid="$(id -u sangui-package-ci)" --regid="$(id -g sangui-package-ci)" \
     --init-groups --no-new-privs env -i HOME=/home/sangui-package-ci \
     USER=sangui-package-ci LANG=C.UTF-8 PATH=/usr/bin:/bin \
     bash "$RECIPE/packaging/arch/verify-aur.sh" \
     "$SOURCE_ARCHIVE" "$SOURCE_SHA256" /home/sangui-package-ci/work/verified
   ```

   The gate refuses root, checks independent source SHA-256, requires an
   existing matching installed compiler package and Pillow, creates only a
   new output directory, generates `.SRCINFO`, copies the verified source
   locally, verifies it with `makepkg --verifysource`, runs the actual build
   and `check()` with `makepkg --cleanbuild --clean --noconfirm --log`, then
   captures `installed-package-versions.txt`, `namcap.txt`, `manifest.txt`, `package-info.txt`, tar members/modes, package SHA and
   direct ELF headers/dependencies for all three binaries. It checks companion
   and OFL paths and rejects updater/PAM/service/install-hook paths. It does
   not install Sangui, call `sudo`, install dependencies through makepkg or
   publish anything. Review `namcap` warnings and the actual manifest before
   considering publication.

The prepared [manual GitHub Actions workflow](../../.github/workflows/arch-package.yml)
runs only after review on this repository's main branch via `workflow_dispatch`:
provide the reviewed `source_tag`, full `source_commit` and independently
verified **tag-source** `source_sha256` (not the published binary SHA). It checks
the tag, including annotated tag peeling, and source hash. The pinned AUR recipe
commit is `813c7c5df7d65d0f5c3c28d3e0b2a5fa00f24ddb`, with exactly two
source files:

- `PKGBUILD`: SHA-256 `97e4d01dc3995ef22ed675a48250ae62e3a081354ac09daa9554a868e6b46f96`
- `.SRCINFO`: SHA-256 `414babf02c4cc11c457eae2084fbe87f01fa02af7b81e0e053e14c4bb90124ee`

The [compiler helper](prepare-compiler-ci.sh) checks both files, verifies the
two upstream source archives, builds and tests the compiler without privileges,
then verifies the compiler package identity, manifest and generated checksum.
Before installing the compiler, the container copies it to a root-owned private
directory, verifies the exact generated checksum, bounds decompression, and
validates the frozen tar member paths, ownership, modes, permitted metadata and
exactly the two known compiler symlinks. It rejects hardlinks, special files,
privileged or writable modes, unexpected xattrs/ACLs and appended payloads.
Only that compiler is installed into the disposable CI container; Sangui is
built and inspected but never installed. The workflow retains only a textual
verification artifact, not package binaries, and does not publish to AUR or
GitHub Releases. It has read-only repository permissions and no fork PR
trigger or write credentials. The permanent workflow is manual-only; the
temporary premerge trigger used for the successful verification is not part of
this recipe.

### Recorded clean-package verification

[Clean Arch gate, v0.0.45](https://github.com/sw1ftin/sangui/actions/runs/52708539369)
passed against source commit `a4e53a87c2836c75d7455c3da4362da03c088870`.
It built the source AUR compiler and verified its frozen 118-member package,
then built the shell, locker and plugin host, passed all workspace/plugin tests
and native previews (including both bundled locker JPEGs), and produced exactly
one `sangui-0.0.45-1-x86_64.pkg.tar.zst` (2.53 MiB compressed, 4.97 MiB installed),
SHA-256 `ce078929d86dbd7366eed818aac335e0969d5dc79ddba749a082285cc65685e7`.
The actual package manifest, ELF dependencies and mode checks passed.
Namcap reported four warnings, not errors: the locker has an unused GIO link,
and the SVG loader, fallback font and shared MIME data are not inferred from
ELF dependencies. Keep these runtime data dependencies. The container could
not run Glycin's sandbox; only bundled/synthetic images were decoded, and
this does not certify target-system plugin or image-loader sandbox behavior.
No Sangui package was installed, uploaded or submitted to AUR.

The independently verified source tag for the next exact manual gate is
`v0.0.46`, commit `9c5c0daab389f8f556d46d94cb74c55a06bb1ffb`,
tag archive SHA-256 `3d5aaa95ab23facad072a39851fbfeec0c8909c92b49a59bcde65c66fa68ace4`.
Its application-theme export changes do not alter linked native libraries or
package dependencies; the source archive matches all 1,056 files and modes
in the release tree. A fresh exact v0.0.46 package build still needs to run
the manual gate before publishing that version. A real target Wayland session
and AUR submission approval are separate requirements.

The Debian development fixture checks package declarations, source/manifest
and guard behavior, not an actual `makepkg` or `namcap` execution.

## Publish with your AUR account

Use [AUR submission guidelines](https://wiki.archlinux.org/title/AUR_submission_guidelines).
First confirm the package name remains unused via the official AUR search; it was
unclaimed when this recipe was prepared. Register/sign in at
<https://aur.archlinux.org/>, upload your public SSH key under account settings
(create one locally using `ssh-keygen -t ed25519 -C aur` if needed), and keep the
private key on your computer. Do not paste the private key into chat.

```sh
git clone ssh://aur@aur.archlinux.org/sangui.git
cd sangui
cp /tmp/sangui-aur-recipe/PKGBUILD /tmp/sangui-aur-recipe/LICENSE .
makepkg --printsrcinfo > .SRCINFO
# Inspect both files and verify they match the tested recipe before publishing.
git add PKGBUILD .SRCINFO LICENSE
git commit -m "feat(package): release Sangui $version"
git push -u origin master
```

Only commit the recipe, `.SRCINFO` and package source `LICENSE` (and required
local patch files if added later). Do not commit tarballs, compiled binaries or package
archives to the AUR. After the push the package should appear at
<https://aur.archlinux.org/packages/sangui> and users can install with
`paru -S sangui`. The package does not configure Hyprland/Niri or start Sangui
on install. If a prior user-local install exists, remove it only after confirming
which `sangui` command PATH resolves so it does not shadow `/usr/bin/sangui`.

For each new release, increment `pkgver` and reset `pkgrel=1` (or increment
`pkgrel` for packaging-only fixes), refresh the source hash and `.SRCINFO`, test,
then commit and push. Never use `SKIP` for a fixed source archive.
