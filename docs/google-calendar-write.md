# Editing Google Calendar & Tasks

Google access remains optional, disabled by default, and read-only unless you explicitly select an edit scope before connecting. Disconnect and reconnect to change account permissions. The browser consent dialog grants only the selected Google APIs. Local Sangui records stay local; nothing is automatically uploaded.

When a selected source is writable, the calendar popup adds a compact **Google +** action. Choose Calendar or Tasks, fill the form, and select **Save to Google**. Existing writable Google entries can be opened for editing or deleted after a separate confirmation; task completion is saved explicitly. Local +Event/+Task controls still create local records.

Calendar schedule accepts `YYYY-MM-DD` for one all-day event, `YYYY-MM-DD / YYYY-MM-DD` for an inclusive all-day range, or `YYYY-MM-DD HH:MM / YYYY-MM-DD HH:MM` for a timed range in the local timezone. Nonexistent or ambiguous daylight-saving times are rejected. Tasks accept an optional due date; undated tasks appear on today's list.

For safety, shared, locked, special and recurring Google events are read-only; only ordinary events organized by the connected account without attendees are editable. A task with children in the current snapshot is not deletable from Sangui. This is a conservative snapshot check, not an atomic guarantee against another client adding a subtask concurrently. Editing requires a complete current snapshot, exact source identity, a writable source catalog, and the original strong revision. PATCH includes only fields changed in the editor; unchanged fields are not rewritten.

Google changes are refreshed when the visible calendar needs them and at a bounded interval while open. Refresh is suspended during an active editor. If a conditional write conflicts, the draft is retained for review against the latest item. **Edit draft** opens a new editor with the latest revision and only your changed fields reapplied; selecting **Save to Google** is required again. An uncertain result does not offer replay. If account identity, selected source or permission scope changes, the previous draft and open editor are cleared; only a generic uncertainty notice remains. Check Google before trying another change. No automatic retry of any mutation, including create/delete, occurs after a transport or concurrency failure.

The local editor and authorization tests use synthetic Google-like pages, inert tokens and fake asynchronous transport only. Real account use requires your consent; it is not exercised by these fixtures.

API reference: [Calendar event resources](https://developers.google.com/workspace/calendar/api/v3/reference/events), [Tasks resources](https://developers.google.com/workspace/tasks/reference/rest/v1/tasks), [conditional and partial Tasks requests](https://developers.google.com/workspace/tasks/performance).

The built-in Sangui restart is blocked while a Google mutation is pending. External process termination can still leave an uncertain result; check Google before repeating the action.
