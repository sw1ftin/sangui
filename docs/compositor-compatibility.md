# Compositor adapters

Sangui's Niri IPC adapter consumes the compositor's JSON event stream. It tracks workspace IDs and per-output active workspaces, task titles/app IDs, focused window and keyboard layout. Window focus and close use the exact current Niri window ID, and keyboard layout switching uses the native action. Unknown window IDs, malformed snapshots and lost IPC are not used to dispatch actions.

Niri task identity is distinct from Hyprland addresses. Quick Run uses the focused output fallback when global cursor coordinates are unavailable. Compositor-specific overview capture, input editing, shortcuts inspection and monitor sleep actions remain unavailable on Niri unless independently implemented and tested. Wayland features depend on the compositor advertising the required protocols.

The IPC fixture runs with private synthetic sockets. It is not a real-compositor certification.
