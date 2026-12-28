"""Isolated optional pactl transport; never accesses the real audio server."""
import json
import os
import pathlib
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory() as temp:
    root = pathlib.Path(temp)
    state = root / "state.json"
    state.write_text(json.dumps({"volume": 58, "mute": False, "sink": "speaker", "source": "mic"}))
    pactl = root / "pactl"
    pactl.write_text(r"""#!/usr/bin/python3
import json, os, pathlib, sys, time
p=pathlib.Path(os.environ['MIXER_STATE'])
s=json.loads(p.read_text())
args=sys.argv[1:]
def volume(n):return {'mono':{'value':round(n*65536/100)}}
if args==['--format=json','info']:
 print(json.dumps({'default_sink_name':s['sink'],'default_source_name':s['source']}))
elif args==['--format=json','list','sink-inputs']:
 delay=pathlib.Path(os.environ['MIXER_DELAY'])
 if delay.exists():
  delay.unlink()
  pathlib.Path(os.environ['MIXER_CAPTURED']).write_text('captured')
  time.sleep(0.25)
 print(json.dumps([{'index':42,'client':5,'volume':volume(s['volume']),'mute':s['mute'],'properties':{'application.name':'Browser','application.icon_name':'chromium','object.serial':'99' if pathlib.Path(os.environ['MIXER_STALE']).exists() else '11'}},{'index':43,'client':6,'volume':volume(40),'mute':False,'properties':{'application.name':'Music','application.icon_name':'/tmp/not-an-icon'}},{'index':-1,'client':7}]))
elif args==['--format=json','list','sinks']:
 print(json.dumps([{'index':9,'name':'speaker','description':'Speakers','volume':volume(58),'mute':False},{'index':10,'name':'headphones','description':'Headphones','volume':volume(72),'mute':False}]))
elif args==['--format=json','list','sources']:
 print(json.dumps([{'index':11,'name':'mic','description':'Microphone','volume':volume(54),'mute':False},{'index':12,'name':'usb_mic','description':'USB microphone','volume':volume(60),'mute':False}]))
elif args==['set-sink-input-volume','42','37%']:s['volume']=37
elif args==['set-sink-input-mute','42','1']:s['mute']=True
elif args==['set-default-sink','10']:s['sink']='headphones'
elif args==['set-default-source','12']:s['source']='usb_mic'
elif args==['set-sink-input-volume','42','25%']:s['volume']=25
else:sys.exit(1)
if args[0].startswith('set-'):p.write_text(json.dumps(s))
""")
    pactl.chmod(0o700)
    env = {**os.environ, "PATH": temp, "MIXER_STATE": str(state), "MIXER_STALE": str(root / "stale"), "MIXER_DELAY": str(root / "delay"), "MIXER_CAPTURED": str(root / "captured")}
    subprocess.run([sys.argv[1]], env=env, check=True, timeout=30)
    assert json.loads(state.read_text()) == {"volume": 37, "mute": True, "sink": "headphones", "source": "usb_mic"}
