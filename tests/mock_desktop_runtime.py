#!/usr/bin/env python3
"""Actual daemon, a private mock compositor, late output geometry and widget map.

Only run under the CI fixture's disposable named Unix socket environment.
"""
from clipboard_integration import ClipboardServer,until,words,string,read_string
import os,socket,struct,subprocess,sys,tempfile,threading,time
from pathlib import Path

class Display(ClipboardServer):
    def __init__(self,conn,probe=False):
        super().__init__(conn)
        self.probe=probe
        self.globals=[(n,i,4 if i=='wl_output' else v) for n,i,v in self.globals if i!='ext_data_control_manager_v1']
        self.namespace=None;self.inputs=[];self.regions={};self.initial=False
    def geometry(self):
        self.send(self.output,1,words(1,800,600,60000))
        self.send(self.output,2)
    def request(self,oid,op,p):
        kind=self.objects[oid];vals=struct.unpack('='+'I'*(len(p)//4),p)
        if kind=='registry' and op==0:
            iface,_=read_string(p,4)
            super().request(oid,op,p)
            if iface=='wl_output':
                self.send(self.output,4,string('DP-1'));self.send(self.output,2)
                if not self.probe:self.geometry()
            return
        if kind=='zwlr_layer_shell_v1' and op==0:
            self.layer,surface,output,layer=vals[:4];self.namespace,_=read_string(p,16)
            assert surface==self.surface and output==self.output
            assert layer==(1 if self.namespace=='sangui-desktop-widget' else 2),(layer,self.namespace)
            self.objects[self.layer]='layer';return
        if kind=='wl_compositor' and op==1:self.regions[vals[0]]=[]
        if kind=='region' and op==1:self.regions[oid].append(vals)
        if kind=='wl_surface' and op==5:self.inputs.append(list(self.regions.get(vals[0],[])))
        if kind=='wl_surface' and op==6 and not self.initial:
            self.initial=True
            if self.namespace=='sangui-desktop-widget':
                assert self.layer_props[0]==(240,108) and self.layer_props[1]==(5,) and self.layer_props[2]==(0,) and self.layer_props[4]==(0,),self.layer_props
                assert self.layer_props[3]==(24,0,0,24),self.layer_props
                assert self.inputs and not self.inputs[-1]
        super().request(oid,op,p)

def main():
    binary=Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix='sangui-desktop-lifecycle-') as tmp,socket.socket(socket.AF_UNIX) as listener:
        listener.bind(str(Path(tmp)/'wayland-fixture'));listener.listen(5);listener.settimeout(8)
        env=dict(os.environ,XDG_RUNTIME_DIR=tmp,XDG_CONFIG_HOME=tmp,WAYLAND_DISPLAY='wayland-fixture',XDG_DATA_HOME=tmp,XDG_DATA_DIRS=tmp)
        for key in ('WAYLAND_SOCKET','NIRI_SOCKET','HYPRLAND_INSTANCE_SIGNATURE','DBUS_SESSION_BUS_ADDRESS'):env.pop(key,None)
        config=Path(tmp)/'sangui'/'config.ini';config.parent.mkdir()
        config.write_text('[desktop-widgets]\nenabled=true\nclock=true\nmedia=false\nresources=false\noutput=DP-1\n[wallpaper]\nmanaged=false\n[notifications]\nenabled=false\n[clipboard]\nenabled=false\n[animations]\nscheme=off\n')
        proc=subprocess.Popen([binary],env=env,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        servers=[]
        def accept(probe=False):
            conn,_=listener.accept();s=Display(conn,probe);servers.append(s);threading.Thread(target=s.serve,daemon=True).start();return s
        try:
            root=accept(True);panel=accept()
            until(lambda:panel.frames,servers)
            assert root.output and not root.frames and panel.namespace=='sangui'
            listener.settimeout(.2)
            try:
                unexpected,_=listener.accept();unexpected.close()
                raise AssertionError('desktop widget mapped with no output geometry')
            except socket.timeout:pass
            listener.settimeout(8)
            # No config reload or restart: a late compositor output mode alone must map the card.
            root.geometry()
            widget=accept()
            until(lambda:widget.frames,servers)
            assert widget.namespace=='sangui-desktop-widget' and widget.frames[0][1:3]==(240,108)
            # Duplicate metadata must not create another surface.
            root.geometry();listener.settimeout(.2)
            try:
                unexpected,_=listener.accept();unexpected.close()
                raise AssertionError('unchanged geometry recreated a layer')
            except socket.timeout:pass
            subprocess.run([binary,'stop'],env=env,check=True,timeout=5)
            out,err=proc.communicate(timeout=5);assert proc.returncode==0,(out,err)
            print('PASS: actual daemon maps dormant desktop card after late compositor geometry without reload, passive bottom layer, no duplicate mapping')
        finally:
            if proc.poll() is None:proc.kill();proc.wait()
if __name__=='__main__':main()
