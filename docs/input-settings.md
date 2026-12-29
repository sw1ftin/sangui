# Input settings

Settings → Input devices reads observed compositor metadata. Global options can
be staged individually, then applied explicitly only when a supported Lua
configuration provider and the original compositor session are verified. No
configuration files are modified. Per-device reports and configured keyboard
layouts are read-only.

Apply performs a fresh typed preflight and exact readback. Undo is available
only after a verified change and checks that the current value still matches
what was applied. A stale or unknown result requires Refresh; Sangui does not
retry the write or assume it succeeded. Leaving a staged form discards it.
An already submitted Apply or Undo may finish after Settings closes; reopening
reads the current compositor state. Session settings can be lost when the
compositor reloads or restarts.
