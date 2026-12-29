# Session input edits (test-only policy checkpoint)

The existing Input inspector is read-only. This checkpoint does not add a live
mutation entrypoint, host linking, or change settings navigation.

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

## Inert transaction contract

1. User explicitly chooses one proposed value. Obtain a fresh positive provider
   capability, same nonzero compositor identity, and typed current option.
2. Reject stale, unknown, out-of-domain or unchanged values. UI control changes
   alone must never issue an IPC write.
3. Future transport must use an option-ID allowlist and fixed literal values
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

No configuration files are written; runtime values can reset with compositor
reload or restart and per-device overrides may still differ. Optional durable
settings would require a separately reviewed generated include that the user
manually sources, never rewriting an existing compositor config.

## Development gate

Pure Blood policy verifies bounded values, stale/missing capability, exact
acknowledgment plus readback, failure and explicit conditional undo. An inert mock transport fixture counts reads and writes, proving the policy
requires zero writes for stale/unknown/no-op state and at most one write for
acknowledged, lost-ACK, missing and contradictory result scenarios. A separate C adapter under `tests/` now exercises the actual socket framing
with private, preconnected AF_UNIX fixture sockets only. It has no endpoint
lookup, FFI, or production link. Every request checks same UID, peer PID and
process start ticks, uses one total monotonic deadline, strictly parses the
known Lua provider and dotted typed option response (no duplicate/legacy
fields), performs at most one fixed typed literal write, and requires exact ACK
plus fresh status and value. Tests include real different peer process, stale
preflight, unknown provider, duplicate/malformed fields, non-representable old
values, positive float/bool/enum/integer cases, delayed preflight/write/readback,
negative ACK and contradictory observation. A late reply cannot justify retry;
no automatic undo is performed. The fixture factory must not block; production
endpoint connection, controller serialization, and reviewer approval are still
required separately. Production wiring requires independent
review, exact latest-base native previews and unaffected parity, all three
Linux CI jobs and strict release gate. No real device mutation in tests.

## Expected endpoint fixture

The test-only endpoint adapter opens only the active environment's exact Hyprland runtime socket, not an inherited descriptor or a scanned socket. It requires an absolute clean runtime path, every runtime path component opened without following symlinks, owned private runtime directory and owned non-symlink subdirectories/socket, same UID, stable socket identity before/after bounded nonblocking connection, and the wire adapter's peer PID/start-time identity. A private per-user runtime lock serializes each observation or edit transaction. No configuration files are opened. Niri and inherited Wayland descriptors remain unavailable.

The endpoint fixture uses a temporary named socket and a synthetic typed responder. A local environment that denies named Unix sockets skips that positive fixture explicitly; CI explicitly sets `SANGUI_REQUIRE_INPUT_ENDPOINT=1` and fails on denial even when the runner clears its environment. Path validation and the existing private socketpair wire tests still run locally. The endpoint fixture also checks contention, deadline, and replacement of a socket at the same path before a second request. Production linking remains disabled pending independent review.
