# Start Home

Start Home is a compact, local app and places menu, distinct from Quick Run. Quick Run remains its own keyboard-driven command/provider surface; the Start search field enters the existing app-only catalog/search view. Start never executes an arbitrary command or a network provider.

## State and persistence

`home_config`, `home_config_text`, `home_history_load`, and `home_history_text` own their text schema. Store the configuration in `$XDG_CONFIG_HOME/sangui/start-home.ini` (fallback `~/.config/sangui/start-home.ini`):

```ini
sections=apps,recent,places
history=off
```

Recognized ordered section keys: `apps`, `recent`, `frequent`, `folders`, `places`. Omission hides a section; Places are a compact optional footer strip immediately after the intrinsic-width local profile; general Settings and Power remain together on the right. Configured folders appear directly in the app grid, not a separate category row. Empty sections are valid; unknown/duplicate keys are ignored. History is local-only and off by default. The profile button opens actual Profile settings (local nickname/avatar); right-click the adjacent Settings gear for Start preferences with section visibility/order, an explicit local use-history switch, and Clear history. Keep this independent of taskbar pins and existing Start app aliases/hidden/folder settings.

History is at `$XDG_STATE_HOME/sangui/start-history.tsv` (fallback `~/.local/state/sangui/start-history.tsv`), mode 0600 in a private directory. Each row is raw case-preserved canonical desktop ID, tab, launch count, newline, in latest-first order. No timestamps, paths, filenames, search strings, user names, commands, or network requests. Bound to 128 entries and 1,000,000 uses per ID. Write atomically on successful launches from Sangui only. Successful desktop-app starts from Start or Quick Run only; no provider or command tracking. No desktop-wide tracking, no reading recent documents, no periodic writes. On clear or opt-out immediately clear the vector and unlink the history file, including on loading with history disabled. Do not retain disabled history in backups. Reject invalid, missing, duplicate, hidden IDs and do not resurrect history on re-enable.

## Native behavior (Blood-first)

- Opens a logical 480px-wide, content-height popup, clamps dimensions to the output and preserve existing popup anchoring; `home_cells` bounds all interactive rectangles. Draw via `home_draw`, which uses existing `ShmHost` logical Cairo surface roles; no new native dependency. Existing `preview_scaled` supports 2x. On sub-180x160 output the popup is clamped to output and valid logical bounds.
- Build `Vec<HomeApp>` from the same **visible Start catalog** as the existing `app_eligible` filter, using raw case-preserved desktop IDs (not folded `catalog_record` IDs), alias/custom title, XDG category and configured folder. A row index lives only for that catalog snapshot. Duplicate canonical IDs are filtered; taskbar pins are not read or mutated. Refresh after desktop entry/config changes, prune history. Host overlays real desktop icons in the existing Cairo renderer (`icon_draw` and `icon_override`) centered above compact app labels, or beside text in search/history lists; the default app grid contains up to three rows, with configured folders rendered as miniature cached app thumbnails. Default Places use their individual semantic pack roles, independently overridable in Settings → Appearance → Shell icons; custom entries use selected application/XDG theme icons or local files. The default has no solid card per item. Local settings and desktop hidden entries take precedence over recent/frequent lists; existing normalized name/query matching remains authoritative for search.
- Use the exact rendered `home_cells` for mouse/keyboard activation. A `HOME_SEARCH` click or typing routes to the existing Start catalog with app-only search; preserve the text-input/caret/revision semantics. `HOME_BROWSE` index 1..5 means section list (`HOME_GRID` opens existing all-apps grid, including all pages; recent/most used enumerate ranked IDs; folders list existing folder/category names; places list all existing shortcuts). `index>=1000` selects the app's folder/category key from that frame. `HOME_LAUNCH` indexes the snapshot, revalidate current visible canonical ID and call existing desktop launcher, then `home_record` only when successful. Reconcile aliases by canonical ID, not display name. `HOME_PLACE` indexes the current ordered Places snapshot; the separate gear opens general settings. Resolve dirs via GLib/XDG user dirs, disable missing/unavailable targets rather than guessing; Settings opens native Sangui settings. No shell-text execution.
- `HOME_SCROLL` index is signed logical delta; rebuild cells with updated scroll and clamp. Wheel/keyboard scrolling uses the same logical coordinates; a fixed footer never moves. Existing catalog is still available from the header regardless of section visibility. On small screens sections have an icon-only View all route, so truncated rows never make content permanently inaccessible. Recent and Most used are deduplicated when both are shown.
- `HOME_SESSION` 0 opens Profile settings; the single footer power button shows Lock, Log out, Shut down and Restart. Lock requires configured preflight; logout/shutdown/restart require explicit matching confirmation. Unsupported logind actions are disabled. Route through `home_select` and never dispatch a destructive session action from the initial click. On a nonzero pending value render `home_confirmation` instead of home cells, route only those controls, and clear pending on Escape, focus loss or close. Only matching `HOME_CONFIRM` yields the destructive action. Host may expose restart/suspend in a dedicated power menu using identical confirm/cancel semantics; no auto-suspend/logout. Check current compositor/logind support and report errors instead of claiming success.
- `home_preview(path,width,height,scale,pending)` is a deterministic native fixture with generic fictional app IDs. Wire as a CLI preview hook if desired; the full shell integration also supplies `--start-home-native-fixture SCALE OUTPUT.png` for tests with an isolated synthetic XDG catalog. Preview paths never change user state.

