# Google Calendar & Tasks

Google integration is optional and disabled by default. Local calendar events and tasks work without an account or network.

By default access is read-only. You may explicitly choose edit access before connecting to create, edit and delete supported Google events or tasks from the calendar popup. Local records are never uploaded automatically; read-only sources remain read-only. See [Google editing and conflict review](google-calendar-write.md).

## Connect

- Use a Google Cloud project you control with Calendar API and/or Tasks API enabled. Configure its OAuth consent screen and create a Desktop application OAuth client, then download its JSON file.
- Install the optional curl and libsecret runtime libraries and a working Secret Service provider. On Arch these are the `curl` and `libsecret` packages; use your installed keyring service.
- Open Settings → Tools & Services → Google sync. Enable Google sync, choose the read or edit access you need, select your desktop client JSON, then click Connect. Sangui opens the browser for consent. Never paste an access token or refresh token into Sangui.
- After consent, choose Refresh sources. This explicit action may prompt to unlock your keyring. Choose an available Calendar and/or Task list. Automatic mode uses the primary calendar, or the only accessible source when there is exactly one; if there are multiple task lists, select one explicitly.

A missing saved source is retained until you deliberately choose another source or Automatic. Only connection and selected-source identifiers are written to the sync configuration; authorization tokens are not. Persistent authorization is stored in Secret Service; credentials stay out of shell configuration and logs. Background read requests occur only when the enabled calendar popup needs data. When the keyring is locked, background reads stop instead of prompting.

Reloading changed or invalid Google settings clears stale displayed sources and cancels pending local work. It does not undo authorization that Google has already granted. To pause the integration, switch Google sync off. To remove the locally stored authorization, select Disconnect. To revoke consent at Google itself, remove the application's access in your Google account settings.

The published builds include the optional dynamic transport, but Sangui still starts without either runtime library. An unavailable dependency is shown in Settings. Tests use synthetic OAuth responses, loopback and provider data; they never connect to a real Google account.
