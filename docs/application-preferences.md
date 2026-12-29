# Applications

Settings → Launcher → Startup apps manages XDG Autostart entries for the current user. Add an installed application or toggle a listed entry; Sangui does not launch it when you save. Existing entries not managed by Sangui are read-only. System entries can be disabled through a user-local Hidden override and restored without changing system files. Changes take effect at the next login in sessions with an XDG Autostart implementation.

Settings → Launcher → Default applications selects installed handlers compatible with each displayed MIME group. Sangui preserves unrelated associations and existing fallbacks in the user-local MIME applications list. A conflicting desktop-specific override is not replaced. Terminal preferences use the optional xdg-terminal-exec convention and remain read-only when the tool is unavailable. No application is launched when choosing a default.
