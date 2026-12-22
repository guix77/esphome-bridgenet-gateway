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
        write_status="confirmed"
        disconnected=False
        def __init__(self,*args,**kwargs):
            assert kwargs['provide_time'] is False
        async def connect(self,**kwargs): pass
        async def disconnect(self): Client.disconnected=True
        async def list_entities_services(self):
            return [],[SimpleNamespace(name=s) for s in ('research_read','research_read_cached','research_session','research_stats','research_cache','research_write_session','research_write_setting','research_write_clock','research_write_holidays','research_resume','research_transaction')]
        def subscribe_logs(self,callback,**kwargs): self.callback=callback
        async def execute_service(self,service,data):
            Client.calls.append((service.name,data))
            if service.name in ('research_read','research_read_cached'):
                records=[{'kind':'request','status':'rejected' if Client.reject else 'accepted','request_id':data['request_id']}]
                if not Client.reject:
                    records+=[{'kind':'result','status':'ok' if data['destination']!=0xfe else 'broadcast_sent','request_id':data['request_id']}]
                    if data['destination']==0xfe and Client.candidate:
                        records+=[{'kind':'frame','status':'broadcast_candidate','request_id':data['request_id']}]
                    if data['destination']==0xfe:
                        records+=[{'kind':'result','status':'ok' if Client.candidate else 'response_timeout','request_id':data['request_id']}]
            elif service.name=='research_transaction':
                records=[{'kind':'transaction_result','status':Client.write_status,'request_id':data['request_id']}]
            elif service.name.startswith('research_write_') and service.name!='research_write_session':
                records=[{'kind':'write_result','status':Client.write_status,'request_id':data['request_id']}]
            elif service.name=='research_cache':
                records=[{'kind':'cache_result','status':'completed','request_id':-1}]
            elif service.name=='research_resume':
                records=[{'kind':'acquisition','status':'resumed','request_id':-1}]
            else: records=[{'kind':'write_session' if service.name=='research_write_session' else 'session','status':'armed','request_id':-1}]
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


def test_write_is_typed_never_arms_and_never_retries(fake_api):
    client, _, path = fake_api
    args = parser().parse_args(['--host','192.0.2.1','--secrets',str(path/'secrets.yaml'),
                               'write','6126','550','--output',str(path/'write.jsonl')])
    client.write_status = 'unconfirmed'
    with pytest.raises(ValueError, match='unconfirmed'): asyncio.run(live(args))
    assert len(client.calls) == 1 and client.calls[0][0] == 'research_write_setting'
    assert client.calls[0][1]['value'] == 550


def test_clock_uses_explicit_device_local_fields(fake_api):
    client, _, path = fake_api
    args = parser().parse_args(['--host','192.0.2.1','--secrets',str(path/'secrets.yaml'),
                               'clock','2026-12-15T12:34','--output',str(path/'clock.jsonl')])
    asyncio.run(live(args))
    assert client.calls[0][0] == 'research_write_clock'
    assert client.calls[0][1]['minute'] == 34


def test_active_holidays_need_explicit_flag(fake_api):
    client, _, path = fake_api
    args = parser().parse_args(['--host','192.0.2.1','--secrets',str(path/'secrets.yaml'),
                               'holidays','--until','2026-12-20T12:00','--output',str(path/'holiday.jsonl')])
    with pytest.raises(ValueError, match='explicit reference flag'):asyncio.run(live(args))
    assert not client.calls


def test_clock_read_never_sends_a_query(fake_api):
    client, _, path = fake_api
    args = parser().parse_args(['--host','192.0.2.1','--secrets',str(path/'secrets.yaml'),
                               'clock-read','--seconds','1','--output',str(path/'clock-passive.jsonl')])
    with pytest.raises(ValueError, match='no passive 2070'):asyncio.run(live(args))
    assert client.calls == [] and client.disconnected


def test_resume_never_arms_research_or_writes(fake_api):
    client, _, path = fake_api
    args = parser().parse_args(['--host','192.0.2.1','--secrets',str(path/'secrets.yaml'),'resume'])
    asyncio.run(live(args))
    assert client.calls == [('research_resume', {})] and client.disconnected


def test_raw_transaction_never_arms_and_preserves_payload(fake_api):
    client,_,path=fake_api
    client.write_status="completed"
    args=parser().parse_args(['--host','192.0.2.1','--secrets',str(path/'secrets.yaml'),
        'transaction','--destination','52','--command','2345','--payload','01 a9 aa',
        '--output',str(path/'raw.jsonl')])
    asyncio.run(live(args))
    assert [name for name,_ in client.calls]==['research_transaction']
    assert client.calls[0][1]['payload']=='01a9aa'
    assert 'requires_write' not in client.calls[0][1]
    assert client.disconnected


def test_raw_rejection_never_resends(fake_api):
    client,_,path=fake_api
    client.write_status="rejected"
    args=parser().parse_args(['--host','192.0.2.1','--secrets',str(path/'secrets.yaml'),
        'transaction','--destination','52','--command','2345',
        '--output',str(path/'raw.jsonl')])
    with pytest.raises(ValueError,match='transaction rejected'):
        asyncio.run(live(args))
    assert len(client.calls)==1


def test_raw_deferred_selector_must_be_bounded(fake_api):
    client,_,path=fake_api
    args=parser().parse_args(['--host','192.0.2.1','--secrets',str(path/'secrets.yaml'),
        'transaction','--destination','52','--command','2345','--response-command','3456',
        '--output',str(path/'raw.jsonl')])
    with pytest.raises(ValueError,match='bounded nonzero'):
        asyncio.run(live(args))
    assert not client.calls


def test_holiday_deadline_covers_queue_and_confirmation():
    p = parser()
    assert p.parse_args(['holidays', '--stop', '--output', 'unused.jsonl']).timeout == 405
    assert p.parse_args(['clock', '2026-12-29T18:30', '--output', 'unused.jsonl']).timeout == 75
    assert p.parse_args(['write', '0220', '1', '--output', 'unused.jsonl']).timeout == 75


def test_cache_waits_for_stream_completion(fake_api):
    client,make_args,path=fake_api
    args=make_args();args.operation='cache';args.max_age_ms=60000
    asyncio.run(live(args))
    assert client.calls==[('research_cache',{'max_age_ms':60000})]
    assert 'cache_result' in (path/'capture.jsonl').read_text()
