"""Prepare the same offline Conquest match on two paired Windows devices."""

import argparse
from contextlib import contextmanager
import getpass
import json
from pathlib import Path
import re
import secrets
import socket


@contextmanager
def session(address, pin):
    with socket.socket(socket.AF_BLUETOOTH, socket.SOCK_STREAM, 3) as link:
        link.settimeout(12)
        link.connect((address, 1))
        with link.makefile("rb") as stream:
            request_id = 0

            def request(op, **fields):
                nonlocal request_id
                request_id += 1
                command = dict(fields, v=1, id=request_id, op=op)
                link.sendall(json.dumps(command, separators=(",", ":")).encode() + b"\n")
                raw = stream.readline(4098)
                if not raw:
                    raise RuntimeError(f"{op}: el maletín cerró la conexión")
                reply = json.loads(raw)
                if reply.get("id") != request_id or reply.get("op") != op:
                    raise RuntimeError(f"{op}: respuesta inesperada")
                if not reply.get("ok"):
                    raise RuntimeError(f"{op}: {reply.get('error', 'sin confirmar')}")
                return reply

            request("auth", pin=pin)
            yield request


def check_node(request, node):
    reply = request("get")
    if reply.get("node_id") != node:
        raise RuntimeError(f"La dirección del nodo {node} corresponde a otro maletín")
    version = reply.get("firmware", "")
    if not re.fullmatch(r"\d+\.\d+\.\d+", version) or tuple(map(int, version.split("."))) < (1, 4, 0):
        raise RuntimeError(f"Nodo {node}: carga primero el firmware 1.4.0 o posterior")
    return reply


def apply_match(args):
    with args.file.open(encoding="utf-8") as file:
        match = json.load(file)
    fields = {name: match[name] for name in ("match_id", "match_key", "interval_ms")}
    if not (type(fields["match_id"]) is int and 0 < fields["match_id"] <= 0xffffffff and
            re.fullmatch(r"[a-f0-9]{64}", fields["match_key"]) and int(fields["match_key"], 16) and
            type(fields["interval_ms"]) is int and 100 <= fields["interval_ms"] <= 86400000):
        raise ValueError("Configuración de partida inválida")
    for name in ("capture_ms", "neutralize_ms"):
        if type(match[name]) is not int or not 100 <= match[name] <= 86400000:
            raise ValueError(f"{name} fuera de rango")
    pins = [getpass.getpass(f"PIN Bluetooth de nodo {node}: ") for node in (1, 2)]
    devices = list(zip((1, 2), (args.node1, args.node2), pins))
    for node, address, pin in devices:
        with session(address, pin) as request:
            existing = check_node(request, node)
            # Incluso si se cambió de modo, el firmware conserva la partida en NVS.
            match_id = existing["status"].get("conquest_match", 0)
            if match_id not in (0, fields["match_id"]) and not args.replace:
                raise RuntimeError(f"Nodo {node}: hay otra partida guardada. Usa --replace para reemplazarla.")
    for node, address, pin in devices:
        with session(address, pin) as request:
            existing = check_node(request, node)
            config = existing["config"]
            changes = dict(mode=6, active_nodes=2, capture_ms=match["capture_ms"],
                           neutralize_ms=match["neutralize_ms"])
            if any(config[key] != value for key, value in changes.items()):
                config.update(changes)
                request("set", base_revision=existing["revision"], config=config)
            request("conquest_start", **fields)
            reply = request("get")
            result = reply["status"]
            if not (reply["persisted"] and result["mode"] == 6 and
                    result["conquest_match"] == fields["match_id"] and
                    result["conquest_interval_ms"] == fields["interval_ms"]):
                raise RuntimeError(f"Nodo {node}: configuración sin confirmar")
            print(f"Nodo {node}: partida {result['conquest_match']} guardada", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    new = commands.add_parser("new")
    new.add_argument("file", type=Path)
    new.add_argument("--interval-ms", type=int, default=18000)
    apply = commands.add_parser("apply")
    apply.add_argument("file", type=Path)
    apply.add_argument("--node1", required=True)
    apply.add_argument("--node2", required=True)
    apply.add_argument("--replace", action="store_true", help="Reemplaza la partida anterior")
    args = parser.parse_args()
    try:
        if args.action == "new":
            if not 100 <= args.interval_ms <= 86400000:
                raise ValueError("Intervalo fuera de rango")
            config = dict(match_id=1 + secrets.randbelow(0xffffffff), match_key=secrets.token_hex(32),
                          interval_ms=args.interval_ms, capture_ms=8000, neutralize_ms=8000)
            with args.file.open("x", encoding="utf-8") as file:
                json.dump(config, file, indent=2)
            print(f"Partida {config['match_id']} creada")
        else:
            apply_match(args)
    except (OSError, RuntimeError, ValueError, KeyError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
