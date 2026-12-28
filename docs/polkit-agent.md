# Optional Polkit agent — staged design

The shell may offer its own compact authentication dialog instead of a separate desktop agent. This stage is a noncredential UI lifecycle model only: there is no installed, registered or functioning authentication agent yet.

## Authority boundary

Use the official [PolkitAgentListener](https://polkit.pages.freedesktop.org/polkit/PolkitAgentListener.html) and [PolkitAgentSession](https://www.freedesktop.org/software/polkit/docs/latest/PolkitAgentSession.html) interfaces from `libpolkit-agent-1`. The system authority and its trusted authentication helper exclusively decide whether an operation is authorized. The shell must not make authorization decisions, alter policy files, invoke a custom PAM conversation, register as root, or replace a competing agent automatically. A standalone optional process should register for the verified active local graphical session, only when the user has explicitly enabled it. Registration failure leaves the existing agent untouched and displays no authentication prompt.

A visually similar generic shell dialog is not an authentication broker. Authentication UI is created only from the registered listener's real authority callbacks. No command, plugin, user-supplied action metadata, IPC or preview route can open a production authentication prompt. The native adapter owns authority metadata, identity objects, cookie and secure response buffer. The pure Blood model holds only an opaque monotonic request number, current challenge number, phase, echo flag and deadline; the model cannot authorize actions and handles no response bytes. Treat incoming display text as data (no rich markup or executable links), show the authority-provided action and requested operation in plain text, expose the identity choice only from the supplied identities, and honour the native challenge's echo flag. Never substitute a custom "password" challenge.

## Dialog design

A small Sangui window with a clear security heading, actual authority message and action identity; selectable identity only where multiple are eligible; the current challenge and submit/cancel controls. Show the real keyboard layout. Never delay input or hide the trust metadata while animating; use restrained entry/exit only, no overshoot on security text or control hit targets. No clipboard paste, suggestion, autocomplete, history, agent/provider integration or recording of secret values. A later native implementation must establish secure per-prompt input ownership, safe memory wiping, fail-closed surface/callback lifecycle and independent code review before enabling it. An obscured, locked or inactive session, compositor disconnection, loss of authority or registration, user cancel and external cancellation must close the UI and prevent submission. Don't retry a registration that failed because another authentication agent owns the session.

## Lifecycle

Reject concurrent requests instead of piling up dialogs. A matching live authority request enters AwaitChallenge; only one authority challenge is accepted at a time. Submit is permitted only for the current challenge serial and immediately switches to AwaitAuthority. Challenge text is never interpreted as an authorization decision. Additional authentic challenges are allowed after a response, including hidden and visible prompts according to `echo_on`. A 180-second absolute request deadline bounds the conversation; cancellation immediately revokes UI interaction and requests native cancellation once. Revalidate the live registration, enabled policy and active local session before every submission and when their state changes; eligibility loss cancels immediately. Stale callbacks cannot close or change a newer generation. Completion means close, never grants authorization; the native authority alone owns the completion result.

## Evidence and gate

The pure Blood tests validate opt-in/registration/session checks, generation and challenge matching, repeated and overlapping events, echo, cancellation, timeout, and completion without carrying any secret. They run with no authority, PAM, privileged operation or actual credential. The remaining native adapter, secure window and policy/registration failure behavior must be independently reviewed and tested in a disposable inert harness; real local activation requires the owner's separate opt-in. Do not autostart, install or report this stage as a working Polkit agent.

## Isolated native transport checkpoint

The optional source under `polkit-agent/` now compiles against the official `PolkitAgentListener` GObject API. The production object intentionally returns a failure for every request: secure compositor-owned input, reviewed `PolkitAgentSession` response handling and explicit user activation are not connected. It has no registration, session-initiation, response, success-completion, or synthetic-prompt entry point. It is not in the default Sangui build, install or autostart.

The separately compiled inert test listener exercises the library's real asynchronous request/finish callbacks with fictitious metadata, no real authority or helper invocation. It verifies one request at a time, strict metadata bounds and text handling, no cookie retention, cross-thread cancellation on the owning main context, stale cancellation generations, timeout and exact-once failure completion. Its native lifecycle uses the same Blood policy through a metadata-only ABI; no challenge response or authorization operation is exposed by that bridge.

The separate read-only logind check requires a normal matching UID, currently active local Wayland user session and a seat. It rejects missing/error/remote/root/greeter or mismatched session information and never queries a real session during tests. A future adapter must bind the official Polkit session subject to that verified session and revalidate it before registering or accepting each request; it must not replace an already registered agent. This checkpoint does not implement registration.

Run the optional tests on a development machine with Blood 0.0.25, the Polkit and logind development headers, GLib and C compiler:

```sh
sh polkit-agent/tests/native_adapter.sh
```

The test builds and audits the production object for absent fixture/authentication symbols. `polkit-agent/tests/dialog_preview.c` is a standalone native Cairo **design fixture** with a visibly disabled input area and explicit preview label; it cannot receive input, register or authenticate. No physical session, password, privilege action, system policy or existing agent is affected by either test.
