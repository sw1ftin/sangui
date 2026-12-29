# AUR packaging

Package name: `sangui`, version taken from a verified GitHub release tag, with
`pkgrel=1` for each new upstream version. The recipe builds from tag source. `sangui-git` would be a separate
rolling development package; it is not needed for this release. The compiled
release tarball is not the source of this package. The package embeds its
validated tag version for Settings, but always identifies itself as
nonofficial/package-managed: updates remain the package manager’s responsibility,
and the user-local update helper is neither installed nor trusted by this build.

The AUR previously listed `blood-lang` **0.0.25-1** (anomalyco Blood) on 2026-12-28; recheck the listing before using it. Install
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
user configuration edits or bundled self-updater.

Required: `glibc cairo wayland libxkbcommon glib2 json-c gdk-pixbuf2 librsvg
ttf-dejavu hicolor-icon-theme pam`. These cover linked native libraries,
SVG/icon and fallback font rendering. The exact Blood compiler ABI is a build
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
| Release metadata check | `curl`, `ca-certificates` |

Optional packages do not enable or configure services. Respect existing audio,
network and power stacks rather than replacing them automatically. Features
may be unavailable on particular compositors or hardware. Re-audit the
manifest on the final release. The pending typography branch links
`fontconfig` and `freetype2` directly and embeds Geist (add `OFL-1.1` to
the license expression). Animated avatar import uses optional `ffmpeg`;
online weather/wallpaper features need `curl` and CA certificates. The
pending Google transport loads curl and libsecret at runtime: include
`curl` and `libsecret` in build dependencies for their headers; make the
runtime backends optional with an existing Secret Service provider. Do not
list features that have not landed as already supported.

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
   # Set BLOOD_PKG to the reviewed, locally built blood-lang 0.0.25 package file.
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
