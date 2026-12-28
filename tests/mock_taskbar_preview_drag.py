#!/usr/bin/env python3
"""Two independent Wayland connections; real compositor pointer event routing."""
from mock_wayland import Server,words
from pathlib import Path
import os,socket,struct,subprocess,sys,tempfile,time,threading,select
class Surface(Server):
 def __init__(self,conn,popup):
  super().__init__(conn);self.popup=popup;self.globals=[(a,b,4 if b=='zwlr_layer_shell_v1' else c) for a,b,c in self.globals];self.globals += [(6,'hyprland_focus_grab_manager_v1',1),(7,'wp_cursor_shape_manager_v1',1)];self.grabs=0;self.mapped=threading.Event();self.error=None
 def request(self,oid,op,p):
  kind=self.objects[oid];v=struct.unpack('='+'I'*(len(p)//4),p)
  if kind=='zwlr_layer_shell_v1' and op==0:
   self.layer,surface,output,layer=v[:4];assert self.surface==surface and layer==2;self.objects[self.layer]='layer';return
  if kind=='wl_surface' and op==6 and not self.frames and not self.pending_buffer and self.popup:
   assert self.layer_props[0]==(332,132) and self.layer_props[2]==(0,)
   self.serial+=1;self.send(self.layer,0,words(self.serial,332,132));return
  if kind=='wp_cursor_shape_manager_v1' and op==1:self.objects[v[0]]='cursor-device';return
  if kind=='cursor-device' and op==1:return
  if (kind,op) in [('cursor-device',0),('wp_cursor_shape_manager_v1',0),('zwlr_layer_shell_v1',1)]:self.delete(oid);return
  if kind=='hyprland_focus_grab_manager_v1' and op==0:self.grabs+=1;self.objects[v[0]]='focus-grab';return
  if kind=='focus-grab' and op in (0,1,2):return
  if (kind,op) in [('hyprland_focus_grab_manager_v1',1),('focus-grab',3)]:self.delete(oid);return
  if kind=='wl_surface' and op==3:self.objects[v[0]]='frame';self.send(v[0],0,words(0));self.delete(v[0]);return
  super().request(oid,op,p)
  if self.frames:
   self.mapped.set()
   if kind=='wl_surface' and op==6:self.send(self.frames[-1][0],0)
 def run(self):
  try:
   while True:self.pump(time.monotonic()+8)
  except (BrokenPipeError,ConnectionResetError):pass
  except AssertionError as e:
   if str(e)!='client disconnected unexpectedly':self.error=e
  except Exception as e:self.error=e
  finally:self.close()
with tempfile.TemporaryDirectory() as d:
 a,b=socket.socketpair();c,e=socket.socketpair();env=dict(os.environ,XDG_CONFIG_HOME=d,WAYLAND_SOCKET=str(a.fileno()),FIXTURE_POPUP_SOCKET=str(c.fileno()),SANGUI_TASKBAR_TRACE='1');env.pop('WAYLAND_DISPLAY',None)
 proc=subprocess.Popen([Path(sys.argv[1]).resolve(),'transport'],env=env,pass_fds=(a.fileno(),c.fileno()),stdout=subprocess.PIPE,stderr=subprocess.PIPE);a.close();c.close()
 panel,popup=Surface(b,False),Surface(e,True);ts=[threading.Thread(target=x.run,daemon=True) for x in (panel,popup)]
 for t in ts:t.start()
 try:
  assert panel.mapped.wait(4);panel.send(panel.pointer,0,words(20,panel.surface,120*256,20*256));assert popup.mapped.wait(4)
  assert popup.grabs==0
  assert panel.layer_props[2]==(40,) and popup.layer_props[3][2]==6 # zone-aware placement stays above the panel
  # Hover a previously mapped preview then return to the original taskbar icon.
  panel.send(panel.pointer,1,words(21,panel.surface));popup.send(popup.pointer,0,words(22,popup.surface,20*256,20*256))
  assert select.select([proc.stdout],[],[],3)[0];assert proc.stdout.readline()==b'preview hovered\n'
  popup.send(popup.pointer,1,words(23,popup.surface));panel.send(panel.pointer,0,words(24,panel.surface,120*256,20*256));panel.send(panel.pointer,3,words(25,0,0x110,1))
  assert select.select([proc.stdout],[],[],3)[0];line=proc.stdout.readline().split();assert line[:4]==[b'preview',b'dismissed',b'on',b'press'];dest=int(line[4])
  # The compositor's implicit grab continues on the panel after the popup disappears.
  panel.send(panel.pointer,2,words(1,dest*256,20*256));time.sleep(.03);panel.send(panel.pointer,3,words(22,2,0x110,0))
  out,err=proc.communicate(timeout=4);assert proc.returncode==0,(out,err)
  assert not panel.error and not popup.error,(panel.error,popup.error)
  trace=err.decode().splitlines();events=[line.split()[3] for line in trace if line.startswith('sangui-taskbar:')]
  assert all(x in events for x in ('enter','leave','press','armed','drag-start','release','drop-target')),trace
  assert not any('Fixture' in line for line in trace),trace
  print(out.decode().strip());print('PASS: opt-in trace contains event geometry only')
 finally:
  if proc.poll() is None:proc.kill();proc.wait()
  b.close();e.close()