Verification: `blood test -k start`, `python3 tests/start_home.py ./sangui`. The latter checks actual native aliases, raw desktop IDs, hidden app exclusion and 1x/2x icon rendering using a synthetic XDG catalog. Session actions are never invoked by headless tests.

## Footer Places configuration

The shared `config.ini` stores `[start] places_enabled=true`, with an ordered semicolon-delimited `places=home;downloads;documents;`. Custom stable IDs start with `custom-`, and `[start-place:custom-project]` stores `label`, `path` (absolute existing local directory, not URI), and `icon` (theme name or explicit local file). The setter validates and appends a new ID up to 12, and removal/order are independent of taskbar pins. Older explicit `sections=` omission still disables Places unless the new key is set. The compact strip overflows to a pageable Places list on narrow outputs; no command or URI is executed, only a typed local GFile URI passed to the configured directory handler upon explicit click. Terminal handlers are rejected; a registered FileManager is used as fallback, otherwise the UI reports an error.

Folder expansion and collapse retain the same layer surface and use compositor frame callbacks with the existing motion preference. Back/Esc restores the original grid focus; reduced motion is immediate. The taskbar pin list remains independent.

All Apps uses continuous clipped logical-pixel scrolling: wheel/touchpad, draggable scrollbar, focused keyboard arrows and Page Up/Down/Home/End. Only visible rows are drawn; hit-testing uses the last rendered offset and rejects a click if the item moved between press and release. Compositor frame callbacks animate the short scroll; reduced motion is immediate.

### Arrange Home apps

Drag an app or folder to another grid cell to reorder. Drag an app over the
center of another app to create a folder, or onto the center of a folder to
move it in. The preview labels the intended action; release outside the grid
or press Escape to cancel. A normal click still opens the app or folder.

Keyboard: focus a grid cell with the arrow keys, use Ctrl+Space to pick it up,
then arrows to choose the destination. Enter drops in that slot, Ctrl+Enter
creates a folder or moves an app into a folder, Escape cancels. Start's
`[start] app_order` stores typed `a:<desktop ID>` / `f:<folder key>` entries;
newly discovered apps append after that order. Existing `[folders]` membership
is retained, and taskbar pins remain separate. Only a deliberate accepted drop
writes config.

### Blood layout ABI

Start's All Apps/search legacy renderer and geometry, keyboard navigation,
scrollbar calculations and drag/order permutation are owned by Blood in
`src/launcher/start/start_grid.blood` and `src/launcher/start/start_grid_live.blood`. C consumes the same
geometry through a scalar/slice ABI for Wayland pointer events and retains
native Cairo text/icon primitives, GIO catalogue/launch and atomic
configuration persistence. Standalone native transport fixtures can link this
same Blood policy rather than duplicate it:

```sh
sh tests/build_blood_test_abi.sh /tmp/libsangui-blood-abi.a
cc tests/start_scroll_test.c /tmp/libsangui-blood-abi.a -lm -pthread -ldl -o /tmp/start-scroll-test
/tmp/start-scroll-test
```

Append that library and `-lm -pthread -ldl` to native host fixture links.
