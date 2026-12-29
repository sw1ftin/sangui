# Settings organization

Settings has eight task-oriented sections. Existing configuration keys retain
their meanings and persistence paths; navigation does not change settings.
Search is local and case-insensitive, accepts several keywords, shows section
and page context, and opens the corresponding page/row. Search opens technical
controls when necessary, without changing their values. Wide windows use a
sidebar; narrow windows use a section selector instead of ten tiny tabs.
Tab changes subsection, Ctrl+F searches, arrows select, Enter activates, and
Space expands the Advanced group. Escape cancels editing/search first.

## Inventory

The original page IDs continue to identify the relevant implementation and
legacy fixture paths. The old General preference page is kept as a compatibility
route, not a second visible navigation category.

| Previous control / action | New section / subsection | New ordering and dependency |
|---|---|---|
| Panel constructor, add/remove, drag zones, Undo, selected widget properties (size, minimum size, gap, alignment, mode, clock/date and device OSD) | Panel & Displays / Designer | Layout first, then library, then selected widget inspector |
| Theme color source; select saved themes/swatches | Appearance / Themes | Source first, then theme options; selecting a theme returns to explicit theme source |
| Menu background; animations | Appearance / Style | Background then motion |
| Panel labels; dock alignment | Panel & Displays / Behavior | Primary controls first |
| Panel padding; widget gap; window preview delay | Panel & Displays / Behavior | Advanced: spacing before interaction delay |
| Quick Run position; Start grid rows | Launcher / General | Primary placement; 3 or 4 Home rows (default 3) |
| Google search provider | Launcher / General | Optional web action after placement; launches only after choosing a result |
| Keyboard layout indicator (full, short, flag) | Panel & Displays / Language | Three labeled choices with examples |
| Visible/hidden tray and drag organization | Panel & Displays / Tray | Counts then Manage tray icons |
| Display selection / all-display panel | Panel & Displays / Displays | Primary connector and all-displays toggle; saved connector retained on fallback |
| Transparency preset; panel/start/runner/settings/tray opacity | Appearance / Transparency | Preset first, then independent surface overrides |
| Wallpaper preview/selection; enable managed desktop wallpaper; color source | Appearance / Wallpaper | Preview, selection, enable, color source |
| Auto-export compositor theme and explicit export action | Appearance / Wallpaper / Advanced | Opt-in before one-time export; no overwrite of compositor configuration |
| Video output, local file, enable video; poster, hardware decode, retry | Appearance / Wallpaper / Video | Choose target and file before enabling, optional technical controls under Advanced; unavailable without named output |
| Clipboard history | Tools & Services / Services | Opt-in, privacy notice, disabling clears history |
| Notification daemon | Tools & Services / Services | Opt-in with live service status; history in RAM |
| Device OSD | Tools & Services / Services | Direct feedback toggle first; also reachable in widget inspector |
| Include cursor; after capture; copy direct captures; directory; PNG format | Tools & Services / Screenshots | Capture choices first, export destinations after, file format passive |
| Start lock action; keyboard layout on lock | Security & Plugins / Lock screen | Enable only with existing optional locker/PAM gate, then input behavior |
| Lock clock, date, alignment, background | Security & Plugins / Lock screen | Common display choices together |
| Lock wallpaper dim/blur; motion; duration | Security & Plugins / Lock screen / Advanced | Background controls unavailable for solid, duration unavailable with motion off; stored values retained |
| Local widget plugins | Security & Plugins / Plugins | Existing opt-in module list; plugin manager backend may extend this page |
| Google Calendar & Tasks | Tools & Services / Google sync | Optional account connection; explicit authorization for each read/write scope |
| Weather forecast | Tools & Services / Weather | Opt-in widget, network permission, then explicit city selection |
| Workspace profiles | Profile / Workspaces | Explicit save, clone or apply; layout, wallpaper and Do Not Disturb only |
| Optional display name, avatar and lock greeting | Profile | Appearance-only preview, editable values, separate explicit lock opt-in |
| Start Places enable, reorder, edit custom shortcut, remove, restore built-ins, add local directory | Launcher / Places | Enable first, then independently ordered shortcuts; removal never deletes a file |

Profile uses `[profile]` keys `display_name`, `avatar_path`, and
`lock_greeting`, with optional `avatar_animated` and `avatar_source` for imported media. Defaults are empty/empty/off. Display names have at most
64 Unicode characters and 128 UTF-8 bytes, without control or format
characters. Avatar images are explicitly selected local regular PNG/JPEG
files (maximum 8 MiB and 2048×2048 pixels), checked on a bounded descriptor
before decode. No account lookup, network fetch, or PAM identity change.
Invalid or missing images are shown as a neutral avatar. Clear a text field
and confirm with Enter to remove its value. The lockscreen only uses these
values when its greeting opt-in is enabled.

Places uses the launcher-owned `[start]` ordered ID list and per-shortcut
`[start-place:<id>]` data. A custom shortcut accepts a label, existing
absolute local directory and optional icon name/path; no command is run.
The page preserves saved choices when the strip is disabled and rejects
stale row identities before reordering/deleting. Restore adds missing built-in
shortcuts instead of replacing custom ones. A native backend absent at build
time is explicitly unavailable rather than a simulated control.

## File and folder selection

The file chooser preference lives in Tools & Services, defaulting to the
desktop's XDG Desktop Portal dialog. The optional Sangui picker has the same
selected/cancelled/unavailable/error result contract and does not request
continuous frames while idle. There is no automatic second dialog on
cancellation. `[file-picker] provider=portal` (or `sangui`) persists this
choice. Existing text fields stay editable. The compact folder icon on a
path row chooses the appropriate local file or directory; Ctrl+O opens it
from the selected Settings row. Choosing a custom static image adds it to
the saved background/wallpaper choices. It must be a regular local PNG,
JPEG or WebP under 64 MiB with at most 16 million pixels. Avatar bounds are
unchanged. No network URI, executable action or implicit profile linking.

| Setting | Chooser type |
|---|---|
| Profile avatar | PNG/JPEG, GIF, MP4/MOV, WebM/MKV |
| Menu background / static desktop wallpaper | Local image |
| Video wallpaper | Local video |
| Video poster | Local image |
| Screenshot save directory | Directory |
| Start Places custom directory | Directory; draft until Save |
| Start Places icon | Local icon image; theme name remains editable |

Results are applied only once to the page/output/form that launched the
request. Navigation or closing Settings cancels the request and ignores any
late response. A portal failure is displayed explicitly and leaves the
existing value unchanged. Other application surfaces use the same common
chooser contract.

Animated avatars accept local GIF, MP4/MOV and WebM/MKV up to 8 MiB. An explicit asynchronous import needs optional FFmpeg and creates a silent 96-pixel, 12 fps loop of the first two seconds. The shell and lockscreen render only the bounded local PNG atlas; Reduced/Off motion uses the first frame and hidden avatars do not redraw. Choose a PNG/JPEG or clear the avatar to remove the imported loop.
