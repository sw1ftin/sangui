# Idle manager

Enable the idle manager in Settings → Security & Plugins → Idle manager to opt in on Hyprland. The default configuration does not perform any automatic session actions.

Set independent AC and battery timeouts in seconds (0 disables that action). Default AC lock/display-off/suspend values are 300/600/0; battery values are 180/300/0.

```ini
[idle]
enabled=false
ac_lock=300
ac_display=600
ac_suspend=0
battery_lock=180
battery_display=300
battery_suspend=0
```

The service uses the compositor's inhibitor-aware idle notifications and actual UPower power-source state. It requires an active local logind session, honors Caffeine and logind block inhibitors, and refuses automatic actions if required information is unavailable. Display-off and suspend also require confirmation from this manager's own Pulse Lock launch; an unsupported or unconfirmed locker is not treated as secure. Suspend additionally requires logind permission without interactive authorization. Activity restores display state only when this manager previously turned displays off.

No configuration is rewritten simply by running the service. Manual lock remains independent. This experimental backend requires Hyprland, a single Wayland seat, UPower and systemd-logind; other backends leave automatic actions unavailable. Test in a disposable session before enabling system actions. Native policy checks use inert dispatch; compositor DPMS, actual suspend and live PAM have not been verified.
