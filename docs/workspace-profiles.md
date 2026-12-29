# Workspace profiles

Workspace profiles are manual Sangui presentation snapshots: panel widget layout, padding/gap, the global wallpaper selection, and notification Do Not Disturb. They are separate from Linux users, compositor workspaces and the appearance identity profile.

Open Settings → Profile → Workspaces. Work, Gaming and Laptop create or select optional presets; they do not activate anything. **Save current** creates a saved snapshot, **Clone** copies the selected saved snapshot, and **Apply profile** is the only action that changes the active presentation. Names are unique and generated for new snapshots. Selection alone never writes configuration. The active profile's current presentation is captured when switching away, so layout edits made in normal Settings are retained. The currently active profile cannot be reapplied.

## Persistence and scope

The versioned, bounded `[workspace-profiles] state-v1` value contains stable numeric IDs, unique names, an active ID and only allowlisted presentation fields. The panel payload reuses the active widget schema and removes transient undo state. Profile names and payloads are validated in Blood, and native application validates supported local wallpaper and widget types again.

Native operations compare the observed presentation/profile state against a fresh configuration snapshot, preserve unrelated keys from that disk snapshot, then recheck the file immediately before one consistent, durable replacement. Invalid or stale configuration, unsupported widgets, invalid local wallpaper, malformed data or failed storage does not apply the requested live presentation. A storage error can leave publication uncertain after replacement; inspect the configuration before retrying. This check is not a lock against an unrelated editor that writes after the final comparison. Final-component symlinks and non-regular configuration files are rejected.

No profile action changes clipboard settings, notification daemon enablement, credentials, agent providers, plugin permission, power settings, compositor configuration or wallpaper-management consent. DND is applied only to the current shell notification session after the explicit successful switch. Existing per-output wallpaper/video preferences and palette settings remain independent; an output-specific selection can take precedence over the global wallpaper in a profile. Plugin and Weather widgets are refused in snapshots to avoid switching external-code/provider demand. There is no automatic profile activation, app launch, or background task.

## Verification

The native transaction fixture tests explicit save/preset/clone/apply, live DND intent, preservation of unrelated manual edits, and refusal of stale or malformed configuration. A separate native Settings fixture exercises the actual rendered page and action targets at standard and compact HiDPI sizes. All fixtures use disposable local configuration only. No account or network is accessed.
