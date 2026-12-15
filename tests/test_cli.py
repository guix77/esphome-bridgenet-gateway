import asyncio
import json
from types import SimpleNamespace
import pytest
from bridgenet_cli.main import live, parser

@pytest.fixture
def fake_api(monkeypatch, tmp_path):
    import aioesphomeapi
    class Client:
        calls=[]
        reject=False
        candidate=True
        disconnected=False
        def __init__(self,*args,**kwargs): pass
        async def connect(self,**kwargs): pass
        async def disconnect(self): Client.disconnected=True
        async def list_entities_services(self):
            return [],[SimpleNamespace(name=s) for s in ('research_read','research_session','research_stats')]
        def subscribe_logs(self,callback,**kwargs): self.callback=callback
        async def execute_service(self,service,data):
            Client.calls.append((service.name,data))
            if service.name=='research_read':
                records=[{'kind':'request','status':'rejected' if Client.reject else 'accepted','request_id':data['request_id']}]
                if not Client.reject:
                    records+=[{'kind':'result','status':'ok' if data['destination']!=0xfe else 'broadcast_sent','request_id':data['request_id']}]
                    if data['destination']==0xfe and Client.candidate:
                        records+=[{'kind':'frame','status':'broadcast_candidate','request_id':data['request_id']}]
            else: records=[{'kind':'session','status':'armed','request_id':-1}]
            for i,r in enumerate(records):
                self.callback(SimpleNamespace(message='BN '+json.dumps({'v':1,'boot':1,'seq':i+1,**r})))
    async def immediate_timeout(awaitable,timeout):
        awaitable.close()
        raise TimeoutError
    monkeypatch.setattr(aioesphomeapi,'APIClient',Client)
    monkeypatch.setattr(asyncio,'wait_for',immediate_timeout)
    secrets=tmp_path/'secrets.yaml';secrets.write_text('api_encryption_key: private-test-value\n')
    def args(dst='7c'):
        return parser().parse_args(['--host','192.0.2.1','--secrets',str(secrets),'read','--destination',dst,'--command','2001' if dst=='fe' else '2000','6313','--output',str(tmp_path/'capture.jsonl')])
    return Client,args,tmp_path


def test_read_never_arms_session_and_closes(fake_api):
    client,args,path=fake_api
    asyncio.run(live(args()))
    assert client.disconnected
    assert [name for name,_ in client.calls]==['research_read']
    capture=(path/'capture.jsonl').read_text()
    assert 'private-test-value' not in capture
    with pytest.raises(FileExistsError): asyncio.run(live(args()))


def test_rejected_read_fails(fake_api):
    client,args,_=fake_api;client.reject=True
    with pytest.raises(ValueError,match='rejected'):asyncio.run(live(args()))
    assert client.disconnected


def test_broadcast_without_candidate_fails(fake_api):
    client,args,_=fake_api;client.candidate=False
    with pytest.raises(ValueError,match='no candidate'):asyncio.run(live(args('fe')))


def test_broadcast_candidate_succeeds(fake_api):
    _,args,_=fake_api
    asyncio.run(live(args('fe')))
