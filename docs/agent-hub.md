# Agent Hub (optional)

Enable **Agent Hub** in the panel constructor; it is off by default. Its button opens an opaque, native side drawer on the output containing the panel, without reserving desktop space. The drawer slides in over 140 ms (instant if motion is disabled). Opening from a panel button follows that button’s side on its output, with centered buttons choosing the right edge. The separately saved left/right preference applies to standalone CLI openings. Escape, the close control, or compositor focus loss dismiss the drawer and stop the managed agent. The `agent-hub` CLI opens it on the compositor-selected output; the old `agent-hub-window` command is retained as an alias.

## Setup once, chat later

Select one of the agent profiles in the first selector, then open Settings and enter an existing absolute project directory and launch argv (JSON array). The default argv for each of the first seven profiles is prefilled; five custom profile slots are available. Save the profile, then click Connect. On later opens the selected profile, directory, and argv are remembered; no agent launches or reconnects until you explicitly click Connect. Changing profile while connected stops the current agent; saving edits disconnects because the running process still uses the former configuration. You may then connect to the newly selected profile.

The second selector displays the **provider/model advertised by the connected agent** after a session is established. Select a model to send the negotiated ACP request; it is not a fabricated provider catalog. Search matches model ID or display name (ASCII case-insensitive). If the agent does not expose a model selector, its own configuration remains authoritative. Select a new session (`+`), `Sessions` for the agent-provided titles and IDs, or `Open ID` where loading/resuming is supported. Selecting a listed session uses the directory that the agent returned for that session. The session list is paginated, including the agent's cursor when supplied.

## Installed agent presets

