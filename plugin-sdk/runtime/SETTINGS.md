# Sangui's Security & Plugins page

Build the pinned native companion once, next to the shell binary. No runtime Python process, no plugin compiler on shell startup.

```sh
# from Sangui checkout, with Blood 0.0.28 installed
(cd plugin-sdk/runtime && BLOOD_JOBS=1 blood build --release --frozen -o ../../sangui-plugin-host)
```

For system packaging, install the trusted `sangui-plugin-host` in the same directory as the resolved shell executable. The native Settings adapter does not search PATH or invoke a shell; an absent/untrusted companion disables the UI. It never uses the selected plugin directory's executable as a host.

Build only your own reviewed plugin source using the existing SDK trusted-local-source installer, then Settings → Security & Plugins → Plugins & permissions → Import local → select its built `manifest.json`. The UI shows exact manifest/artifact SHA-256 and declared capabilities before import. Import copies only the managed build, defaults OFF, and rechecks both fingerprints. Source files are not changed, discovered code is not executed, and the original build is never deleted. Enable opens a per-capability approval review; all checkboxes begin OFF. Cancel changes nothing. The native host repeats the actual synthetic sandbox probe and validates hashes and grants on enable and invocation; a missing/failed probe prevents activation. Existing approvals can be revoked while the sandbox is unavailable. Removal requires confirmation and only deletes the managed copy.

On a supported target with positive isolation:
- Panel widget: select an enabled plugin with the panel.widget grant, choose Preview to explicitly render its default settings. Pin widget explicitly renders and adds a stable `plugin:<id>` instance in the existing panel config. The label is bounded plain text; the panel click invokes the typed widget.click event through the same sandbox. Session text is not persisted; the instance is hidden after restart/reload until you explicitly Pin again, avoiding automatic third-party execution. Disabling/removing or changing grants revokes the active session contribution.
- Actions: select an enabled plugin with commands or menu.items grants. Commands are bounded labels/IDs, never executable strings. Clicking a displayed command uses the selected ID, exact displayed list hash and manifest/artifact/grant identity; the companion repeats validation and re-queries the list. Only identical prior contribution and current approval authorize the plugin command event. Menu-only grants display plain menu labels. Command results are plain text. There is no host command exec grant.
- Quick Run permission is represented in the review, but direct Quick Run UI dispatch and per-plugin editable settings are not wired here; SDK/runtime still validate them. No raw search query is sent to plugins automatically.

Old `plugins/*.ini` command plugins are deliberately inert. Their command lines are never executed. Migrate to a reviewed Blood build instead.

Verification: the native Settings controller and stable plugin instance fixtures use synthetic local directories; the actual machine protocol rejects hash mismatches and both enable and invocation when cloud sandbox isolation fails. Positive runtime interaction is conditional on the real CachyOS probe, not simulated activation. See runtime README and manager guide.
