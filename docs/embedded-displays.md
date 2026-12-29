# Embedded Displays editor

Settings → Displays is the primary monitor configuration surface, not an Open
button. The existing top-level page identity remains unchanged. The standalone
read-only viewer remains a CLI convenience.

The page loads actual advertised output metadata on entry or explicit Refresh,
not on an idle timer. It shows proportional monitor rectangles and a stable
selected connector. The selected output has separate Resolution and Refresh
Rate dropdowns. Resolution options are unique exact advertised width × height
pairs; refresh options contain only advertised modes at the selected resolution,
with exact millihertz precision. A duplicate mode selects the current identity
when possible, otherwise the compositor's preferred mode then stable advertised
order. On a resolution change preserve the previous refresh where available,
otherwise prefer the advertised preferred mode and deterministic highest
refresh. No custom modes or guessed capabilities.

Content and option lists scroll continuously through a bounded logical pixel
offset, not pagination. Native pointer/wheel input and keyboard focus use the
same logical rectangles. Navigation or closing cancels an unsubmitted draft.

Edits are staged until you choose **Apply**. On a supported compositor, Apply
tests the layout and can change the live outputs. Choose **Keep** before the
15-second deadline, which starts before the layout is applied. If you choose
**Revert**, leave Settings without confirming, or let the deadline expire, the
guardian attempts to restore the previous layout. Restoration is not guaranteed
if a monitor disconnects or the compositor or guardian crashes.

After the transaction ends, choose **Refresh** before editing again. Keep does
not write a compositor config file. See [display configuration safety](display-transactions.md)
for supported edits and rollback limits.
