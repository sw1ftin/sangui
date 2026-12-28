# Clock and calendar

Open Settings → Panel & Displays → Clock. Choose a clock widget, or edit the defaults for new clocks. Each placed clock can choose its own date display, 24-hour or 12-hour time, optional seconds, locale and custom date. Reset overrides restores the shared date locale, time format, seconds and custom format. Date display remains the widget's own mode.

`en` and `ru` work independently of installed locales. Use `system` for the process environment's locale, or enter an installed locale name such as `en_GB.UTF-8`. An unavailable locale uses English and shows a notice in Settings. The calendar follows the clicked clock's locale and week start; the system locale is never changed.

The custom date format accepts literal text and `%d %e %m %y %Y %b %B %a %A %x %%`, at most 64 UTF-8 bytes. Select Custom date display to use it. It is not a shell command or unrestricted strftime string.

For manual configuration, shared defaults are stored as:
```ini
[clock]
locale=en
time_format=24h
seconds=false
custom_format=%d.%m.%Y
mode=4

[clock-instance-2]
locale=ru
time_format=12h
seconds=true
```
The instance suffix is its stable clock ID minus 10000 (Clock #2 in Settings). Absent overrides inherit the defaults. Existing legacy mode values 0–5 remain unchanged: time, time with seconds, time + DD.MM, date only, time + short month, time + MM/DD. Modes 6–11 add DD.MM.YY, DD.MM.YYYY, ISO, full localized month, locale date and custom date. Legacy mode 1 continues to show seconds; date-only mode never uses second polling. Invisible/overflowed clocks do not request second redraw.
