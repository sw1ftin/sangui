#!/usr/bin/env bash
set -euo pipefail
root=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)
source "$root/install.sh"
run_install() ( sangui_install "$@" )
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
export HOME="$work/home"
unset XDG_DATA_HOME
export PATH="$work/bin:$PATH"
mkdir -p "$HOME" "$work/bin"
sangui_os_id() { echo "$DISTRO"; }
id() { echo "${TEST_UID:-1000}"; }
for cmd in sudo pacman apt-get dnf clang pkg-config blood; do
    cat > "$work/bin/$cmd" <<'MOCK'
#!/usr/bin/env bash
set -eu
name=${0##*/}
printf '%s %s\n' "$name" "$*" >>"$HOME/calls"
case "$name" in
    sudo) ;;
    pkg-config)
        if [[ $1 == --exists && ${TEST_GOOGLE_HEADERS:-1} == 0 && ($2 == libcurl || $2 == libsecret-1) ]]; then exit 1; fi
        if [[ $1 == --cflags ]]; then
            case $2 in libcurl) echo '-I/usr/include/test-curl';; libsecret-1) echo '-I/usr/include/test-secret';; *) echo '-I/usr/include/test-multiarch';; esac
        fi ;;
    clang) [[ $1 == -I/usr/include/test-multiarch ]] ;;
    blood)
        if [[ $1 == build ]]; then
            [[ $BLOOD_TOOLCHAIN == 0.0.28 ]]
            if [[ ${TEST_FAIL:-0} == 1 ]]; then exit 7; fi
            if [[ -n ${BLOOD_CC:-} ]]; then "$BLOOD_CC" -v; fi
            printf '#!/bin/sh\n' > "${@: -1}"
        fi ;;
    *) exit 99 ;;
esac
MOCK
    chmod +x "$work/bin/$cmd"
done

[[ $(DISTRO=arch run_install --dry-run) == *'sudo pacman'* ]]
[[ $(DISTRO=debian run_install --dry-run) == *'sudo apt-get'* ]]
[[ $(DISTRO=fedora run_install --dry-run) == *'sudo dnf'* ]]
[[ ! -e $HOME/calls ]]
if DISTRO=unknown run_install --dry-run; then exit 1; fi
if DISTRO=arch TEST_UID=0 sangui_install; then exit 1; fi
DISTRO=arch run_install --help >/dev/null
if DISTRO=arch run_install <<< n; then exit 1; fi
[[ ! -e $HOME/calls ]]

mkdir -p "$HOME/.local/bin"
echo old >"$HOME/.local/bin/sangui"
if DISTRO=arch TEST_FAIL=1 run_install --skip-deps; then exit 1; fi
[[ $(cat "$HOME/.local/bin/sangui") == old ]]
DISTRO=debian run_install --skip-deps
[[ -x $HOME/.local/bin/sangui ]]
grep -q '^clang -I/usr/include/test-multiarch -I/usr/include/test-curl -I/usr/include/test-secret -v$' "$HOME/calls"
DISTRO=debian TEST_GOOGLE_HEADERS=0 run_install --skip-deps
grep -q '^clang -I/usr/include/test-multiarch -v$' "$HOME/calls"
[[ -f $HOME/.local/share/applications/sangui.settings.desktop ]]
[[ -f $HOME/.local/share/applications/sangui.agent-hub.desktop ]]
[[ -f $HOME/.local/share/icons/hicolor/scalable/apps/sangui-settings.svg ]]
[[ -f $HOME/.local/share/icons/hicolor/scalable/apps/sangui-agent-hub.svg ]]
[[ -f $HOME/.local/share/sangui/wallpapers/pulse.jpg ]]
[[ -f $HOME/.local/share/sangui/wallpapers/pulse-angular.jpg ]]
! grep -q '^sudo ' "$HOME/calls"
DISTRO=arch run_install <<< y
grep -q '^sudo pacman -S --needed ' "$HOME/calls"
# Exercise the review's failures in fresh disposable destinations.
export HOME="$work/conflicts"
mkdir -p "$HOME/.local/bin/sangui"
if DISTRO=arch run_install --skip-deps; then exit 1; fi
[[ ! -e $HOME/.local/bin/sangui/sangui && ! -e $HOME/calls ]]
rmdir "$HOME/.local/bin/sangui"
echo original-binary >"$HOME/.local/bin/sangui"
chmod 755 "$HOME/.local/bin/sangui"
export XDG_DATA_HOME="$work/data with spaces"
mkdir -p "$XDG_DATA_HOME/applications/sangui.agent-hub.desktop"
if DISTRO=arch run_install --skip-deps; then exit 1; fi
[[ $(cat "$HOME/.local/bin/sangui") == original-binary && ! -e $HOME/calls ]]
rmdir "$XDG_DATA_HOME/applications/sangui.agent-hub.desktop"
echo untouched >"$work/link-target"
ln -s "$work/link-target" "$XDG_DATA_HOME/applications/sangui.agent-hub.desktop"
if DISTRO=arch run_install --skip-deps; then exit 1; fi
[[ -L $XDG_DATA_HOME/applications/sangui.agent-hub.desktop && $(cat "$work/link-target") == untouched ]]
unlink "$XDG_DATA_HOME/applications/sangui.agent-hub.desktop"
if DISTRO=arch XDG_DATA_HOME=relative run_install --skip-deps; then exit 1; fi
[[ ! -e $HOME/calls ]]

