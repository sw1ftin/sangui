# Sangui Plugin SDK v1 (standalone reference)

A Blood plug-in is a local directory containing only `manifest.json` and `plugin.blood`. It compiles independently of Sangui; the shell does not link, load or rebuild itself for plugins. This includes the protocol and standalone **Blood-native runtime**. The shell has an optional [native Settings integration](runtime/SETTINGS.md) for reviewed plugin import, approval and guarded panel/action contributions. The runtime has no Python dependency: all manifest, permission, interaction-state and response policy is Blood, with a small C Linux process/fd boundary. No daemon is started. The Python tool is an optional development installer and reference fixture, not the production launcher.

## Create and explicitly install

Copy `examples/panel` and edit the name, id, settings and Blood code. A pinned Blood **0.0.30** installation, its bundled standard-library store and compatible Clang/LLD are needed only to install. The native runtime currently supports Linux x86_64 glibc, root-owned non-setuid bubblewrap with `--ro-bind-fd` and `--disable-userns`, and a kernel with the necessary namespace, memfd-sealing, seccomp and close_range support. Do not run with root or use sudo.

Build only source that you wrote or explicitly audited and trust. The compiler runs outside the runtime sandbox, so the trusted-source flag is a real trust boundary. This SDK does **not** accept third-party build scripts, dependency manifests, automatic downloads or externally provided binaries. Its installer generates a package with only the Stdio capability, copies the single source file, uses the frozen compiler mode without dependencies and a sanitized environment. There is no on-startup compilation or auto enable.

```sh
cd plugin-sdk
mkdir -p "$HOME/.local/share/sangui/plugins"
python3 host.py install examples/panel "$HOME/.local/share/sangui/plugins/hello" \
  --blood "$(command -v blood)" --trusted-local-source
```

Optional `--clang /absolute/path/to/clang` and `--cache /private/path/outside/checkout` select explicitly trusted local compiler/cache. Each install builds once and stores a binary and SHA-256. A changed binary refuses execution; reinstall deliberately, and review the new source/grants. Do not share the compiler cache with other users.

Installation grants nothing. Build the standalone Blood runtime once and invoke it only after the actual isolation probe succeeds. See [runtime/README.md](runtime/README.md) for native build, test and invocation commands.

All examples are opt-in and OFF by default:

- `panel`: display a setting-controlled text widget; click shows a different label
- `menu`: bounded contextual menu/command items, handled inside the plugin without launching shell commands
- `quick-run`: pure text suggestion for a user-entered query, without search, browser or clipboard access

## Manifest

```json
{"api":1,"id":"hello","name":"Hello panel","capabilities":["panel.widget"],"settings":{"label":{"type":"string","default":"Hello"}}}
```

Only these keys and API version 1 are accepted. IDs use lowercase ASCII letters, digits, underscore or hyphen, start with a letter, length 1–32. Capabilities are an exact set drawn from `panel.widget`, `menu.items`, `commands`, `quick-run`. Settings allow at most eight values, typed string (128 UTF-8 bytes), bool or int (-1000 through 1000). The manifest contains no executable path, package manager or command line. The user's grants live in host-owned state, independent of the manifest. The CLI grants one invocation only. The settings editor should describe capability scope, show source identity and require explicit per-plugin enable and a new review after source/binary or capability changes. Do not persist secrets into plugin settings.

## Typed single-request wire protocol

The host invokes one process per interaction/event; stdin contains one UTF-8 JSON object and newline (max 4096 bytes); stdout returns exactly one UTF-8 JSON object (max 16384 bytes), then exits. Duplicate keys, unexpected fields, wrong types, versions, non-finite numbers, invalid UTF-8 and unsolicited output are rejected. No input event crosses the boundary without a corresponding explicit grant. Host request:

```json
{"api":1,"kind":"render","settings":{"label":"Hi Sangui"},"input":""}
```

| Request kind | Grant required | Response kind | User-facing value |
|---|---|---|---|
| render | panel.widget | panel.widget | text |
| widget.click | panel.widget | panel.widget | text |
| menu | menu.items | menu.items | items |
| commands | commands | commands | items |
| command | commands | command.result | text |
| quick-run | quick-run | quick-run.result | text |

Responses include only `api`, `kind`, the exact manifest `id`, and `text` (0–256 UTF-8 bytes) or `items` (up to 8 objects, exact `id` and `label` keys, unique IDs and labels 1–128 bytes).

