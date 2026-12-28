#!/usr/bin/env python3
"""Frozen pre-refactor C order for actual settings metadata; exercise Blood ranker."""
import pathlib, subprocess, sys
binary=pathlib.Path(sys.argv[1]).resolve()
cases={
 "clipboard":"48,54","wallpaper video":"28,29,30,31,33,32",
 "absolutely no such setting":"","PROFILE NAME":"0","  panel  gap  ":"39,35",
 "lock motion":"63,64","file chooser":"51","  ICONS ":"42,16,69",
 "motion motion":"63,64,6","\t\n":"","background":"5,60,23,28",
 "Settings":"21","Plugins & permissions":"67","name":"0","rotation":"",
}
import os,tempfile
with tempfile.TemporaryDirectory() as d:
 env=dict(os.environ,XDG_CONFIG_HOME=d,XDG_STATE_HOME=d,XDG_DATA_HOME=d,XDG_RUNTIME_DIR=d)
 for query,want in cases.items():
  have=subprocess.check_output([binary,"--preview-settings-ranks",query],env=env,text=True).strip()
  assert have==want,(query,have,want)
print("PASS: actual Blood settings ranker preserves frozen ordered IDs across 15 queries")
