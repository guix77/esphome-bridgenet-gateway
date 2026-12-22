import argparse
import asyncio
import json
import sys
import uuid
from datetime import datetime
from collections import Counter
from pathlib import Path
from .capture import CaptureWriter, Replay
from .payload import decode_telegram
from .aquanext import interpret, decode_clock_payload


def local_datetime(value):
    if len(value) != 16 or value[10] != "T":
        raise argparse.ArgumentTypeError("use explicit device-local YYYY-MM-DDTHH:MM")
    parsed = datetime.fromisoformat(value)
    if parsed.tzinfo is not None or parsed.second or parsed.microsecond:
        raise argparse.ArgumentTypeError("use device-local YYYY-MM-DDTHH:MM without a UTC offset")
    return parsed


def parser():
    p = argparse.ArgumentParser(description="BridgeNet capture, bounded acquisition and typed commands")
    p.add_argument("--host", help="Explicit LAN IP, required for live commands")
    p.add_argument("--secrets", type=Path, default=Path("secrets.yaml"))
    sub = p.add_subparsers(dest="operation", required=True)
    cap = sub.add_parser("capture"); cap.add_argument("--seconds", type=float, default=60)
    cap.add_argument("--output", type=Path, required=True)
    clock_read = sub.add_parser("clock-read", help="listen for passive 2070 clock broadcasts; never transmit")
    clock_read.add_argument("--seconds", type=float, default=45)
    clock_read.add_argument("--output", type=Path, required=True)
    sub.add_parser("stats")
    sub.add_parser("resume", help="resume configured normal acquisition; never arm research or writes")
    cache = sub.add_parser("cache"); cache.add_argument("--max-age-ms", type=int, default=60000)
    write_session = sub.add_parser("write-session")
    write_session.add_argument("seconds", type=int, choices=range(301), metavar="0..300")
    setting = sub.add_parser("write")
    setting.add_argument("register", type=lambda v:int(v,16)); setting.add_argument("value", type=int)
    clock = sub.add_parser("clock"); clock.add_argument("time", type=local_datetime)
    holidays = sub.add_parser("holidays")
    end = holidays.add_mutually_exclusive_group(required=True)
    end.add_argument("--until", type=local_datetime); end.add_argument("--stop", action="store_true")
    holidays.add_argument("--flag", type=int)
    for writer in (setting, clock, holidays):
        writer.add_argument("--output", type=Path, required=True)
        writer.add_argument("--timeout", type=float, default=405 if writer is holidays else 75)
    session = sub.add_parser("session"); session.add_argument("seconds", type=int, choices=range(301), metavar="0..300")
    for name in ("read", "scan"):
        r = sub.add_parser(name)
        r.add_argument("--destination", type=lambda v:int(v,16), required=True)
        r.add_argument("--command", type=lambda v:int(v,16), choices=(0x2000,0x2001), required=True)
        r.add_argument("registers", nargs="+", type=lambda v:int(v,16))
        r.add_argument("--output", type=Path, required=True)
        r.add_argument("--max-age-ms", type=int, help="allow a sufficiently fresh cached observation")
        r.add_argument("--timeout", type=float, default=45)
    raw = sub.add_parser("transaction", help="one bounded raw transaction; unknown commands require a write session")
    raw.add_argument("--destination", type=lambda v:int(v,16), required=True)
    raw.add_argument("--command", type=lambda v:int(v,16), required=True)
    raw.add_argument("--payload", default="", help="logical payload hex; no CRC or escaping")
    raw.add_argument("--response-source", type=lambda v:int(v,16), default=-1)
    raw.add_argument("--response-command", type=lambda v:int(v,16), default=-1)
    raw.add_argument("--response-prefix", default="")
    raw.add_argument("--response-timeout-ms", type=int, default=0)
    raw.add_argument("--output", type=Path, required=True)
    raw.add_argument("--timeout", type=float, default=240)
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
    if args.operation in ("capture", "clock-read") and not 0 < args.seconds <= 86400:
        raise ValueError("capture duration must be in (0, 86400]")
    if args.operation in ("read", "scan") and (len(args.registers)>20 or (args.operation=="read" and len(args.registers)!=1)):
        raise ValueError("read takes one register; scan takes at most 20 explicit registers")
    if hasattr(args, "timeout") and not 0 < args.timeout <= 3600:
        raise ValueError("timeout must be in (0, 3600]")
    if args.operation == "holidays" and not args.stop and args.flag is None:
        raise ValueError("active holidays require an explicit reference flag")
    if getattr(args, "max_age_ms", None) is not None and not 0 < args.max_age_ms <= 3600000:
        raise ValueError("max age must be in 1..3600000 milliseconds")
    if args.operation == "transaction":
        if not 0 <= args.destination <= 255 or not 0 <= args.command <= 65535:
            raise ValueError("destination/command out of range")
        args.payload = bytes.fromhex(args.payload).hex()
        args.response_prefix = bytes.fromhex(args.response_prefix).hex()
        if len(args.payload)>64 or len(args.response_prefix)>64:
            raise ValueError("payload/prefix exceeds 32 logical bytes")
        if not -1 <= args.response_source <= 255 or not -1 <= args.response_command <= 65535:
            raise ValueError("response selector out of range")
        if not 0 <= args.response_timeout_ms <= 60000:
            raise ValueError("response timeout must be 0..60000 ms")
        if args.response_command < 0 and (args.response_source != -1 or args.response_prefix or args.response_timeout_ms):
            raise ValueError("deferred response requires an explicit command")
        if args.response_command >= 0 and not args.response_timeout_ms:
            raise ValueError("deferred response requires a bounded nonzero timeout")
    secrets = yaml.safe_load(args.secrets.read_text())
    client = api.APIClient(args.host, 6053, "", noise_psk=secrets["api_encryption_key"], provide_time=False)
    output = getattr(args,"output",None)
    if output:
        output.parent.mkdir(parents=True,exist_ok=True)
    # Exclusive creation prevents overwriting a reference capture.
    stream = output.open("x") if output else sys.stdout
    writer = CaptureWriter(stream)
    stop = asyncio.Event()
    changed = asyncio.Event()
    async def disconnected(expected):
        writer.write({"v":1,"kind":"disconnect","expected":expected}); stop.set(); changed.set()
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
        clocks = []
        def on_log(msg):
            from .capture import parse_log
            writer.log(msg.message)
            record = parse_log(msg.message)
            if record and record.get("kind") == "frame" and record.get("src") == 0x77 and record.get("pb") == 0x20 and record.get("sb") == 0x70:
                clocks.append(decode_clock_payload(bytes.fromhex(record["hex"])))
            if record and record.get("kind") in ("request", "result", "session", "write_result", "write_session", "acquisition", "transaction_result", "cache_result"):
                request_id = record.get("request_id", -1)
                if request_id >= 0 or record["kind"] in ("session", "write_session", "acquisition", "cache_result"):
                    results.setdefault(request_id, []).append(record)
                    changed.set()
        client.subscribe_logs(on_log,log_level=api.LogLevel.LOG_LEVEL_INFO,dump_config=False)
        async def terminal(request_id, kind):
            end = asyncio.get_running_loop().time() + args.timeout
            pending = {"accepted", "started", "data", "broadcast_sent", "sent", "response", "candidate"}
            while True:
                changed.clear()
                for record in reversed(results.get(request_id, [])):
                    if record.get("kind") == kind and record.get("status") not in pending:
                        return record["status"]
                    if record.get("kind") == "request" and record.get("status") not in pending:
                        return record["status"]
                if stop.is_set(): raise ConnectionError("API disconnected; operation outcome is unknown")
                remaining = end - asyncio.get_running_loop().time()
                if remaining <= 0: raise ValueError("result deadline; outcome is unknown, do not retry writes automatically")
                try: await asyncio.wait_for(changed.wait(), remaining)
                except TimeoutError:
                    raise ValueError("result deadline; outcome is unknown, inspect capture") from None
        if args.operation in ("capture", "clock-read"):
            await wait(args.seconds)
            if args.operation == "clock-read":
                if not clocks: raise ValueError("no passive 2070 clock broadcast observed; no query was sent")
                print(json.dumps({"device_clock_observations":clocks}), file=sys.stderr)
        elif args.operation in ("stats", "cache"):
            await action("research_" + args.operation, {"max_age_ms":args.max_age_ms} if args.operation=="cache" else {})
            if args.operation=="cache":
                await terminal(-1,"cache_result")
            else:
                await wait(2)
        elif args.operation in ("session", "write-session", "resume"):
            kind = "acquisition" if args.operation == "resume" else "write_session" if args.operation == "write-session" else "session"
            await action("research_resume" if args.operation == "resume" else "research_" + kind,
                         {} if args.operation == "resume" else {"seconds":args.seconds})
            await wait(2)
            expected = "resumed" if args.operation == "resume" else "armed" if args.seconds else "disabled"
            if not any(r.get("kind")==kind and r.get("status") == expected for r in results.get(-1, [])):
                raise ValueError("session rejected or acknowledgement missing; inspect capture")
        elif args.operation == "transaction":
            request_id = uuid.uuid4().int & 0x3fffffff
            await action("research_transaction", {"request_id":request_id,
                "destination":args.destination,"command":args.command,"payload":args.payload,
                "response_source":args.response_source,"response_command":args.response_command,
                "response_prefix":args.response_prefix,"response_timeout_ms":args.response_timeout_ms})
            status=await terminal(request_id,"transaction_result")
            if status not in ("completed","observed"):
                raise ValueError(f"transaction {status}; no automatic resend")
        elif args.operation in ("write", "clock", "holidays"):
            request_id = uuid.uuid4().int & 0x3fffffff
            data = {"request_id":request_id}
            if args.operation == "write":
                name="research_write_setting"; data.update(register_id=args.register,value=args.value)
            else:
                name="research_write_clock" if args.operation=="clock" else "research_write_holidays"
                date = args.time if args.operation=="clock" else args.until
                data.update({field:getattr(date,field) if date else 0 for field in ("year","month","day","hour","minute")})
                if args.operation=="holidays":data.update(active=not args.stop, flag=args.flag if args.flag is not None else 0)
            await action(name,data)
            status=await terminal(request_id,"write_result")
            if status!="confirmed":raise ValueError(f"write {status}; inspect capture, do not retry automatically")
        else:
            # Session must have been explicitly armed; never silently arm it here.
            first_id = uuid.uuid4().int & 0x3fffffff
            for i,reg in enumerate(args.registers):
                data={"request_id":first_id+i,"destination":args.destination,"command":args.command,"register_id":reg}
                name="research_read"
                if args.max_age_ms is not None:
                    name="research_read_cached";data.update(max_age_ms=args.max_age_ms,force=False)
                await action(name,data)
                status=await terminal(first_id+i,"result")
                if status not in ("ok","cached"):
                    if args.destination==0xfe and status=="response_timeout":
                        raise ValueError("broadcast sent but no candidate response received")
                    raise ValueError(f"read {status}; inspect capture")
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
