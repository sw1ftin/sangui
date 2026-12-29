#!/usr/bin/env python3
"""Deterministic native PNG fixture matrix, before/after renderer migration.

No compositor, user app catalog, session bus, private config, or real capture.
Use the same explicit fixture directory and case manifest for both renders.
Pixel differences are exact RGBA, including alpha; never hide geometry changes
with tolerance. PNG byte hashes are diagnostic, raw pixel bytes are authoritative.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time

from PIL import Image, ImageChops, ImageDraw


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def icon(path, i):
    colors = ["#5d9ef5", "#e36159", "#63bfa2", "#e6b96c", "#9d86de", "#6dbdd9"]
    im = Image.new("RGBA", (64, 64))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((4, 4, 59, 59), radius=13, fill=colors[i % len(colors)])
    stroke = "#20242d"
    if i % 4 == 0:
        d.rectangle((15, 17, 49, 47), outline=stroke, width=4)
        d.line((15, 25, 49, 25), fill=stroke, width=3)
    elif i % 4 == 1:
        d.ellipse((17, 17, 47, 47), outline=stroke, width=5)
        d.line((32, 19, 32, 45), fill=stroke, width=3)
    elif i % 4 == 2:
        d.polygon([(32, 15), (50, 44), (14, 44)], outline=stroke, width=4)
    else:
        d.rounded_rectangle((16, 20, 48, 47), 3, outline=stroke, width=4)
        d.line((22, 32, 30, 39, 43, 26), fill=stroke, width=3)
    path.parent.mkdir(parents=True, exist_ok=True)
    im.save(path)


def prepare(root):
    root.mkdir(parents=True, exist_ok=True)
    config, state, data, home = [root / n for n in ("config", "state", "data", "home")]
    for d in (config / "sangui", state / "sangui", data / "applications", home, root / "assets", root / "cache", root / "run"):
        d.mkdir(parents=True, exist_ok=True)
    (state / "sangui").chmod(0o700)
    (root / "run").chmod(0o700)
    for name in ("Downloads", "Documents", "Projects"):
        (home / name).mkdir(exist_ok=True)
    write(config / "user-dirs.dirs", f'XDG_DOWNLOAD_DIR="{home}/Downloads"\nXDG_DOCUMENTS_DIR="{home}/Documents"\n')
    # GIO still needs its shared MIME database to recognize inert PNG icons.
    mime = data / "mime"
    if not mime.exists():
        for directory in os.environ.get("XDG_DATA_DIRS", "/usr/local/share:/usr/share").split(":"):
            p = Path(directory) / "mime"
            if (p / "mime.cache").is_file():
                mime.symlink_to(p, target_is_directory=True)
                break
    apps = [
        ("blender", "Fixture Blender", "Graphics"), ("chromium", "Fixture Browser", "Network"),
        ("firefox", "Fixture Web browser", "Network"), ("gimp", "Fixture Image editor", "Graphics"),
        ("editor", "Fixture Code editor", "Development"), ("terminal", "Fixture Terminal", "System"),
        ("files", "Fixture Files", "Utility"), ("audio", "Fixture Audio", "AudioVideo"),
        ("calendar", "Fixture Calendar", "Office"), ("notes", "Fixture Notes", "Office"),
        ("camera", "Fixture Camera", "Graphics"), ("viewer", "Fixture Viewer", "Graphics"),
        ("chat", "Fixture Messenger", "Network"), ("ide", "Fixture IDE", "Development"),
        ("calculator", "Fixture Calculator", "Utility"), ("archive", "Fixture Archive", "Utility"),
        ("monitor", "Fixture Monitor", "System"), ("writer", "Fixture Writer", "Office"),
        ("player", "Fixture Player", "AudioVideo"), ("tools", "Fixture Tools", "Development"),
    ]
    for i, (ident, title, category) in enumerate(apps):
        path = root / "assets" / f"{ident}.png"
        icon(path, i)
        write(data / "applications" / f"{ident}.desktop",
              f"[Desktop Entry]\nType=Application\nName={title}\nExec=/bin/true\nIcon={path}\nCategories={category};\n")
    history = state / "sangui" / "start-history.tsv"
    write(history, "editor.desktop\t7\nterminal.desktop\t4\nchromium.desktop\t2\n")
    history.chmod(0o600)
    write(config / "sangui" / "start-home.ini", "sections=apps,recent,places,folders\nhistory=on\n")
    avatar = root / "assets" / "avatar.png"
    icon(avatar, 1)
    icon(home / "Downloads" / "portrait.png", 1)
    source = root / "assets" / "shot.png"
    im = Image.new("RGB", (1920, 1080), "#223950")
    d = ImageDraw.Draw(im)
    d.rectangle((100, 120, 1820, 950), fill="#202630")
    for x, y, w, h in ((160, 180, 680, 300), (940, 180, 780, 300), (160, 540, 1560, 320)):
        d.rounded_rectangle((x, y, x + w, y + h), 12, fill="#303944")
        for i in range(4):
            d.rectangle((x + 24, y + 32 + i * 36, x + w - 80 - i * 60, y + 42 + i * 36), fill="#667888")
    im.save(source)
    frozen = root / "assets" / "mixed.png"
    im = Image.new("RGB", (6400, 2160), (34, 80, 120))
    ImageDraw.Draw(im).rectangle((3840, 0, 6399, 1439), fill=(160, 90, 35))
    im.save(frozen)
    base = f"""[appearance]
