# Optional Google Agenda provider (design, not implemented)

## Intent

The built-in Agenda remains usable offline, independently of Google. An optional provider displays selected Google Calendar events and Google Tasks alongside local items in the existing widget without copying, overwriting, or deleting local items. The first release is read-only. Remote rows are visibly attributed and have no local completion, edit, or delete action.

## Approaches

- Project the server's data into the existing local `agenda-v1` file: rejected. Local rows have only date, minute, title, completion and a numeric ID. Remote event duration, timezone, recurrence exceptions and task-list identity would be lost.
- Build a permanent full two-way sync immediately: rejected. This demands durable identity, conflict and recurrence semantics, account-dependent authorization, and remote write verification before even the read-only widget can ship.
- **Selected:** an independent, bounded snapshot provider, explicit account connection and source selection, read-only view, separate cache. Future writes are individually explicit and separately reviewed.

## What users see

Settings → Clock → Agenda → Accounts (provisional; coordinate IDs at integration). Local Agenda remains the default. Separate Calendar and Tasks opt-ins allow granting only the data the user wants. Connect opens the system browser and explains the exact read-only consent. Source selection appears after authorization. A status line shows last successful refresh or a fixed state (Disconnected, Connecting, Keyring locked, Refreshing, Current, Offline / stale, Reconnect required). Refresh and Disconnect are explicit controls.

Calendar view combines local and remote displays but identifies sources with a small icon/label and a `Local / Google / All` filter. Remote events show the actual time range, all-day dates, and recurrence instance. Remote tasks with no due date live in an explicit Unscheduled list; no synthetic due time. At narrow widths reuse the existing Agenda switch instead of a new modal. No unsolicited notifications, account avatar, telemetry, browser launch or provider traffic on startup. A connected provider may refresh on an Agenda open or month change after the minimum refresh interval; Refresh is always explicit. Disable immediately invalidates requests and clears remote content from the view.

The existing local Agenda store and UI are unchanged when disabled; its limit of 128 rows remains independent.

## Authorization and transport

Use Google's registered **Desktop** OAuth client and system browser, Authorization Code with S256 PKCE, a cryptographically generated state and verifier. Listen only on loopback with an ephemeral port, for one bounded authorization attempt; validate callback path, state, generation and response shape before exchanging a code. Cancel/timeout closes listener and invalidates attempt. No embedded webview, custom scheme, clipboard token transfer or user password. Prefer a vetted HTTPS and Secret Service library (optional native transport, Blood owns policy). Do not implement cryptography or TLS in the shell.

Request separate least-privilege scopes:
- Calendar source list: `https://www.googleapis.com/auth/calendar.calendarlist.readonly`
- Calendar events: `https://www.googleapis.com/auth/calendar.events.readonly`
- Tasks: `https://www.googleapis.com/auth/tasks.readonly`

Check actually granted scopes; missing scope disables only its provider. No identity/profile scope solely to label the connection; generate a random local connection ID and let the user name it. Do not retain tokens in config, environment, CLI arguments, logs, screenshots, cache or plugin interfaces. Use Secret Service via its established secure client library for the refresh token and any supplied OAuth credential material. Keep access token in memory only, bounded lifetime; no fallback to plaintext and no persistent connection when secure storage is unavailable or locked. No automatic prompting of a locked keyring while disabled. Disconnect forgets local keyring items and cached source data immediately; separate explicit revocation of Google's grant when online, with a clear warning that revocation can affect other scopes for the same project. Never silently delete remote calendar/task objects.

Fixed official HTTPS origins only (authorization, token and API endpoints); URL-encode opaque IDs/page tokens, reject redirects across origins, bound response body/depth/rows/pages/timeouts; transport cannot execute a response, open arbitrary links or access local files. No tokens in URL or subprocess command lines. Use generation IDs on asynchronous callbacks to reject results after source/account selection changes or disconnect. A single worker handles demand only. No recurring timer when disabled, no request on ordinary frame/pointer updates.

Production readiness is separate from code: the Sangui owner must register a desktop OAuth client in Google Cloud, enable Calendar and Tasks APIs, configure consent, policy/support and required scope verification. Testing-mode external refresh tokens generally expire after seven days; don't promise universal sign-in until verification. A personal-development client can be configured explicitly but is not shipped as a shared secret or passed to plugins. No real account connection during automated tests.

## Snapshot domain and privacy

Separate provider domain `src/calendar/providers/`:

- `agenda_remote_model.blood`: connection ID, provider kind, source ID, remote item ID, optional recurrence identity, source label, display title; typed event all-day date range or timed RFC3339 instants, and task optional due civil date + status. Bound identifiers and text, validate UTF-8/control characters; never render HTML or URL content. Preserve remote identity independently of equal titles.
- `agenda_remote_snapshot.blood`: key = (connection, provider, source, requested window). Generation, complete/partial state, observed timestamp, deterministic row ordering and atomic snapshot replacement; all pages must complete before replacement. Old complete snapshot remains visible as stale when new result fails. Stale source removal/disable clears its snapshots, not local Agenda.
- `agenda_provider_state.blood`: explicit state and generation, demand/coalescing, rate/backoff policy, bounded access/refresh lifecycle; no transport code.
- Later native optional `native/agenda_google_transport.c`: trusted system-browser dispatch, HTTPS client, JSON validation and secure storage; receives fixed provider operations, not general URLs. Only after pure model tests and independent design/security review.
- Later Blood Agenda painter shares existing month/locale geometry; no duplicate calendar, no new permanent daemon.

