# Session input edits

Settings → Input devices embeds the observed device report and a session-only
editor for supported global options. The standalone inspector remains read-only.

## Capability and scope

Hyprland v0.57.2 has a read-only `j/status` reply containing `configProvider`.
The tagged implementation registers `eval` only for the Lua config manager;
its IPC refresh path reapplies pointer and keyboard configurations. Sources:
[status](https://github.com/hyprwm/Hyprland/blob/v0.57.2/src/helpers/SystemInfo.cpp#L31-L65),
[eval and registration](https://github.com/hyprwm/Hyprland/blob/v0.57.2/src/ipc/s1/Commands.cpp).
The device list does not establish reliable per-device write/readback and
hardware capability. Unknown providers, missing or malformed options,
legacy paths without a verified capability, and Niri stay read-only.

First edit scope: global pointer sensitivity (-1..1), acceleration profile
(flat/adaptive, no default guess), natural scrolling; global touchpad tap,
disable while typing, natural scrolling, scroll factor (0.10..5.00),
clickfinger; global keyboard repeat rate (1..100 Hz) and delay (100..2000 ms).
For undo, a known old value must fall within the same supported domain;
non-representable old fractional values are unavailable. Configured layout
lists, XKB options, per-device overrides, device enable/disable, and raw
configuration are excluded. Existing keyboard cycling stays independent.

## Transaction contract

1. User explicitly chooses one proposed value. Obtain a fresh positive provider
   capability, same nonzero compositor identity, and typed current option.
2. Reject stale, unknown, out-of-domain or unchanged values. UI control changes
   alone must never issue an IPC write.
3. Transport uses an option-ID allowlist and fixed literal values
   only, no user-controlled text, command concatenation, arbitrary Lua, shell,
   retries, batched writes, or user configuration file access.
4. A single exact acknowledgment plus matching fresh typed observation from
   the same compositor is required to report observed success. No physical
   device effect is asserted. A lost/late ACK, stale identity, unknown or
   mismatched readback is an unknown result, never automatically retried.
5. Undo is explicit and available only for a prior verified observation, while
   a fresh comparison still matches that exact applied value in the same
   session. Comparison and write are not atomic in Hyprland IPC; a concurrent
   external change may race them. Never describe this as an atomic CAS or claim
   guaranteed rollback. Undo restores an observed effective value only; it cannot
   restore the compositor's default-versus-explicit provenance. Unknown results
   must require a refresh before further
   edits and must not expose automatic undo.

Apply and Undo write only session values; compositor reload/restart can reset
those values and per-device overrides may differ. The optional **Export value**
button is separate from Apply/Undo. Export is enabled only for the exact
currently observed value (or a verified Apply/Undo result). It checks the same
compositor identity, positive Lua capability and matching typed observation
again before writing. Observation and file export are separate steps, not an
atomic guarantee of the compositor value. It never writes a merely staged target. The generated
file preserves earlier explicitly exported options; an export of the same
option replaces only that option. Undo is session-only and does not change the
exported file; explicitly export the restored value if you want to update it.

### Optional persistent input config

The file is `${XDG_CONFIG_HOME:-$HOME/.config}/sangui/generated/input.lua`.
After your first export, review it and add a single `require` to your own
Hyprland Lua config, at the end of your input settings. For example, if your
home directory is `/home/jake` and your config root is the default:

```lua
require("/home/jake/.config/sangui/generated/input")
```

Substitute your actual absolute path (omit `.lua`). See the official
[Hyprland Lua module documentation](https://wiki.hypr.land/configuring/core/#using-multiple-configuration-files).
Sangui never edits your Hyprland config or requests a reload. Hyprland can
itself observe sourced-file changes; the displayed export status confirms
only the generated-file operation, not a loaded compositor setting. Reopen
the option after reload to observe its actual value. To opt out, remove the
manual require; if you manually edit this generated file, Sangui refuses to
overwrite it. Only canonical Sangui-created records are accepted. The writer
rejects symlinks, extra hardlinks, invalid values and unsafe ownership/modes,
uses a private temp file with atomic replacement, and synchronizes file and
directory. If a failure happens after publishing the file (for example during
directory synchronization), the file may already have changed; the UI reports
that the export was not confirmed, and you should inspect the generated file
before reopening the option. A concurrent same-UID modification cannot be ruled out absolutely.
No automatic shell commands, extra writes or retry.

## Development gate

Pure Blood policy verifies bounded values, stale/missing capability, exact
acknowledgment plus readback, failure and explicit conditional undo. An inert mock transport fixture counts reads and writes, proving the policy
requires zero writes for stale/unknown/no-op state and at most one write for
acknowledged, lost-ACK, missing and contradictory result scenarios. The private native wire adapter is tested with preconnected AF_UNIX fixture
sockets. The production endpoint supplies only verified compositor sockets. Every request checks same UID, peer PID and
process start ticks, uses one total monotonic deadline, strictly parses the
known Lua provider and dotted typed option response (no duplicate/legacy
fields), performs at most one fixed typed literal write, and requires exact ACK
plus fresh status and value. Tests include real different peer process, stale
preflight, unknown provider, duplicate/malformed fields, non-representable old
values, positive float/bool/enum/integer cases, delayed preflight/write/readback,
negative ACK and contradictory observation. A late reply cannot justify retry;
no automatic undo is performed. The fixture factory must not block. The production controller uses bounded
async work and one explicitly presented staged value, serialized by operation
epoch. Input actions require current presented state; leaving an unstaged or
staged form cancels it. An already explicitly submitted transaction may finish
after the window closes. No real device mutation in tests.

## Verified endpoint boundary

The endpoint adapter opens only the active environment's exact Hyprland runtime socket, not an inherited descriptor or a scanned socket. It requires an absolute clean runtime path, every runtime path component opened without following symlinks, owned private runtime directory and owned non-symlink subdirectories/socket, same UID, stable socket identity before/after bounded nonblocking connection, and the wire adapter's peer PID/start-time identity. A private per-user runtime lock serializes each observation or edit transaction. The endpoint itself does not open configuration files. Niri and inherited Wayland descriptors remain unavailable.

The endpoint fixture uses a temporary named socket and a synthetic typed responder. A local environment that denies named Unix sockets skips that positive fixture explicitly; CI explicitly sets `SANGUI_REQUIRE_INPUT_ENDPOINT=1` and fails on denial even when the runner clears its environment. Path validation and the existing private socketpair wire tests still run locally. The endpoint fixture also checks contention, deadline, and replacement of a socket at the same path before a second request. The fixed typed endpoint and staged controller are independently reviewed.
