#!/usr/bin/env python3
"""Private Wayland notifier server: inert lifecycle only, not a desktop."""
import socket, subprocess, sys
from mock_wayland import Server, read_string, words, U32

class Idle(Server):
    def __init__(self, conn):
        super().__init__(conn)
        self.globals=[(1,'wl_seat',1),(2,'ext_idle_notifier_v1',2)]
        self.timers={}
        self.round=0

    def request(self, oid, op, payload):
        kind=self.objects[oid]
        if kind=='registry' and op==0:
            iface,end=read_string(payload,4)
            version=U32.unpack_from(payload,end)[0]
            assert version==1
        if kind=='ext_idle_notifier_v1' and op==1:
            new,timeout,seat=(U32.unpack_from(payload,i)[0] for i in (0,4,8))
            assert self.objects[seat]=='wl_seat'
            self.objects[new]='timer';self.timers[new]=timeout
        elif kind=='timer' and op==0:
            del self.timers[oid];self.delete(oid)
        elif kind=='ext_idle_notifier_v1' and op==0:
            self.delete(oid)
        elif kind=='display' and op==0:
            self.round+=1
            if self.round==2:
                assert sorted(self.timers.values())==[300000,600000]
                for timer in self.timers:self.send(timer,0)
            elif self.round==3:
                for timer in self.timers:self.send(timer,1)
            elif self.round==4:
                assert sorted(self.timers.values())==[90000,180000,300000]
                for timer in self.timers:self.send(timer,0)
            elif self.round==5:assert not self.timers
            super().request(oid,op,payload)
        else:super().request(oid,op,payload)

a,b=socket.socketpair()
p=subprocess.Popen([sys.argv[1],str(b.fileno())],pass_fds=(b.fileno(),))
b.close();s=Idle(a)
try:
    import time
    deadline=time.monotonic()+10
    while s.round<5:s.pump(deadline)
    assert p.wait(timeout=5)==0
finally:
    if p.poll() is None:p.kill();p.wait()
    s.close();a.close()
