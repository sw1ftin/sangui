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
The separately reviewed display guardian will own any live explicit Apply,
15-second confirmation/revert, and independent restoration attempt on UI loss.
This checkpoint introduces no live display mutation. No compositor config file
is rewritten; persistent generated includes require a separate explicit choice.
