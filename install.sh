#!/usr/bin/env bash
# Build the main shell as the current user. Only the package manager uses sudo.
set -euo pipefail

sangui_os_id() {
    awk -F= '$1=="ID" { gsub(/^"|"$/, "", $2); print $2; exit }' /etc/os-release
}

# Refuse non-file destinations (including dangling symlinks) and unusable parents.
sangui_preflight() {
    local dest dir
    for dest in "$@"; do
        if [[ -L $dest || ( -e $dest && ! -f $dest ) ]]; then
            printf 'Destination is not a regular file: %s\n' "$dest" >&2
            return 1
        fi
        dir=${dest%/*}
        while [[ -n $dir && ! -e $dir && ! -L $dir ]]; do dir=${dir%/*}; done
        if [[ ! -d ${dir:-/} || ! -w ${dir:-/} || ! -x ${dir:-/} ]]; then
            printf 'Destination parent is not a writable directory: %s\n' "${dir:-/}" >&2
            return 1
        fi
    done
}

# Stage files alongside their destinations for atomic renames on each filesystem.
# Publish the executable last. Roll back earlier renames if publication fails.
sangui_publish() {
    local build_dir=$1 i dest stage_dir mode
    shift
    local -a destinations=("$@") stages=()
    local -a sources=(assets/sangui.settings.desktop assets/sangui.agent-hub.desktop
        assets/sangui-settings.svg assets/sangui-agent-hub.svg
        assets/pulse.jpg assets/pulse-angular.jpg "$build_dir/sangui")
    local committing=0
    cleanup() {
        local status=$? i stage
        trap - EXIT
        trap '' HUP INT TERM
        for ((i=${#stages[@]}-1; i>=0; i--)); do
            stage=${stages[i]}
            if ((committing)) && [[ ! -e $stage/new ]]; then
                if [[ -e $stage/old ]]; then
                    if ! mv -fT -- "$stage/old" "${destinations[i]}"; then
                        echo "Could not restore ${destinations[i]}; backup retained in $stage" >&2
                        status=1
                        continue
                    fi
                elif ! rm -f -- "${destinations[i]}"; then
                    echo "Could not remove newly installed ${destinations[i]}" >&2
                    status=1
                fi
            fi
            rm -rf -- "$stage"
        done
        rm -rf -- "$build_dir"
        exit "$status"
    }
    trap cleanup EXIT
    trap 'exit 130' INT
    trap 'exit 143' HUP TERM
    for dest in "${destinations[@]}"; do
        mkdir -p -- "${dest%/*}" || exit $?
    done
    sangui_preflight "${destinations[@]}" || exit $?
    for i in "${!destinations[@]}"; do
        dest=${destinations[i]}
        stage_dir=$(mktemp -d -- "${dest%/*}/.sangui-install.XXXXXX") || exit $?
        stages[i]=$stage_dir
        mode=644
        if ((i == ${#destinations[@]}-1)); then mode=755; fi
        install -T -m "$mode" -- "${sources[i]}" "$stage_dir/new" || exit $?
        if [[ -e $dest ]]; then
            cp -aT -- "$dest" "$stage_dir/old" || exit $?
        fi
    done
    committing=1
    for i in "${!destinations[@]}"; do
        mv -fT -- "${stages[i]}/new" "${destinations[i]}" || exit $?
    done
    committing=0
    echo 'Installed. Add ~/.local/bin to PATH if needed and follow README Quick start.'
    exit 0
}

sangui_install() {
    local dry=0 skip=0 distro root work answer data_home blood_bin quoted_work
    local -a deps destinations
    while (($#)); do
        case $1 in
            --help|-h)
                echo 'Usage: ./install.sh [--dry-run] [--skip-deps]'
                echo 'Arch/CachyOS; Debian/Ubuntu and Fedora are experimental.'
                echo 'Install Blood first: https://github.com/anomalyco/blood#readme'
                echo '--dry-run prints the plan; --skip-deps avoids sudo.'
                return ;;
            --dry-run) dry=1 ;;
            --skip-deps) skip=1 ;;
            *) echo "Unknown option: $1" >&2; return 2 ;;
        esac
        shift
    done
    if [[ $(id -u) == 0 ]]; then
        echo 'Do not run this installer as root.' >&2; return 2
    fi
    if [[ ${HOME:-} != /* ]]; then
        echo 'HOME must be absolute and nonempty.' >&2; return 2
    fi
    data_home=${XDG_DATA_HOME:-$HOME/.local/share}
    if [[ $data_home != /* ]]; then
        echo 'XDG_DATA_HOME must be absolute.' >&2; return 2
    fi
    destinations=(
        "$data_home/applications/sangui.settings.desktop"
        "$data_home/applications/sangui.agent-hub.desktop"
        "$data_home/icons/hicolor/scalable/apps/sangui-settings.svg"
        "$data_home/icons/hicolor/scalable/apps/sangui-agent-hub.svg"
        "$data_home/sangui/wallpapers/pulse.jpg"
        "$data_home/sangui/wallpapers/pulse-angular.jpg"
        "$HOME/.local/bin/sangui")
    sangui_preflight "${destinations[@]}" || return $?
    root=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
    distro=$(sangui_os_id)
    case "$distro" in
        arch|cachyos)
            deps=(pacman -S --needed base-devel clang lld git pkgconf wayland cairo freetype2 fontconfig libxkbcommon glib2 json-c gdk-pixbuf2 curl libsecret librsvg ttf-dejavu hicolor-icon-theme) ;;
        debian|ubuntu)
            deps=(apt-get install build-essential clang lld git pkg-config libwayland-dev libcairo2-dev libfreetype-dev libfontconfig1-dev libxkbcommon-dev libglib2.0-dev libjson-c-dev libgdk-pixbuf-2.0-dev libcurl4-openssl-dev libsecret-1-dev librsvg2-common fonts-dejavu-core fonts-dejavu-mono hicolor-icon-theme) ;;
        fedora)
            deps=(dnf install gcc clang lld git pkgconf-pkg-config wayland-devel cairo-devel freetype-devel fontconfig-devel libxkbcommon-devel glib2-devel json-c-devel gdk-pixbuf2-devel libcurl-devel libsecret-devel librsvg2 dejavu-sans-fonts dejavu-sans-mono-fonts hicolor-icon-theme) ;;
        *)
            echo "Unsupported distribution: $distro. See docs/guide.md for manual dependencies." >&2; return 2 ;;
    esac
    if [[ $distro != arch && $distro != cachyos ]]; then
        echo 'Experimental distro: dependency mappings are version-specific; see README for tested releases.'
    fi
    if ((!skip)); then printf 'Dependencies:'; printf ' %q' sudo "${deps[@]}"; printf '\n'; fi
    echo 'Build: Blood 0.0.26 (Clang 16+), configure includes from pkg-config.'
    printf 'Install: %s/.local/bin/sangui, resources in %s\n' "$HOME" "$data_home"
    if ((dry)); then return; fi

    # Resolve Blood without allowing its private bin directory to shadow sudo,
    # package managers, or other tools on the caller's PATH.
    if [[ -x $HOME/.blood/bin/blood ]]; then
        blood_bin="$HOME/.blood/bin/blood"
    elif ! blood_bin=$(type -P blood); then
        echo 'Blood is required. Install it from https://github.com/anomalyco/blood#readme and rerun.' >&2; return 1
    fi
    trap 'exit 130' INT
    trap 'exit 143' HUP TERM
    if ((!skip)); then
        command -v "${deps[0]}" >/dev/null || { echo "Missing package manager: ${deps[0]}" >&2; return 1; }
        command -v sudo >/dev/null || { echo 'sudo unavailable; install dependencies manually and use --skip-deps.' >&2; return 1; }
        read -r -p 'Run the dependency installation shown above? [y/N] ' answer || return 1
        [[ $answer == y || $answer == Y ]] || { echo 'Cancelled.'; return 1; }
        sudo "${deps[@]}" || return $?
    fi
    for cmd in clang pkg-config install; do
        command -v "$cmd" >/dev/null || { echo "Missing tool: $cmd" >&2; return 1; }
    done
    pkg-config --exists wayland-client wayland-cursor cairo freetype2 fontconfig xkbcommon gio-unix-2.0 json-c gdk-pixbuf-2.0 ||
        { echo 'Missing development headers/libraries. Install the dependencies above.' >&2; return 1; }

    cd -- "$root" || return $?
    work=$(mktemp -d) || return $?
    printf -v quoted_work "%q" "$work"
    trap "rm -rf -- $quoted_work" EXIT
    unset BLOOD_CC
    # Blood 0.0.26 accepts a clang wrapper via BLOOD_CC. Resolve
    # multiarch headers rather than altering the checked-in manifest.
    cat >"$work/clang" <<'WRAPPER'
#!/usr/bin/env bash
set -euo pipefail
flags=$(pkg-config --cflags gio-unix-2.0 gdk-pixbuf-2.0 freetype2 fontconfig)
for optional in libcurl libsecret-1; do
    if pkg-config --exists "$optional"; then flags+=" $(pkg-config --cflags "$optional")"; fi
done
read -r -a includes <<< "$flags"
exec "$SANGUI_CLANG" "${includes[@]}" "$@"
WRAPPER
    chmod 755 "$work/clang"
    export SANGUI_CLANG="$(command -v clang)"
    export BLOOD_CC="$work/clang"
    "$blood_bin" toolchain install 0.0.26 || return $?
    BLOOD_TOOLCHAIN=0.0.26 "$blood_bin" build --release -o "$work/sangui" || return $?

    # Publish in this shell, not a child subshell. A signal received during a
    # foreground rename is handled before EXIT cleanup and the caller returns.
    sangui_publish "$work" "${destinations[@]}"
}

if [[ ${BASH_SOURCE[0]} == "$0" ]]; then
    sangui_install "$@"
fi
