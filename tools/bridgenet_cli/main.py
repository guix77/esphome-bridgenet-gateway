import argparse
import asyncio
import json
import sys
import uuid
from collections import Counter
from pathlib import Path
from .capture import CaptureWriter, Replay
from .payload import decode_telegram
from .aquanext import interpret


def parser():
    p = argparse.ArgumentParser(description="BridgeNet API capture and bounded read-only research")
    p.add_argument("--host", help="Explicit LAN IP, required for live commands")
    p.add_argument("--secrets", type=Path, default=Path("secrets.yaml"))
    sub = p.add_subparsers(dest="operation", required=True)
    cap = sub.add_parser("capture"); cap.add_argument("--seconds", type=float, default=60)
    cap.add_argument("--output", type=Path, required=True)
    sub.add_parser("stats")
    session = sub.add_parser("session"); session.add_argument("seconds", type=int, choices=range(301), metavar="0..300")
    for name in ("read", "scan"):
        r = sub.add_parser(name)
        r.add_argument("--destination", type=lambda v:int(v,16), required=True)
        r.add_argument("--command", type=lambda v:int(v,16), choices=(0x2000,0x2001), required=True)
        r.add_argument("registers", nargs="+", type=lambda v:int(v,16))
        r.add_argument("--output", type=Path, required=True)
    replay = sub.add_parser("replay"); replay.add_argument("path", type=Path)
    diff = sub.add_parser("diff"); diff.add_argument("before",type=Path); diff.add_argument("after",type=Path)
    return p


def summary(path):
    replay = Replay(); states = Counter(); values = Counter()
    registers = Counter(); payloads = Counter()
    for line in path.read_text().splitlines():
        record = json.loads(line)
        for tg in replay.feed(record):
            states[tg.status] += 1
            decoded = decode_telegram(tg)
            payloads[decoded['status']] += 1
            for r in decoded['registers']:
                if r['request']: continue
                registers[(r['device'], r['id'], r['raw'], r['flag'], r['limits'], r['available'], decoded['status'], tg.pbsb)] += 1
            values[(tg.src,tg.dst,tg.pbsb,tg.data.hex(), None if tg.reply is None else tg.reply.hex())] += 1
    for tg in replay.finish(): states[tg.status] += 1
    return {"statuses":dict(states), "payload_statuses":dict(payloads),
            "registers":[{"device":k[0], "id":f"{k[1]:04x}", "raw":k[2], "flag":k[3],
                          "limits":k[4], "available":k[5], "status":k[6], "command":k[7], "count":v,
                          "aquanext":interpret(k[0], int(k[7],16), k[1], bytes.fromhex(k[2])) if k[6]=='ok' else None}
                         for k,v in sorted(registers.items(), key=lambda item:str(item[0]))], "telegrams":[{"key":list(k),"count":v} for k,v in sorted(values.items(), key=lambda item:str(item[0]))]}


async def live(args):
    import aioesphomeapi as api
    import yaml
    if not args.host:
        raise ValueError("--host IP is required")
    if args.operation == "capture" and not 0 < args.seconds <= 86400:
        raise ValueError("capture duration must be in (0, 86400]")
    if args.operation in ("read", "scan") and (len(args.registers)>20 or (args.operation=="read" and len(args.registers)!=1)):
        raise ValueError("read takes one register; scan takes at most 20 explicit registers")
    secrets = yaml.safe_load(args.secrets.read_text())
    client = api.APIClient(args.host, 6053, "", noise_psk=secrets["api_encryption_key"])
    output = getattr(args,"output",None)
    if output:
        output.parent.mkdir(parents=True,exist_ok=True)
    # Exclusive creation prevents overwriting a reference capture.
    stream = output.open("x") if output else sys.stdout
    writer = CaptureWriter(stream)
    stop = asyncio.Event()
    async def disconnected(expected):
        writer.write({"v":1,"kind":"disconnect","expected":expected}); stop.set()
    async def wait(seconds):
        try: await asyncio.wait_for(stop.wait(),seconds)
        except TimeoutError: return
        raise ConnectionError("API disconnected; capture contains an explicit gap")
    try:
        await client.connect(on_stop=disconnected,login=True)
        writer.write({"v":1,"kind":"connect","session":str(uuid.uuid4())})
        _, services = await client.list_entities_services()
        services = {s.name:s for s in services}
        async def action(name, data):
            service = next((s for key,s in services.items() if key==name or key.endswith("_"+name)),None)
            if service is None: raise ValueError(f"missing firmware action: {name}")
            await client.execute_service(service,data)
        results = {}
        def on_log(msg):
            from .capture import parse_log
            writer.log(msg.message)
            record = parse_log(msg.message)
            if record and record.get("kind") in ("request", "result", "session", "frame", "response"):
                results.setdefault(record.get("request_id", -1), []).append(record)
        client.subscribe_logs(on_log,log_level=api.LogLevel.LOG_LEVEL_INFO,dump_config=False)
        if args.operation == "capture": await wait(args.seconds)
        elif args.operation == "stats":
            await action("research_stats",{}); await wait(2)
        elif args.operation == "session":
            await action("research_session",{"seconds":args.seconds}); await wait(2)
            if not any(r.get("status") == ("armed" if args.seconds else "disabled") for r in results.get(-1, [])):
                raise ValueError("session rejected or acknowledgement missing; inspect capture")
        else:
            # Session must have been explicitly armed; never silently arm it here.
            first_id = uuid.uuid4().int & 0x3fffffff
            for i,reg in enumerate(args.registers):
                await action("research_read",{"request_id":first_id+i,"destination":args.destination,"command":args.command,"register_id":reg})
                await wait(11)  # includes the asynchronous broadcast observation window
                records = results.get(first_id+i, [])
                if not any(r.get("status") == "accepted" for r in records):
                    raise ValueError("read rejected or admission acknowledgement lost")
                if any(r.get("status") in ("transport_failed", "queue_rejected", "transport_deadline_reboot_required") for r in records):
                    raise ValueError("read failed; inspect capture")
                if args.destination == 0xfe and not any(r.get("status") == "broadcast_candidate" for r in records):
                    raise ValueError("broadcast sent but no candidate response received")
                if args.destination != 0xfe and not any(r.get("status") == "ok" for r in records):
                    raise ValueError("read response missing")
    finally:
        await client.disconnect()
        if output: stream.close()


def main():
    args = parser().parse_args()
    try:
        if args.operation == "replay": print(json.dumps(summary(args.path),indent=2))
        elif args.operation == "diff":
            a,b=summary(args.before),summary(args.after)
            print(json.dumps({"before":a,"after":b,"same":a==b,"same_registers":a["registers"]==b["registers"]},indent=2))
        else: asyncio.run(live(args))
    except (ValueError,OSError) as exc:
        print(f"bridgenet: {exc}",file=sys.stderr); raise SystemExit(1) from None

if __name__ == "__main__": main()
