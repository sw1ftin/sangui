# Pulse Lock on multiple displays

By default every attached display receives a secure lock surface and shows the same masked password count, layout, and status. Configure presentation under **Settings → Displays → Pulse Lock**:

- **Mirror on all:** the normal Pulse Lock controls appear on every display.
- **Primary only:** only one display shows controls; secondary displays show the wallpaper and centered clock, or the wallpaper alone. The secondary-display choice is retained while mirror mode is active and only changes presentation in Primary only mode.

The configured panel primary display is preferred before keyboard focus is assigned. Wayland's `ext-session-lock-v1` compositor owns keyboard focus: if it selects another locked display, unlock controls follow that visible focus, rather than accepting a password into a hidden field. If the preferred output is absent, the lowest available configured surface ID is a deterministic fallback until focus is assigned. Focus changes and output hotplug do not leave other outputs uncovered. Every output uses the same opaque RGB24 lock surface and existing compositor-confirmed lock/unlock lifecycle; the authentication worker and secret policy are unchanged.

The optional INI keys are:

```ini
[panel]
primary-output=DP-2
[lockscreen]
output-mode=mirrored
secondary-output=clock
```

Available values are `mirrored` or `primary`, and `clock` or `wallpaper`. Invalid values fall back to mirrored/clock. The focus-follow exception is intentional: a lock client cannot safely force the compositor's keyboard focus to a specified monitor.

The mock compositor test uses two named real Wayland outputs (1× and 2×), inert fixture-only authentication, focus handoff and hotplug. No physical session, actual credentials or PAM authorization are involved. A physical compositor smoke test is still required before relying on optional primary-only presentation.
