# Quick Run provider contract

Providers are Blood data and pure query functions. They make no network
requests, discover no executable scripts, and keep no query history. The UI
owns app/command search and platform activation.

- Call `runner_provider_registry(manifest)` when loading a user-controlled
  registry, not for each keypress. Passing an empty string loads built-ins.
- Call `runner_provider_query(registry, raw_text)` before folding or
  transliterating app search. If it returns None, continue the existing
  app/command search. Literal prefixes are lowercase and require a space for
  browser providers. A result has a stable provider `id`, a display `label`
  and planned `argv`. Do not launch on query, list construction or focus.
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
- Browser providers invoke `xdg-open` with one HTTPS URL. Google receives
  the query as UTF-8 percent-encoded text. ChatGPT opens its browser URL
  with the prompt parameter; handling is up to the website and sign-in state,
  not a ChatGPT API integration. No API key, account discovery, background
  calls, clipboard write, or local query logging. The entered query is sent
  to the browser/provider on activation and may enter browser history.

## Local registry format

The caller explicitly reads a user-edited local UTF-8 manifest and passes its
content to the registry. This format never fetches external manifests or runs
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

The Blood tests use a mock argv adapter; no tests launch a process or website.