# Stage failure must not replace anything. Publication failures after several
# renames must restore old files, remove newly published files, and retain the
# old executable. Mock only the chosen file operation; no real sudo is used.
echo old-settings >"$XDG_DATA_HOME/applications/sangui.settings.desktop"
chmod 600 "$XDG_DATA_HOME/applications/sangui.settings.desktop"
install() {
    if [[ ${FAIL_STAGE:-0} == 1 && $* == *assets/pulse.jpg* ]]; then return 42; fi
    command install "$@"
}
mv() {
    if [[ ${FAIL_PUBLISH:-0} == 1 && ${@: -2:1} == */new &&
        ${@: -1} == "$XDG_DATA_HOME/sangui/wallpapers/pulse-angular.jpg" ]]; then return 43; fi
    if [[ ${FAIL_BINARY:-0} == 1 && ${@: -2:1} == */new &&
        ${@: -1} == "$HOME/.local/bin/sangui" ]]; then return 44; fi
    command mv "$@"
}
assert_restored() {
    [[ $(cat "$HOME/.local/bin/sangui") == original-binary && -x $HOME/.local/bin/sangui ]]
    [[ $(cat "$XDG_DATA_HOME/applications/sangui.settings.desktop") == old-settings ]]
    [[ $(stat -c %a "$XDG_DATA_HOME/applications/sangui.settings.desktop") == 600 ]]
    [[ ! -e $XDG_DATA_HOME/applications/sangui.agent-hub.desktop ]]
    [[ ! -e $XDG_DATA_HOME/sangui/wallpapers/pulse.jpg ]]
    [[ -z $(find "$HOME" "$XDG_DATA_HOME" -name '.sangui-install.*' -print) ]]
}
status=0
DISTRO=arch FAIL_STAGE=1 run_install --skip-deps || status=$?
[[ $status == 42 ]]
assert_restored
status=0
DISTRO=arch FAIL_PUBLISH=1 run_install --skip-deps || status=$?
[[ $status == 43 ]]
assert_restored
status=0
DISTRO=arch FAIL_BINARY=1 run_install --skip-deps || status=$?
[[ $status == 44 ]]
assert_restored
DISTRO=arch run_install --skip-deps
[[ -x $HOME/.local/bin/sangui ]]
[[ ! -e $HOME/.local/share/applications/sangui.settings.desktop ]]
cmp "$root/assets/sangui.settings.desktop" "$XDG_DATA_HOME/applications/sangui.settings.desktop"
cmp "$root/assets/pulse.jpg" "$XDG_DATA_HOME/sangui/wallpapers/pulse.jpg"
[[ -f $XDG_DATA_HOME/applications/sangui.agent-hub.desktop ]]
[[ -f $XDG_DATA_HOME/icons/hicolor/scalable/apps/sangui-settings.svg ]]
[[ -f $XDG_DATA_HOME/icons/hicolor/scalable/apps/sangui-agent-hub.svg ]]
[[ -f $XDG_DATA_HOME/sangui/wallpapers/pulse-angular.jpg ]]
# Blood's private bin cannot shadow package-manager commands.
export HOME="$work/private-blood-home"
unset XDG_DATA_HOME
mkdir -p "$HOME/.blood/bin"
export MOCK_BLOOD="$work/bin/blood"
cat > "$HOME/.blood/bin/blood" <<'MOCK'
#!/usr/bin/env bash
echo private-blood >> "$HOME/private-blood"
exec "$MOCK_BLOOD" "$@"
MOCK
chmod +x "$HOME/.blood/bin/blood"
for cmd in sudo pacman apt-get dnf; do
    cat > "$HOME/.blood/bin/$cmd" <<'MOCK'