```json
{"api":1,"kind":"panel.widget","id":"hello","text":"Hi Sangui"}
```
```json
{"api":1,"kind":"menu.items","id":"shortcuts","items":[{"id":"about","label":"About"}]}
```

`input` must be empty except `command` (previously displayed item id picked by the user, never a shell command) and `quick-run` (explicitly submitted plain text, max 256 bytes). The native Blood policy binds command ids to the originating plug-in and previously displayed contribution and requires explicit activation for all non-render events. Integrators must preserve that host-owned state and invalidate it on disable, grants or source changes. Hosts must never execute text/argv, interpret markup, generate shells or pass entire environment/session clipboard. For Quick Run, only forward text after the user deliberately selects the plug-in, not every keystroke. Render plain text, never a URL, markup or shell snippet. Do not poll in a busy loop: cache render results, invoke on actual settings/click changes, serialize and rate-limit calls per plug-in, and remove contributions if disabled or denied.

## Security model and limitations

Native code in a child alone is **not** a sandbox. The native runtime refuses root and uses a fixed absolute, root-owned non-setuid bubblewrap binary, no shell, empty environment for the launcher, a sealed memfd copy of the exact Blood-verified digest-matching binary and a sealed architecture-checked kernel BPF seccomp filter. It creates private user, PID, network, IPC, UTS and cgroup namespaces, disables nested user namespaces and drops every capability. The new mount tree only contains the binary and explicit trusted distro libc/loader files, plus a private 1MiB tmpfs. The root is remounted read-only. No HOME, host files, host /tmp, /proc, /run, desktop or auth sockets, device tree, /etc, clipboard, network, SSH/GPG agent, or inherited tokens are mounted or passed. Only `LANG=C` and stdin/stdout/stderr pipes/null are intentional. The syscall filter rejects foreign syscall architectures and is default-deny with a small x86_64 libc/Blood allowlist; socket, clone/fork, ptrace, mount, namespace creation, keyring and device-opening through ambient host paths are not available. No in-process dynamic plug-in loading.

Limits: 1 second wall/CPU, 128MiB address space, 1MiB file size, 1MiB writable tmpfs, 32 fds, core dumps disabled, max 16KiB output, stderr discarded; on failure or timeout the process group is killed and reaped, and bwrap's parent-death/PID namespace mechanism stops descendants. The host checks both request and response. There is no permission for arbitrary filesystem, network, clipboard, URL opening or process launching in API v1. Runtime setup failure (including old/absent bwrap, namespace policy, unsupported architecture, libc or filter failure) returns failure; **there is no unsandboxed fallback**, not even for trusted local source.

This is not a defense against kernel/bwrap/libc vulnerabilities, side channels, untrusted compiler binaries, malicious code already running as the same host user, or the user's explicit trust in local build source. Native third-party/unreviewed source distribution and automatic installation are deliberately out of scope. A production integration must first run the genuine live probe on the target distro/kernel and confirm the positive sample through that same sandbox; do not enable a production path based on fixture results alone.

## Verification

Run the native checks in [runtime/README.md](runtime/README.md). The original development reference tests remain as independent parity fixtures and require only Python's standard library. Run them without building or executing third-party source:

```sh
PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=. python3 -m unittest discover -s tests -v
```

After building the bundled known sample, run its trusted wire fixture explicitly:

```sh
PYTHONPATH=. python3 tests/sample.py "$HOME/.local/share/sangui/plugins/hello"
```

This checks Blood compilation, typed JSON, setting-dependent panel rendering and click responses, **not sandbox isolation**. For the original reference-host isolation test (not proof of the native path), run:

```sh
PYTHONPATH=. python3 tests/live_sandbox.py
```

Each actual isolation test compiles a small trusted C test fixture and checks only synthetic secrets, denied ambient paths/env/fds/sockets/fork, and read-only mounts through the actual launcher. A failure is not a pass. During development, the cloud Linux container denied bubblewrap's network namespace setup (`loopback: Failed to create NETLINK_ROUTE socket: Operation not permitted`); the launcher and live probe failed closed. The native runtime additionally observes that this container maps distro binaries to uid 65534 rather than uid 0, and refuses them at its ownership gate. Live isolation remains to be verified on CachyOS. The bundled Blood panel binary built and ran its wire fixture independently; the optional menu and Quick Run examples are provided as source.
