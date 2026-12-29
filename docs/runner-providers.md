# Quick Run provider contract

Google search is an optional Quick Run action, off by default. Enable it in Settings → Launcher → General, type `g <query>`, and explicitly select the row or press Enter. No website opens during typing, selection changes or preview rendering. The provider model is Blood; the native adapter only executes validated argv.

- The bounded registry is resolved against the current raw query and configuration. Passing an empty manifest loads the built-in definitions, which still require explicit opt-in.
- Call `runner_provider_query(registry, raw_text)` before folding or
  transliterating app search. If it returns None, continue the existing
  app/command search. Literal prefixes are lowercase and require a space for
  browser providers. A result has a stable provider `id`, a display `label`
  and planned `argv`. Do not launch anything on query, list construction or focus.
- On actual click/Enter activation of the visible selected row, call
  `runner_provider_select(registry, current_raw_text, row.id, true)`.
  Invalidate the selected row when text or registry changes; resolve again
  against current state. On Escape, focus loss or navigation never activate.
- Dispatch returned argv using the existing native asynchronous process API,
  e.g. `g_spawn_async` with `G_SPAWN_SEARCH_PATH`. Do not join arguments or
  pass them through a shell/command parser. `runner_provider_pack_argv`
  optionally provides bounded NUL-delimited arguments for a length-aware
  FFI transport (empty result means invalid). Native side must validate the
  span, final NUL and argument count, then build argv with NULL terminator.
  Only use this transport after explicit selection.
- Google opens an HTTPS search URL with the explicitly selected query encoded as UTF-8. Queries may enter browser history; no query is transmitted by Sangui itself.

## Local registry format

The shell reads a user-edited local UTF-8 `$XDG_CONFIG_HOME/sangui/runner-providers.tsv` manifest and passes its content to the registry. Provider IDs can be disabled independently with booleans in `[runner-providers]`; the built-in Google provider has a graphical toggle. All provider IDs default to false unless explicitly enabled. This format never fetches external manifests or runs
plugin installers. No script is executed at load time. Use one tab-separated
record per line. Blank/invalid lines are ignored, duplicate IDs and prefixes
keep the earlier valid definition, and limits are 16 KiB manifest, 32 total
providers, 32-byte lowercase ASCII IDs/prefixes and 128-byte labels.

```text
docs	docs	Search Docs in browser	url	https://example.org/search?q=
files	:files	Open file manager	exec	/usr/bin/nautilus	/home/user/My Files
```

A browser provider requires an HTTPS URL with an ASCII hostname, a slash
after the hostname and a final `?q=` or `&q=`. Incoming query bytes are
percent-encoded, not interpolated into argv or the network host. A local
action requires the literal trigger `:id` and an explicitly configured
absolute executable in /usr/bin or /bin plus zero or more fixed argv fields.
It accepts no query arguments, shell substitutions, pipes, aliases or glob
expansion; common shells and privilege launchers are rejected. Local actions
run with the user's own privileges, so only register commands the user trusts
(including their configured arguments). This is not a process sandbox.

Blood tests use a pure mock argv adapter; `tests/runner_providers.py` additionally runs the actual native activation path with a temporary fake `xdg-open` executable. No website is used.

## Contextual results

Quick Run also ranks real Sangui Settings entries alongside applications. Type a setting name or a common Russian keyword (for example `звук`, `zvuk`, `wallpaper`), optionally using `settings ` or `настройки ` first. Select the result to open the corresponding Settings section, never to change its value. Exact application/alias matches retain priority, and typing does not launch anything.

When Calculator or Unit converter is enabled, a complete expression like `2+3*4` or conversion like `1 km to m` also appears without a prefix. Bare numbers, unfinished expressions and invalid conversions do not create calculator rows. Select the row to copy its result. File, window, emoji, network and command actions still require their explicit triggers; they are not inferred from arbitrary text.

## Built-in offline actions

Enable individual actions in **Settings → Launcher → General**. They are off by default. Type the prefix and select a result (Enter or left click); typing, navigation and preview rendering never perform the action.

| Prefix | Example | Action |
| --- | --- | --- |
| `calc` | `calc -(2+3) * .5` | Copy the bounded decimal result |
| `unit` | `unit 1 km to m` | Copy the numeric result and target unit |
| `emoji` | `emoji сердце` | Copy one of up to seven curated emoji |
| `win` | `win browser` | Focus a currently known Hyprland window |
| `file` | `file report` | Open a matching local file or folder |

Calculator supports decimals, parentheses, unary signs and `+ - * /`, not code, variables, exponent syntax or shell evaluation. Input, nesting and numeric magnitude are bounded; division by zero is invalid. Conversions support compatible length, weight, time and temperature units (for example `mm`, `cm`, `m`, `km`, `in`, `ft`, `yd`, `mi`, `mg`, `g`, `kg`, `oz`, `lb`, `ms`, `s`, `min`, `h`, `d`, `C`, `F`, `K`). Clipboard actions require optional **wl-clipboard**; emoji glyphs use an installed emoji font, with an icon/name fallback otherwise.

File search requires selecting **File search folder** (or setting `[runner-providers] file-root=/absolute/folder`). No home-wide/default scope, recursion, file-content reads or background scanning. The first 2,048 directory entries are inspected once per Quick Run session; at most seven matches are shown. Hidden entries, symbolic links, executable files, desktop launchers and special files are excluded; the selected path is checked again before `xdg-open`. Use a local folder rather than a remote mount. Window search uses the shell's current Hyprland task snapshot. Selection is accepted only for an actually painted result with the same query, task revision and address; pending compositor events are drained before focusing. If the selected window disappeared or results changed, refresh and select again. An unsuccessful compositor snapshot clears available window search results until a new snapshot succeeds. No network request is made by these built-ins.

`python3 tests/local_runner.py ./sangui` exercises the real renderer and selection path using inert `wl-copy`/`xdg-open` fixtures, including disabled defaults, invalid expressions, scope exclusion and synthetic window data.