| Preset | Installed command | Upstream reference |
| --- | --- | --- |
| OpenCode | `opencode acp` | [OpenCode ACP](https://opencode.ai/docs/cli/acp/) |
| Oh My Pi | `omp acp` | [OMP CLI reference](https://github.com/can1357/oh-my-pi/blob/main/docs/cli-reference.md) |
| Pi | `openma-pi-acp` | [Pi adapter project](https://github.com/openma-ai/pi-acp) (community adapter) |
| Codex | `codex-acp` | [ACP project adapter](https://github.com/agentclientprotocol/codex-acp) |
| Claude Code | `claude-agent-acp` | [ACP project adapter](https://github.com/agentclientprotocol/claude-agent-acp) |
| Gemini CLI | `gemini --experimental-acp` | [Gemini ACP mode](https://github.com/google-gemini/gemini-cli/blob/main/docs/cli/acp-mode.md) |
| GitHub Copilot CLI | `copilot --acp` | [GitHub ACP server](https://docs.github.com/en/copilot/reference/copilot-cli-reference/acp-server) |
| Custom ACP 1–5 | user-entered argv | installed compatible v1 agent only |

These are installed command presets, not claims that each release was tested against a paid service. The command can be absolute or looked up through PATH. Arguments are passed directly, with no shell interpolation. A missing executable, unsupported protocol version or malformed stream gives a visible error. For non-ACP agents use their own terminal UI; Sangui does not automatically install, sign in, launch `npx`/`uvx` or search credential stores.

## ACP interoperability

- ACP v1 initialization with empty client capabilities, then explicit `session/new`, list/load/resume when advertised, text prompt, streaming assistant/user replay and tool title/status. The directory is canonicalized before starting a process or sending new/list; list entries use the returned absolute directory for loading. Input currently shares the shell's 255-byte text-editing limit. In-memory conversation is bounded to 32 KiB and paged.
- Agents such as OpenCode return large model catalogs in `session/new`, `session/load` and `session/set_config_option` and up to 100 sessions per `session/list`. The client checks JSON field presence structurally rather than trying to fit the complete response into a small scalar scratch buffer. JSONL frames are bounded to 2 MiB with lazily grown transport buffers; malformed/oversize input fails closed. It reads up to 100 session rows and 1,024 model choices at a time; agent cursor pagination is supported for sessions.
- [Session config options](https://agentclientprotocol.com/protocol/v1/session-config-options): model select choices from `configOptions` (flat/grouped) and `config_option_update`; legacy `models.availableModels` only when supplied in session metadata. Explicit selection uses `session/set_config_option` or legacy `session/set_model`. No mode, reasoning, authentication or permission-profile changes are inferred. Models are not persisted by Sangui, since the current agent/session is authoritative.
- JSON-RPC failures show the operation, validated numeric code and a fixed safe reason (`-32000` auth, `-32602` parameters/cwd, `-32601` unsupported, etc.). Free-form error messages and error data are intentionally not echoed or logged; they can contain secrets, paths and raw arguments. There is no claim about the root cause of an individual user’s rejection until its actual code is observed. OpenCode authentication, when necessary, happens in its terminal (`opencode auth login`).
- One outstanding request and one permission decision at a time. Never auto-allow. Only protocol `allow_once` and `reject_once` are eligible for user choices; `allow_always` is ignored. Additional concurrent or out-of-session permission requests receive cancelled outcomes. Oversized, incomplete, control-character or bidirectional-override details cannot be approved. The permission action requires a completed displayed revision, the same press/release revision and a click that does not drag. These details are agent-provided, not verified or executed by Sangui. Unsupported client methods, including file/terminal APIs, receive method-not-found. No MCP servers advertised or passed.
- `session/cancel` sends the ACP notification, with five-second response deadline; disconnect or close reaps the managed child and its process group. Initialize timeout is 15 seconds; session/model/list requests 45 seconds. Prompt waiting intentionally has no deadline; user can cancel. A detached child that deliberately escapes the process group is outside this lifecycle guarantee. Agent stderr is discarded to avoid accidental secret logs. No hidden screenshot, clipboard, file or terminal bridge.

## Privacy and trust

Sangui does not sandbox agents. Executables you connect can access whatever your user account and their own permission model already allow, including agent-managed authentication, plugins and network. Select trusted executables and project directories and configure your agent's restrictive permissions independently. The Hub cannot intercept an agent that executes tools itself without requesting ACP permission.

The profile file is `$XDG_CONFIG_HOME/sangui/agent-hub.ini` (usually `~/.config/sangui/agent-hub.ini`), private mode 0600, atomically replaced under a lock. It stores only the bounded profile index, project path, launch argv, selected profile and edge. It has no password, token, or environment configuration. Recognized credential-bearing flags, environment assignments, URLs and recognizable token forms are refused; do not put credentials in arbitrary argv values. Configure credentials separately in the agent itself. Invalid, inaccessible, insecure or corrupt settings fall back safely, and unknown fields are not retained on rewrite. No agent-specific settings or history files are read.

Replies and permission details are retained in memory only. The optional **Save current ID** in Sessions stores an explicit local resume bookmark (preset index and opaque session ID only, no prompt, reply, cwd, token or executable args) in `$XDG_STATE_HOME/sangui/agent-bookmark.json` (or `~/.local/state/sangui/agent-bookmark.json`). The directory and file must be owned by the user and private. **Saved ID** explicitly reads it into the session field, with a second click required to open; **Clear ID** deletes Sangui's bookmark, not agent history. Custom profile session IDs are not persisted.

## Native verification

Run `blood check`, `blood test`, `blood build --release -o ./sangui`, then `python3 tests/agent_hub.py ./sangui` and `python3 tests/mock_agent_window.py ./sangui`. The fixture starts only the included synthetic Python script and verifies protocol negotiation, capability gating, explicit new/list/load, a 700-choice OpenCode-shaped catalog, a 100-session response, model updates, Unicode, permission denial/one-time approval, cancellation, invalid/oversize frame, EOF, wrong version, sanitized error and bookmark clearing. Native image previews use the actual Blood/Cairo layout at normal, narrow and 2× logical sizes. The mock Wayland server tests origin output, overlay layer, zero exclusive zone, opposite edges, slide input exclusion, 1×/2× and close click. Real agents, paid requests and live Hyprland/Niri were not exercised in these fixtures.

`tests/agent_profiles_test.c` exercises independently saved profiles, path spaces, corrupt config and credential rejection. Run `sh tests/service_policy_native.sh` to link the exact production Blood profile and wire policy with that native fixture.

All new Sangui code is under WTFPL. Agent/adapter names identify independent external software; none of their code or assets are bundled. Protocol reference: [ACP v1](https://agentclientprotocol.com/protocol/v1/overview).
