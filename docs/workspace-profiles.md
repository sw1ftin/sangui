# Workspace profiles

Profiles group Sangui's panel layout, panel spacing, wallpaper selection and notification DND. They do not represent Linux users or compositor workspaces.

The model is stored independently of the appearance identity profile and global service settings. It supports explicit create-from-current, clone, rename, edit, delete and switch. Work, Gaming and Laptop presets are optional starting points, not defaults silently applied to an existing installation. Gaming has DND and a compact panel; Work includes media; Laptop includes network and controls.

## Persistence contract

The versioned, bounded `[workspace-profiles] state-v1` value contains stable numeric IDs, unique names, an active ID and only allowlisted presentation fields. The panel payload reuses the active widget schema and removes its transient undo state. Plugin widgets are refused in snapshots; profiles cannot select external code or enable any service.

The later native integration must read and validate an entire candidate before mutation:

1. Capture the canonical current panel and appearance, without changing global service preferences.
2. Prepare a switch, preserving the previous profile's current presentation when switching to another profile. The pure Blood operation never mutates its input.
3. Validate a selected local wallpaper using the existing native local-image checks. Missing, invalid or symlink paths must fail without modifying state.
4. Save the new profile state and selected presentation values in one atomic configuration replacement. Validate that the source configuration did not change since preparation; never overwrite unrelated manual edits.
5. Apply the committed panel, wallpaper and DND to the live shell only after successful storage. A failed write must leave configuration and runtime untouched.

Do not change clipboard recording, notification daemon enablement, agent providers, credentials, plugin permissions, power profiles, wallpaper-management opt-in, theme export or compositor configuration. DND is a presentation preference only and must not enable notifications. Preserve original configuration on malformed or unsupported data; never rewrite it on startup. A profile containing a plugin widget cannot be applied or captured until the user removes that widget from the explicit profile layout. Delete an active profile only after selecting another.

This branch implements the standalone Blood model and tests; runtime, settings controls and native persistence wiring remain a separate integration step.
