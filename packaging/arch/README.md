# AUR packaging (first alpha)

Package name: `sangui`, version `0.0.1` with `pkgrel=1`. The recipe builds from
source at GitHub tag `v0.0.1` (a prerelease). `sangui-git` would be a separate
rolling development package; it is not needed for this release. The compiled
release tarball is not the source of this package. The package embeds its
validated tag version for Settings, but always identifies itself as
nonofficial/package-managed: updates remain the package manager’s responsibility,
and the user-local update helper is neither installed nor trusted by this build.

The AUR has `blood-lang` **0.0.26-1** (anomalyco Blood) as of 2026-12-29. Install
that build dependency first if makepkg cannot resolve it automatically. The
similarly named `blood-bin` is an unrelated shell. `blood-lang-bin` is currently
older and cannot satisfy the pinned compiler. Review AUR recipes before building;
if this compiler pin ceases to be available, coordinate an update or publish a
separately maintained versioned compiler dependency before updating the recipe.

## Prepare and test (after creating the release)

1. Verify the `v0.0.1` tag in GitHub points to the intended release commit.
2. Download its source archive by tag, then generate the actual recipe and
   metadata. The committed `PKGBUILD.in` deliberately has no usable source hash
   until the tag archive exists. Do not publish it directly.

   ```sh
   curl -fL https://github.com/sw1ftin/sangui/archive/refs/tags/v0.0.1.tar.gz -o /tmp/sangui-0.0.1.tar.gz
   ./packaging/arch/prepare-aur.sh /tmp/sangui-0.0.1.tar.gz /tmp/sangui-aur-recipe
   cd /tmp/sangui-aur-recipe
   makepkg --verifysource
   ```

3. Install Arch's build tools (`base-devel`, `devtools`, `namcap`) and prepare a
   reviewed `blood-lang` compiler package. Test Sangui as a normal user in a clean
   Arch chroot (AUR dependencies have to be built and supplied explicitly):

   ```sh
   # Set BLOOD_PKG to the reviewed, locally built blood-lang 0.0.26 package file.
   mkarchroot ~/sangui-chroot/root base-devel
   makechrootpkg -c -r ~/sangui-chroot -I "$BLOOD_PKG"
   namcap PKGBUILD sangui-0.0.1-1-x86_64.pkg.tar.zst
   pacman -Qlp sangui-0.0.1-1-x86_64.pkg.tar.zst
   ```

   If needed, use `makepkg -s` in a disposable Arch environment with the compiler
   already installed. A clean chroot is preferred. Confirm the headless preview,
   desktop-file validation, binary dependencies and package paths. No compiler,
   build cache, optional experimental locker or PAM config belongs in this
   package. On a disposable target Wayland session test the package before
   publication; this first alpha does not claim production readiness.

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
git commit -m 'feat(package): add Sangui 0.0.1'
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
