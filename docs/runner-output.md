# Quick Run output selection

The `sangui runner` command samples Hyprland's global cursor position once, then selects the matching current logical Wayland output. Negative origins and mixed scales use the compositor's logical rectangles, not raw pixel sizes. In an overlap, prefer the focused output, then the primary output, then stable registry order. If cursor data or logical geometry is unavailable, choose the focused output, then primary. Panel clicks retain their original panel screen. No background cursor polling or coordinate persistence.

A hotkey uses explicit output affinity even when that output has no Sangui panel. The existing top/center/bottom placement and fixed input geometry use the destination screen height. A repeated hotkey closes the same output's runner; when the cursor moves to another output it replaces the previous popup. Removed output generations are rejected rather than reused.

Tests select both mixed-scale logical outputs via the production native entrypoint with fixture-only cursor coordinates, actual Wayland socketpairs and real layer requests/buffers. No physical Hyprland session is used by these tests.

An output's current connector identity is checked again on the popup's own
connection when available, so reuse of a removed numeric global cannot silently
retarget a pending launch to a different display.
