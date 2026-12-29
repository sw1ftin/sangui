# Display configuration safety

Settings → Displays reads an output-management snapshot. The client
takes a bounded, atomic snapshot at the compositor's `done` event. It may
show older protocol versions and disabled heads, but viewing and refreshing
never send configuration requests.

Dragging, scale, orientation, resolution and refresh-rate selections only stage changes in Settings. Only an explicit Apply opens the separate transaction process.
The typed guardian adapter is included in this implementation; its tests
exercise an inert child process and synthetic Wayland peers, not physical
display configuration. The safety contract is:

- An explicit Apply action opens a dedicated guardian-owned connection.
  Connection and protocol discovery use a bounded same-runtime socket
  with exact user identity, and a per-user edit lock prevents concurrent
  Sangui transactions. The previous observed topology and mode list must match the fresh guardian snapshot before submission; read-only snapshots are not transferable authority. The guardian assigns
  a nonzero, never-reused token to each live head on that connection.
- An edit targets one enabled output by stable identity and exact advertised
  mode tuple. Only explicit scale, position and rotation are accepted.
  Disabled outputs, unchanged heads, and adaptive-sync state are preserved.
  Duplicate or unavailable modes, mirrored/overlapping geometry, stale
  identities, unknown adaptive-sync state, and protocol versions below v4
  are not editable by this controller.
- The backend uses the current committed protocol serial and exact live
  object handles for each test or apply. The plan is tested, then the
  original observed state is revalidated before any apply.
- The independent guardian starts a monotonic 15-second confirmation
  deadline before applying. A compositor acknowledgement is insufficient:
  a fresh committed snapshot must match every requested field. Only then
  does the guardian send a READY event with the transaction generation and
  deadline. Keep requires matching-generation confirmation before expiry
  and another exact observed-state check.
- Revert, timeout, UI disconnect or malformed confirmation restores the
  immutable original when the same head identities and modes are still
  available. Restoration is tested and verified against actual state using
  a separate bounded I/O budget. A timed-out apply remains unresolved until
  its terminal protocol result: a fresh sync alone cannot rule out a late
  mutation. No second configuration may race an unresolved apply. Unexpected
  hotplug or unavailable state must be reported as unknown, not as successful
  rollback.
- An independent guardian can survive UI death; system crash, guardian
  crash, compositor crash or physical plug changes may prevent restoration.
  No design promises rollback in these cases. Closing or navigating away from Settings closes the private channel. After a terminal result the user must Refresh before starting another edit. No configuration file is rewritten or persisted.

Tests use an inert child process and a private local socketpair; all
configuration callbacks operate only on synthetic memory or the actual
protocol request tables of a synthetic compositor. Tests verify complete
configuration of every head, preservation of disabled heads and adaptive
sync, exact test serial, withheld and delayed terminal results, stale identity,
partial revisions and rollback on UI disconnect. Physical display changes are not exercised.
