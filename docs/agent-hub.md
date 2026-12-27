# Agent Hub (optional)

Agent Hub is disabled until enabled in the panel constructor. It connects to a local, already installed ACP v1 subprocess, using newline-delimited JSON-RPC on stdin/stdout. Opening the hub does not launch an agent. Choose a preset, enter an absolute project directory, and click Connect. The custom preset accepts a JSON array of executable and arguments, e.g. `["/opt/my-agent/bin/agent", "--acp"]`. No string is passed to a shell; no `npx`, `uvx`, download, package install, sign-in or credential discovery is performed by Sangui. You must install and configure the agent separately.

## Presets

| Preset | Installed command | Upstream reference |
| --- | --- | --- |
| OpenCode | `opencode acp` | [OpenCode ACP](https://opencode.ai/docs/cli/acp/) |
| Oh My Pi | `omp acp` | [OMP CLI reference](https://github.com/can1357/oh-my-pi/blob/main/docs/cli-reference.md) |
| Pi | `openma-pi-acp` | [Pi adapter project](https://github.com/openma-ai/pi-acp) (community adapter, not native Pi ACP) |
| Codex | `codex-acp` | [ACP project adapter](https://github.com/agentclientprotocol/codex-acp) |
| Claude Code | `claude-agent-acp` | [ACP project adapter](https://github.com/agentclientprotocol/claude-agent-acp) |
| Gemini CLI | `gemini --experimental-acp` | [Gemini ACP mode](https://github.com/google-gemini/gemini-cli/blob/main/docs/cli/acp-mode.md) |
| GitHub Copilot CLI | `copilot --acp` | [GitHub ACP server](https://docs.github.com/en/copilot/reference/copilot-cli-reference/acp-server) |
| Custom ACP | user-entered argv | installed compatible v1 agent only |

These are command presets, not claims that each release was tested against a paid service. A missing executable, unsupported protocol version or malformed stream produces a visible error; for non-ACP agents use their own terminal UI (the hub displays the preset terminal command, but does not open it automatically).

## Supported protocol surface

- ACP v1 initialization with **empty client capabilities**, then explicitly requested new session, text prompt, streaming assistant text and tool title/status. Thought chunks, file contents, terminal and media blocks are not rendered.
- `session/list` only when `agentCapabilities.sessionCapabilities.list` is advertised; first page, up to 12 IDs. Loading uses advertised `loadSession` or `sessionCapabilities.resume`. No automatic session creation or reconnection, and no fabricated session IDs. Empty and unsupported results are explicit.
- Model/config selection is not yet implemented. Use the agent's own configuration; Sangui does not choose a stronger agent permission mode or expose auth editing.
- One outstanding request and one permission decision at a time. Never auto-allow. Only protocol `allow_once` and `reject_once` are eligible for user choices; `allow_always` is ignored. Additional concurrent or out-of-session permission requests receive cancelled outcomes. An action missing details, or details too long to render completely, cannot be approved. The details are untrusted agent-provided data, displayed as text, not commands evaluated by Sangui. Unsupported client methods, including file/terminal APIs, receive method-not-found. No MCP servers advertised or passed.
- `session/cancel` sends the ACP notification, with five-second response deadline; disconnect or close reaps the managed child and its process group. Initialize/new/load/list have a 15-second deadline. Prompt waiting intentionally has no deadline; user can cancel. A detached child that deliberately escapes the process group is outside this lifecycle guarantee.
- Bounded UTF-8 JSONL up to 256 KiB/frame with structural JSON-RPC validation; truncated/invalid frames fail closed. Input field currently shares the shell's 255-byte text-editing limit. In-memory latest reply is bounded to 32 KiB and paged. Agent stderr is discarded to avoid accidental secret logs. No hidden screenshot, clipboard, file or terminal bridge.

## Privacy and trust

Sangui does not sandbox agents. Executables you connect can access whatever your user account and their own permission model already allow, including agent-managed authentication, plugins and network. Select trusted executables and project directories and configure your agent's restrictive permissions independently. The Hub cannot intercept an agent that executes tools itself without requesting ACP permission.

Replies and permission details are retained in memory only, reset on new session/disconnect. **Save ID** is explicit opt-in to a single local resume bookmark (preset index and opaque session ID only, no prompt, reply, cwd, token or executable args) in `$XDG_STATE_HOME/sangui/agent-bookmark.json` (or `~/.local/state/sangui/agent-bookmark.json`). The directory and file must be owned by the user and private; the file is atomically replaced and not followed through a symlink. **Saved ID** explicitly reads it into the session field, with a second click required to open; **Clear ID** deletes Sangui's bookmark, not the agent's own history. Custom commands are not persisted. No arbitrary agent history files are read.

## Integration / tests

Native host: `native/agent_hub.c` is a small transport/JSON/metadata ABI using existing libc, GLib and json-c dependencies. ACP method decisions, state machine, prompt construction, permission choices and Cairo UI are Blood files. Mode 71 is a fixed 540×680 XDG toplevel, no GPU/browser toolkit. CLI `agent-hub-window` opens the hub, `--preview-agent-hub PATH` and `--preview-agent-permission PATH` render fictional data without launching anything. `--agent-hub-fixture PYTHON MOCK CWD MODE` is an explicit test entry point, intended only for the included fake agent.

Run `blood check`, `blood test`, `blood build --release -o ./sangui`, then `python3 tests/agent_hub.py ./sangui`. The fixture starts only the included synthetic Python script and verifies protocol negotiation, capability gating, list/load, stream assembly, exact quoting, permission denial and explicit one-time approval, cancellation, invalid/oversize frame, EOF, wrong version and bookmark clearing. No real service, authentication, payment or model call occurs during tests.

All new Sangui code is under the repository WTFPL. Agent and adapter names identify independent external software; none of their code or assets are bundled. ACP schema referenced from [ACP v1 protocol](https://agentclientprotocol.com/protocol/v1/overview).