theme={{theme}}
motion=true
[effects]
preset={{material}}
[start]
grid_rows=3
places_enabled=true
places=home;downloads;documents;custom-projects;
[start-place:custom-projects]
path={home}/Projects
label=Projects
icon=folder
[profile]
display_name=Fixture User
avatar_path={avatar}
lock_greeting=true
[lockscreen]
background=solid
clock=false
date=false
[folders]
Work=editor.desktop;terminal.desktop;ide.desktop;
[shortcut:editor.desktop]
aliases=editfixture;code;
"""
    env = dict(os.environ, HOME=str(home), XDG_CONFIG_HOME=str(config), XDG_DATA_HOME=str(data),
               XDG_DATA_DIRS=str(data), XDG_STATE_HOME=str(state), XDG_CACHE_HOME=str(root / "cache"),
               XDG_RUNTIME_DIR=str(root / "run"), LC_ALL="C.UTF-8", TZ="UTC")
    for k in ("WAYLAND_DISPLAY", "WAYLAND_SOCKET", "DISPLAY", "DBUS_SESSION_BUS_ADDRESS",
              "NIRI_SOCKET", "HYPRLAND_INSTANCE_SIGNATURE", "XDG_CURRENT_DESKTOP"):
        env.pop(k, None)
    return env, base, source, frozen, history


def matrix():
    cases = []
    def add(name, args, theme="Sangui", material="Soft", config="", exe="shell"):
        assert not any(c["name"] == name for c in cases), name
        cases.append(dict(name=name, args=list(map(str, args)), theme=theme, material=material, config=config, exe=exe))
    for scale in (1, 2):
        add(f"panel-{scale}x", ["--preview-panel", 1280, scale, 3])
        add(f"panel-narrow-{scale}x", ["--preview-panel", 600, scale, 12])
        add(f"tray-panel-{scale}x", ["--preview-tray-panel", scale])
        add(f"tray-menu-{scale}x", ["--preview-surface", "tray", scale])
        add(f"tray-overflow-{scale}x", ["--preview-tray-overflow", 7, scale])
        add(f"tray-tooltip-{scale}x", ["--preview-tray-tooltip", scale])
        add(f"taskbar-{scale}x", ["--preview-taskbar", scale])
        for stage in ("rest", "lift", "retarget", "drop", "cancel", "settled"):
            add(f"task-drag-{stage}-{scale}x", ["--preview-task-drag", scale, stage])
        for kind in ("cards", "tip", "list"):
            add(f"window-group-{kind}-{scale}x", ["--preview-window-group", kind, scale])
        add(f"window-group-live-{scale}x", ["--preview-group-live", scale])
        for mode, name in (("home", "home"), ("folder", "folder"), ("all", "all"), ("editfixture", "search"), ("power", "power")):
            add(f"start-{name}-{scale}x", ["--preview-start-design", mode, 620, 620, scale])
        add(f"start-narrow-{scale}x", ["--preview-start-design", "home", 480, 520, scale])
        add(f"start-scroll-mid-{scale}x", ["--preview-start-scroll", 360, 300, scale, 47])
        add(f"start-opening-{scale}x", ["--preview-start-motion", 55, scale])
        add(f"runner-empty-{scale}x", ["--preview-surface", "runner", scale])
        add(f"runner-results-{scale}x", ["--preview-runner-frame", scale, 1000, "fixture"])
        add(f"runner-mid-{scale}x", ["--preview-runner-frame", scale, 50, "fixture"])
        add(f"runner-command-{scale}x", ["--preview-runner-frame", scale, 1000, "> echo fixture"])
        add(f"runner-context-{scale}x", ["--preview-runner-context", scale, "fixture"])
        add(f"runner-aliases-{scale}x", ["--preview-runner-aliases", scale, "editfixture"])
        add(f"clipboard-{scale}x", ["--preview-clipboard-size", 360, scale])
        add(f"clipboard-narrow-{scale}x", ["--preview-clipboard-size", 260, scale])
        for page, name in [(0,"constructor"),(1,"themes"),(3,"language"),(4,"tray"),(5,"plugins"),(6,"opacity"),(7,"wallpaper"),(8,"lock"),(9,"screenshot"),(10,"profile"),(11,"displays"),(12,"style"),(13,"panel"),(14,"launcher"),(15,"services"),(16,"places"),(18,"icons")]:
            add(f"settings-{name}-{scale}x", ["--preview-settings-tab", page, 0, scale, 900])
        for page,name in [(7,"wallpaper"),(8,"lock"),(13,"panel")]:
            add(f"settings-{name}-advanced-{scale}x",["--preview-settings-tab",page,999,scale,900])
        add(f"settings-dropdown-{scale}x",["--preview-settings-tab",12,1,scale,900])
        add(f"settings-search-{scale}x",["--preview-settings-search","wallpaper",scale,900])
        add(f"settings-narrow-{scale}x",["--preview-settings-tab",10,0,scale,600])
        for view in range(7):
            add(f"agent-drawer-{view}-{scale}x",["--preview-agent-drawer",view,432,720,scale])
        add(f"agent-narrow-{scale}x",["--preview-agent-drawer",0,360,700,scale])
        add(f"editor-viewport-{scale}x",["--editor-viewport-fixture",scale,"{mixed}"])
        add(f"lock-profile-{scale}x",["--preview",640,480,scale,"idle"],exe="lock")
        add(f"lock-narrow-{scale}x",["--preview",240,320,scale,"caps"],exe="lock")
    add("clipboard-disabled",["--preview-clipboard-disabled"])
    add("settings-video",["--preview-video-settings"])
    for kind,name in [(1,"calendar"),(2,"resources"),(3,"media")]:
        add(f"widget-{name}",["--preview-system-widget",kind])
        add(f"widget-{name}-paper",["--preview-system-widget",kind],theme="Paper")
    widget_config="[panel]\nmodules=cpu;memory;gpu;disk;network;media;clock;\n[zones]\ncpu=0\nmemory=0\ngpu=0\ndisk=1\nnetwork=1\nmedia=1\nclock=2\n"
    add("widget-bar",["--preview-widget-bar"],config=widget_config)
    for scale in (1,2):
        add(f"widget-resources-bar-{scale}x",["--preview-widget-bar",scale],config="[panel]\nmodules=start;resources;clock;\n[zones]\nresources=2\n")
    add("notifications-center",["--preview-notification-center"])
    add("notifications-toast",["--preview-notification-toast"])
    for phase in ("entry","drag","exit"):
        add(f"notifications-{phase}",["--preview-notification-motion",phase])
    for kind,name in [(0,"battery"),(4,"caffeine"),(5,"audio"),(7,"brightness"),(8,"wifi"),(9,"bluetooth")]:
        add(f"control-{name}",["--preview-control-center",kind])
        add(f"control-{name}-paper",["--preview-control-center",kind],theme="Paper")
    add("control-strip",["--preview-control-strip"])
    add("control-osd",["--preview-control-osd"])
    add("screenshot-menu",["--preview-screenshot"])
    add("screenshot-editor",["--preview-editor","{shot}"])
    add("screenshot-output-0",["--preview-shot-output",0,"{mixed}"])
    add("screenshot-output-1",["--preview-shot-output",1,"{mixed}"])
    for state in ("typing","checking","error"):
        add(f"lock-{state}",["--preview",640,480,1,state],exe="lock")
    for name,args in [
        ("start",["--preview-start-design","home",620,620,1]),
        ("runner",["--preview-runner-frame",1,1000,"fixture"]),
        ("settings",["--preview-settings-tab",0,0,1,900]),
        ("profile",["--preview-settings-tab",10,0,1,900]),
        ("notifications",["--preview-notification-center"]),
        ("clipboard",["--preview-clipboard"]),
        ("agent",["--preview-agent-drawer",0,432,720,1]),
        ("tray",["--preview-surface","tray",1]),
    ]:
        add(f"{name}-paper",args,theme="Paper")
    add("start-opaque",["--preview-start-design","home",620,620,1],material="Opaque")
    add("lock-paper",["--preview",640,480,1,"idle"],theme="Paper",exe="lock")
    add("settings-icons-paper",["--preview-settings-tab",18,0,1,900],theme="Paper")
    for name,args in [("panel",["--preview-panel",1280,2,3]),("start",["--preview-start-design","home",480,520,2]),("runner",["--preview-runner-frame",2,1000,"fixture"]),("settings",["--preview-settings-tab",1,0,2,900])]:
        add(f"{name}-tundra-2x",args,theme="Tundra")
    return cases


def render(opts):
    fixtures=opts.fixtures.resolve()
    out=opts.output.resolve()
    out.mkdir(parents=True,exist_ok=True)
    env,base,shot,mixed,history=prepare(fixtures)
    original_history=history.read_bytes()
    cases=matrix()
    if opts.extra:
        cases += json.loads(opts.extra.read_text(encoding="utf-8"))
    executables={"shell":opts.shell.resolve(),"lock":opts.lock.resolve()}
    if opts.chooser:
        executables["chooser"]=opts.chooser.resolve()
        for mode in ("image","directory","save"):
            for scale, theme in ((1,"Sangui"),(2,"Sangui"),(1,"Paper")):
                cases.append(dict(name=f"native-chooser-{mode}-{scale}x-{theme.lower()}",args=[mode,str(scale),theme],theme=theme,material="Soft",config="",exe="chooser"))
    records=[]
    errors=[]
    for c in cases:
        cfg=base.format(theme=c.get("theme","Sangui"),material=c.get("material","Soft"))+c.get("config","")
        write(fixtures/"config"/"sangui"/"config.ini",cfg)
        file=out/(c["name"]+".png")
        args=[a.replace("{shot}",str(shot)).replace("{mixed}",str(mixed)) for a in c["args"]]
        cmd=[str(executables[c.get("exe","shell")]),*args,str(file)]
        try:
            subprocess.run(cmd,env=env,check=True,timeout=20,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
            with Image.open(file) as im:
                rgba=im.convert("RGBA")
                record={**c,"width":rgba.width,"height":rgba.height,"png_sha256":digest(file),
                        "rgba_sha256":hashlib.sha256(rgba.tobytes()).hexdigest(),
                        "config_sha256":hashlib.sha256(cfg.encode()).hexdigest()}
            if opts.repeat:
                repeated=out/(c["name"]+".repeat.png")
                subprocess.run([*cmd[:-1],str(repeated)],env=env,check=True,timeout=20,stdout=subprocess.DEVNULL,stderr=subprocess.PIPE)
                with Image.open(repeated) as im:
                    same=hashlib.sha256(im.convert("RGBA").tobytes()).hexdigest()==record["rgba_sha256"]
                record["repeat_equal"]=same
                if same:
                    repeated.unlink()
                else:
                    errors.append(f"{c['name']}: nondeterministic repeat")
            records.append(record)
        except (OSError,subprocess.SubprocessError) as err:
            errors.append(f"{c['name']}: {err}")
    if history.read_bytes()!=original_history:
        errors.append("fixture history changed during rendering")
    manifest={"schema":1,"revision":opts.revision,"fixtures":str(fixtures),
              "executables":{k:digest(v) for k,v in executables.items()},
              "fixture_assets_sha256":{p.name:digest(p) for p in sorted((fixtures/"assets").glob("*.png"))},
              "records":records,"errors":errors}
    write(out/"manifest.json",json.dumps(manifest,ensure_ascii=False,indent=2)+"\n")
    print(f"{len(records)}/{len(cases)} native fixture PNGs; {len(errors)} errors. manifest SHA-256 {digest(out/'manifest.json')}")
    for error in errors: print(error,file=sys.stderr)
    return bool(errors)


def compare(opts):
    before=opts.before.resolve()
    after=opts.after.resolve()
    dest=opts.diff.resolve()
    dest.mkdir(parents=True,exist_ok=True)
    a=json.loads((before/"manifest.json").read_text())
    b=json.loads((after/"manifest.json").read_text())
    ar={r["name"]:r for r in a["records"]}
    br={r["name"]:r for r in b["records"]}
    issues=[]
    if a["errors"] or b["errors"]: issues.append("render manifest contains failures")
    if a["fixture_assets_sha256"]!=b["fixture_assets_sha256"]: issues.append("fixture assets changed")
    if set(ar)!=set(br): issues.append("fixture case names differ")
    report=[]
    for name in sorted(set(ar)&set(br)):
        if any(ar[name][k]!=br[name][k] for k in ("args","theme","material","config_sha256")):
            issues.append(f"{name}: fixture config/case changed")
        with Image.open(before/(name+".png")) as x,Image.open(after/(name+".png")) as y:
            x=x.convert("RGBA");y=y.convert("RGBA")
            if x.size!=y.size:
                report.append({"name":name,"before":x.size,"after":y.size,"geometry_changed":True})
                issues.append(f"{name}: geometry changed")
                continue
            delta=ImageChops.difference(x,y)
            bands=delta.split()
            mask=bands[0]
            for band in bands[1:]:mask=ImageChops.lighter(mask,band)
            bbox=mask.getbbox()
            pixels=sum(mask.histogram()[1:])
            alpha=sum(bands[3].histogram()[1:])
            result={"name":name,"dimensions":x.size,"changed_pixels":pixels,"changed_percent":100*pixels/(x.width*x.height),"max_channel_delta":max(b.getextrema()[1] for b in bands),"alpha_changed_pixels":alpha,"bounds":bbox}
            report.append(result)
            if pixels:
                issues.append(f"{name}: {pixels} changed pixels; alpha {alpha}; bbox {bbox}")
                # Keep visible before/after/difference with opaque background to expose alpha edges.
                w,h=x.size
                sheet=Image.new("RGB",(w*3,h),"#505050")
                sheet.paste(x,(0,0),x);sheet.paste(y,(w,0),y)
                bright=mask.point(lambda p:min(255,p*5)).convert("RGB")
                sheet.paste(bright,(2*w,0))
                sheet.save(dest/(name+".png"))
    write(dest/"comparison.json",json.dumps({"before":a["revision"],"after":b["revision"],"issues":issues,"results":report},indent=2)+"\n")
    print(f"Compared {len(report)} fixtures; {len(issues)} differences/issues.")
    for issue in issues: print(issue)
    return bool(issues)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    sub=parser.add_subparsers(dest="command",required=True)
    p=sub.add_parser("render")
    p.add_argument("--shell",type=Path,required=True)
    p.add_argument("--lock",type=Path,required=True)
    p.add_argument("--fixtures",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    p.add_argument("--revision",required=True)
    p.add_argument("--repeat",action="store_true")
    p.add_argument("--extra",type=Path)
    p.add_argument("--chooser",type=Path)
    c=sub.add_parser("compare");c.add_argument("--before",type=Path,required=True);c.add_argument("--after",type=Path,required=True);c.add_argument("--diff",type=Path,required=True)
    opts=parser.parse_args()
    return int(render(opts) if opts.command=="render" else compare(opts))
if __name__=="__main__":
    raise SystemExit(main())
