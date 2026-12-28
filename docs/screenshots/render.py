#!/usr/bin/env python3
"""Regenerate the native feature gallery from a release build and clipboard demo executable."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tests"))
from visual_baseline import prepare

binary = Path(sys.argv[1]).resolve()
clip = Path(sys.argv[2]).resolve() if sys.argv[2] != "-" else None
output = Path(sys.argv[3]).resolve() if len(sys.argv) > 3 else Path(__file__).parent
output.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory(prefix="sangui-gallery-") as tmp:
    tmp = Path(tmp)
    env, config, _, _, _ = prepare(tmp)
    # Inert demo desktop entries use real upstream Breeze application icons.
    # Absolute SVG paths isolate rendering from the user's installed apps.
    applications = {
        "blender": ("Blender", "blender"), "chromium": ("Falkon", "falkon"),
        "firefox": ("Web Browser", "internet-web-browser"), "gimp": ("GIMP", "gimp"),
        "editor": ("Kate", "kate"), "terminal": ("Terminal", "utilities-terminal"),
        "files": ("File Manager", "system-file-manager"),
        "audio": ("Volume Control", "multimedia-volume-control"),
        "calendar": ("KOrganizer", "korganizer"), "notes": ("QOwnNotes", "QOwnNotes"),
        "camera": ("Kamoso", "org.kde.kamoso"), "viewer": ("Gwenview", "gwenview"),
        "chat": ("Konversation", "konversation"), "ide": ("KDevelop", "kdevelop"),
        "calculator": ("KCalc", "kcalc"), "archive": ("Ark", "ark"),
        "monitor": ("System Monitor", "utilities-system-monitor"),
        "writer": ("Okular", "okular"), "player": ("Elisa", "elisa"),
        "tools": ("Qt Creator", "qtcreator"),
    }
    breeze = Path("/usr/share/icons/breeze/apps/48")
    for ident, (label, icon) in applications.items():
        path = tmp / "data/applications" / f"{ident}.desktop"
        svg = breeze / f"{icon}.svg"
        if not svg.is_file():
            raise FileNotFoundError(f"Install the Breeze icon theme: {svg}")
        content = re.sub(r"(?m)^Name=.*$", f"Name={label}", path.read_text())
        content = re.sub(r"(?m)^Icon=.*$", f"Icon={svg}", content)
        path.write_text(content)
    (tmp / "config/sangui/config.ini").write_text(config.format(theme="Sangui", material="Soft").replace("Fixture User", "Alex"))
    def render(name, *args):
        path = output / f"{name}.png"
        subprocess.run([binary, *map(str, args), path], env=env, cwd=ROOT, check=True)
        return path
    render("start", "--preview-start-design", "home", 620, 480, 2)
    render("start-folder", "--preview-start-design", "folder", 620, 480, 2)
    quick = render("quick-run", "--preview-runner-frame", 2, 1000, "kate")
    # The runner fixture has a transparent animation backing area.
    with Image.open(quick) as image:
        cropped = image.crop(image.getbbox())
    cropped.save(quick, optimize=True)
    render("settings", "--preview-settings-tab", 0, 0, 2, 900)
    thumbnail = tmp / "wallpaper.png"
    with Image.open(ROOT / "assets/pulse.jpg") as image:
        ImageOps.fit(image.convert("RGB"), (400, 240)).save(thumbnail)
    if clip is not None:
        subprocess.run([clip, thumbnail, output / "clipboard.png", output / "clipboard-search.png"], check=True, env=env)
    # Refresh the hero composite using the same real-icon fixture.
    panel_path = render("panel-temporary", "--preview-panel", 1600, 1)
    with Image.open(ROOT / "assets/pulse.jpg") as wallpaper:
        desktop = ImageOps.fit(wallpaper.convert("RGB"), (1600,900)).convert("RGBA")
    with Image.open(output / "settings.png") as screen:
        settings = screen.convert("RGBA")
        settings.thumbnail((900,680))
        desktop.alpha_composite(settings,(52,94))
    with Image.open(output / "start.png") as screen:
        start = screen.convert("RGBA")
        start.thumbnail((620,480))
        desktop.alpha_composite(start,(956,350))
    with Image.open(panel_path) as screen:
        panel = screen.convert("RGBA")
        desktop.alpha_composite(panel,(0,900-panel.height))
    desktop.convert("RGB").save(output.parent / "desktop.png", optimize=True)
    panel_path.unlink()
    source = tmp / "editor-input.png"
    # Native Settings surface on the bundled wallpaper at exact source pixels.
    with Image.open(ROOT / "assets/pulse.jpg") as wallpaper:
        frame = ImageOps.fit(wallpaper.convert("RGB"), (944, 604)).convert("RGBA")
    with Image.open(output / "settings.png") as screen:
        panel = screen.convert("RGBA")
        panel.thumbnail((780, 590))
        frame.alpha_composite(panel, (82, 6))
    frame.save(source)
    from editor_demo import capture
    capture(binary, source, output / "editor.png", env)
