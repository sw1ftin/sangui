#!/usr/bin/env python3
"""Synthetic ACP agent: no network, credentials or real tools."""
import json, os, sys
mode = sys.argv[1] if len(sys.argv)>1 else 'normal'

def send(message):
    data = (json.dumps({'jsonrpc':'2.0', **message}, ensure_ascii=False)+'\n').encode()
    os.write(1,data[:11]); os.write(1,data[11:])

def result(id, **fields): send({'id':id,'result':fields})
def update(kind, **fields): send({'method':'session/update','params':{'sessionId':'fixture-id','update':{'sessionUpdate':kind,**fields}}})

pending = None
for line in sys.stdin:
    m=json.loads(line); method=m.get('method'); id=m.get('id')
    if method=='initialize':
        assert m['params']['clientCapabilities']=={}
        if mode=='malformed': os.write(1,b'not json\n'); break
        if mode=='eof': break
        if mode=='oversize': os.write(1,b'x'*(256*1024+1)); break
        caps={} if mode=='unsupported' else {'loadSession':True,'sessionCapabilities':{'list':{},'resume':{}}}
        result(id,protocolVersion=1 if mode!='version' else 2,agentCapabilities=caps)
    elif method=='session/new':
        assert m['params']['mcpServers']==[] and os.path.isabs(m['params']['cwd'])
        result(id,sessionId='fixture-id')
    elif method=='session/list': result(id,sessions=[{'sessionId':'fixture-id','cwd':os.getcwd()}])
    elif method=='session/load':
        assert m['params']['sessionId']=='fixture-id'; result(id)
    elif method=='session/prompt':
        assert m['params']['sessionId']=='fixture-id' and m['params']['prompt'][0]['text']=='say "hello"\n$HOME'
        pending=id
        update('agent_message_chunk',content={'type':'text','text':'Hi '})
        update('agent_message_chunk',content={'type':'text','text':'мир'})
        update('tool_call',toolCallId='t',title='Synthetic file read',status='pending')
        send({'id':'r-1','method':'session/request_permission','params':{'sessionId':'fixture-id','toolCall':{'toolCallId':'t','title':'Synthetic permission','rawInput':{'path':'fictional.txt'}},'options':[{'kind':'allow_always','optionId':'always','name':'Always allow'},{'kind':'allow_once','optionId':'once','name':'Allow once'},{'kind':'reject_once','optionId':'deny','name':'Deny'}]}})
    elif id=='r-1':
        expect='once' if mode=='approve' else 'deny'
        assert m['result']['outcome']=={'outcome':'selected','optionId':expect}
        if mode!='cancel': result(pending,stopReason='end_turn');pending=None
    elif method=='session/cancel':
        assert pending is not None;result(pending,stopReason='cancelled');pending=None
    else: raise AssertionError(m)
