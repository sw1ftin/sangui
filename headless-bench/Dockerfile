FROM docker.io/library/archlinux@sha256:2ae190ae22928877ca9c8c3b6f4843db3462597fea2c376958402e05715f731c
# Installation is isolated to the build stage; no runner filesystem or credentials mounted.
RUN set -eux; printf '[options]\nArchitecture = auto\nSigLevel = Required DatabaseOptional TrustedOnly\n[core]\nInclude = /etc/pacman.d/mirrorlist\n[extra]\nInclude = /etc/pacman.d/mirrorlist\n' > /tmp/bench-pacman.conf; \
    pacman-conf --config /tmp/bench-pacman.conf --repo extra SigLevel; \
    pacman --config /tmp/bench-pacman.conf -Syu --noconfirm --needed \
    noctalia sway swaybg grim foot python python-pillow mesa libglvnd dbus curl ca-certificates diffutils \
    cairo glib2 json-c gdk-pixbuf2 librsvg libxkbcommon libsecret ttf-dejavu hicolor-icon-theme; \
    test "$(pacman -Q noctalia)" = 'noctalia 5.8.0-1'; \
    pacman -Q > /opt/package-versions.txt; \
    getcap /usr/bin/sway; \
    if test -n "$(getcap /usr/bin/sway)"; then setcap -r /usr/bin/sway; fi; \
    test -z "$(getcap /usr/bin/sway)"; \
    useradd --create-home --uid 10001 --shell /bin/bash bench; \
    chmod 755 /home/bench
RUN set -eux; curl --fail --silent --show-error --location --proto '=https' --proto-redir '=https' \
    --max-time 180 --max-filesize 134217728 \
    https://github.com/sw1ftin/sangui/releases/download/v0.0.50/sangui-v0.0.50-linux-x86_64.tar.gz -o /tmp/sangui.tar.gz; \
    echo '85cac7c85db39dd492112e5d30d7f32b51eb6c8a5f1b217a67709ee40cbd34dc  /tmp/sangui.tar.gz' | sha256sum -c -; \
    mkdir /opt/sangui; tar -xzf /tmp/sangui.tar.gz --no-same-owner --no-same-permissions -C /opt/sangui --strip-components=1; \
    printf 'artifact_tag=v0.0.50\nversion=v0.0.50\ncommit=1ad8daf19114b0a6faec43d190bff9050ec363cf\norigin=official-release\nofficial=1\n' | cmp - /opt/sangui/RELEASE-METADATA.txt; \
    ln -s /opt/sangui/usr/bin/sangui /usr/local/bin/sangui; \
    rm /tmp/sangui.tar.gz
COPY run.py /opt/run.py
USER 10001:10001
ENTRYPOINT ["/usr/bin/python", "/opt/run.py"]