Default remote cache is bounded memory only, cleared on disconnect/disable/exit. Local Agenda remains disk-backed. A separate later opt-in can enable encrypted offline cache with clear retention controls; no plaintext third-party calendar/task details on disk by default. Display only selected sources, never fetch all event bodies or attendee details. Use minimal response fields; do not request notes/description, attachments, links, location or participants in v1.

Bounds (initial defaults): 8 selected calendars and 8 task lists, 500 displayed remote rows per requested window across sources, 10 pages per source, 2 MiB response per page, 15 s operation deadline, 120 s minimum successful-refresh interval; limits report Partial / too many results rather than pretending completeness. Preserve last complete snapshot when bounds hit. Backoff honors bounded Retry-After (max 10 min); no retry storm. Disable always cancels. No automatic retry of authentication failures; a later user demand may refresh once for a normal expired access token.

## Provider details

Use CalendarList to select source IDs; events.list uses a visible-month range (including leading/trailing visible days) in the display timezone, expanded recurring instances (`singleEvents=true`), server pagination and explicit cancellation filtering. Maintain all-day dates as civil dates with exclusive end; timed event start/end remain instants converted for display, including DST boundaries and midnight crossing. Sort by display range and stable IDs, never title only. Exclude canceled instances. Do not use incremental sync tokens for this bounded date-window query: the Calendar API forbids mixing certain range/query filters with syncToken. Full-window replacement keeps deletions accurate; if future persistent unbounded sync is introduced, preserve exact query/token, finish all pages, and rebuild only that remote collection on 410.

For Tasks, list selected task lists then tasks with explicit pagination and completion policy (include completed/hidden when enabled). Tasks' due timestamp records a date, not a due time; retain calendar date without converting into a different day by local timezone. Unscheduled items retain absence of date. Assigned task sources are excluded in v1; no write/delete behavior. A refresh with partial failure must not erase a task list's prior good cache.

## Future remote mutation, explicitly deferred

No remote POST/PATCH/DELETE, generic HTTP plugin capability, queued offline writes, bulk synchronization or duplicate creation in v1. A separate write feature must extend the domain with revision/ETag, identity and confirmed scope upgrade, conditional mutation where the API supports it, explicit conflict preview and refresh on stale result. Never infer remote deletion from a local deletion or use titles as identifiers. The first implementation does not claim two-way synchronization.

## Verification plan

1. Pure Blood model tests: two equal titles with different source/item IDs; recurring moved instance distinct; all-day exclusive end and DST timed event; unscheduled task; date-only task remains same civil date across zones; canceled instance absent; hostile/oversized payload refused.
2. Snapshot and state tests: pagination atomically committed only after complete result; duplicate page token/cap retains prior snapshot; stale generation and callbacks after disable rejected; partial source failures retain each prior cache; denied Calendar scope does not enable Calendar but allowed Tasks still works; offline startup local unchanged; zero calls when disabled; burst demand coalesced; bounded retries.
3. Inert native adapter fixtures: fake transport/keyring with deterministic clock; invalid OAuth state, timeout/cancel and mismatched redirect rejected; no persisted token, logs or plaintext fallback; no secret retrieval/network while disabled; fixed host and encoded IDs; malformed JSON/overlong response rejected; revoked/locked keyring honest state. Tests use synthetic provider data only, no personal account or real OAuth exchange.
4. Integration: native UI interaction/scroll/narrow/1×/2×/keyboard; remote rows can't invoke local edit/delete; exact existing disabled screenshot matrix and local storage bytes unchanged; offline read-only cached state visibly stale; lint/full release/nonpublish build and all three CI distributions. A live provider smoke is separate owner-approved work after registration.

## Primary references

- [Google desktop OAuth](https://developers.google.com/identity/protocols/oauth2/native-app)
- [Google OAuth policies](https://developers.google.com/identity/protocols/oauth2/policies)
- [Google OAuth production readiness](https://developers.google.com/identity/protocols/oauth2/production-readiness/overview)
- [Google Calendar scopes](https://developers.google.com/workspace/calendar/api/auth)
- [Calendar events list](https://developers.google.com/workspace/calendar/api/v3/reference/events/list)
- [Calendar event fields](https://developers.google.com/workspace/calendar/api/v3/reference/events)
- [Calendar recurrence](https://developers.google.com/workspace/calendar/api/guides/recurringevents)
- [Calendar synchronization](https://developers.google.com/workspace/calendar/api/guides/sync)
- [Google Tasks scopes](https://developers.google.com/workspace/tasks/auth)
- [Google Tasks list](https://developers.google.com/workspace/tasks/reference/rest/v1/tasks/list)
- [Google Tasks resource](https://developers.google.com/workspace/tasks/reference/rest/v1/tasks)
- [Freedesktop Secret Service API](https://specifications.freedesktop.org/secret-service/latest/)