#!/usr/bin/env bash
echo shadowed > "$HOME/shadowed"
exit 99
MOCK
    chmod +x "$HOME/.blood/bin/$cmd"
done
DISTRO=arch run_install <<< y
[[ -f $HOME/private-blood && ! -e $HOME/shadowed ]]
grep -q '^sudo pacman -S --needed ' "$HOME/calls"

# Exercise the actual script process if the caller's HOME is invalid. The
# timeout makes a regression of the parent-path loop fail rather than hang.
cat > "$work/bin/id" <<'MOCK'
#!/bin/sh
echo 1000
MOCK
cat > "$work/bin/awk" <<'MOCK'
#!/bin/sh
echo arch
MOCK
chmod +x "$work/bin/id" "$work/bin/awk"
export XDG_DATA_HOME="$work/invalid-home-data"
for bad_home in '' relative; do
    status=0
    HOME="$bad_home" timeout 3 bash "$root/install.sh" --dry-run || status=$?
    [[ $status == 2 ]]
done
status=0
env -u HOME timeout 3 bash "$root/install.sh" --dry-run || status=$?
[[ $status == 2 && ! -e $XDG_DATA_HOME ]]

# SIGTERM to the actual top-level installer while a resource rename is in
# flight must wait for that child, restore the previous install, and return 143.
export HOME="$work/signal-home" XDG_DATA_HOME="$work/signal-data"
mkdir -p "$HOME/.local/bin" "$XDG_DATA_HOME/applications"
echo original-binary >"$HOME/.local/bin/sangui"
chmod 755 "$HOME/.local/bin/sangui"
echo old-settings >"$XDG_DATA_HOME/applications/sangui.settings.desktop"
chmod 600 "$XDG_DATA_HOME/applications/sangui.settings.desktop"
export REAL_MV="$(type -P mv)"
cat > "$work/bin/mv" <<'MOCK'
#!/usr/bin/env bash
set -eu
if [[ ${@: -2:1} == */new && ${@: -1} == "$XDG_DATA_HOME/sangui/wallpapers/pulse-angular.jpg" ]]; then
    touch "$HOME/rename-entered"
    for ((i=0;i<200;i++)); do
        [[ ! -e $HOME/rename-release ]] || break
        sleep .02
    done
    [[ -e $HOME/rename-release ]]
    "$REAL_MV" "$@"
    touch "$HOME/rename-completed"
else
    exec "$REAL_MV" "$@"
fi
MOCK
chmod +x "$work/bin/mv"
bash "$root/install.sh" --skip-deps >"$work/signal.log" 2>&1 &
installer_pid=$!
for ((i=0;i<200;i++)); do
    [[ ! -e $HOME/rename-entered ]] || break
    sleep .02
done
if [[ ! -e $HOME/rename-entered ]]; then
    kill -TERM "$installer_pid" 2>/dev/null || :
    wait "$installer_pid" || :
    cat "$work/signal.log" >&2
    exit 1
fi
kill -TERM "$installer_pid"
sleep .1
still_running=1
kill -0 "$installer_pid" 2>/dev/null || still_running=0
touch "$HOME/rename-release"
status=0
wait "$installer_pid" || status=$?
[[ $status == 143 && $still_running == 1 && -e $HOME/rename-completed ]]
assert_restored
sleep .1
assert_restored
! grep -q '^Installed\.' "$work/signal.log"
! grep -q '^sudo ' "$HOME/calls"
echo 'PASS: installer conflicts, staged rollback, custom XDG, safe PATH/HOME and SIGTERM rollback'
