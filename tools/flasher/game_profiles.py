"""Editable game presets and serialization for the firmware's v1 settings."""

import copy
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import tempfile
import zlib


POINT_IDS = (1, 2, 3, 5, 6, 7, 8)
MODE_NAMES = {2: "Dominio", 1: "Escalada", 3: "Rey de la colina", 4: "Rush por sectores",
              5: "Descarga de datos", 6: "Conquista encadenada"}
MODE_DESCRIPTIONS = {
    2: "La mayoría de puntos controlados descuenta tickets al equipo rival.",
    1: "La superioridad decide la partida. En mapas grandes puede deshabilitar objetivos.",
    3: "El primer equipo en acumular el tiempo objetivo controlando la colina gana.",
    4: "Azul avanza sector a sector. Rojo defiende hasta agotar el tiempo.",
    5: "Cada bando descarga datos en ubicaciones del plano con coordenadas y claves.",
    6: "Dos maletines intercambian cuatro códigos de relevo para completar la partida.",
}
LOCAL_RULES = {
    "capture_ms": ("Tiempo de captura", 8000, 100, 86400000),
    "neutralize_ms": ("Tiempo de neutralización", 8000, 100, 86400000),
    "token_ms": ("Intervalo de fichas locales", 9000, 100, 86400000),
    "tokens": ("Fichas locales", 100, 1, 65535),
}
MODE_RULES = {
    2: {
        "tickets": ("Tickets por equipo", 100, 1, 65535),
        "drain_step": ("Tickets descontados", 1, 1, 255),
        "drain_ms": ("Intervalo de descuento", 5000, 100, 86400000),
    },
    1: {
        "small_map": ("Máximo de puntos para mapa pequeño", 3, 1, 8),
        "superiority_ms": ("Tiempo de superioridad", 30000, 100, 86400000),
        "warning_ms": ("Aviso antes del cierre", 5000, 0, 86400000),
    },
    3: {"hill_hold_ms": ("Tiempo acumulado para ganar", 60000, 100, 86400000)},
    4: {"rush_duration_ms": ("Tiempo límite del ataque", 300000, 100, 86400000)},
    5: {"duration_ms": ("Duración de cada descarga", 900000, 100, 86400000)},
    6: {"relay_interval_ms": ("Tiempo por punto", 18000, 100, 86400000)},
}
DEMO_MISSION = {
    "duration_ms": 900000,
    "demo": True,
    "army_names": ["USOCOM", "MOE"],
    "points": [
        {"name": "Oficina", "coordinates": "101", "password": "1111"},
        {"name": "Bunker", "coordinates": "202", "password": "2222"},
        {"name": "Centro de mando", "coordinates": "303", "password": "3333"},
    ],
}
MAX_PROFILE_FILE = 16_384


def rule_fields(mode):
    fields = LOCAL_RULES if mode in (1, 2) else {}
    if mode in (3, 4, 6):
        fields = {key: LOCAL_RULES[key] for key in ("capture_ms", "neutralize_ms")}
    return fields | MODE_RULES[mode]


def preset(mode):
    rules = {key: field[1] for key, field in rule_fields(mode).items()}
    if mode == 5:
        rules = copy.deepcopy(DEMO_MISSION)
    return {"version": 1, "name": MODE_NAMES[mode], "mode": mode,
            "points": {1: 3, 2: 2, 3: 1, 4: 3, 5: 1, 6: 2}[mode], "rules": rules}


def display_name(value):
    return isinstance(value, str) and re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9 ._/-]{0,15}", value)


def validate_profile(profile):
    if not isinstance(profile, dict) or set(profile) != {"version", "name", "mode", "points", "rules"}:
        raise ValueError("El archivo debe contener un perfil de juego de IOP Dominion.")
    if type(profile["version"]) is not int or profile["version"] != 1:
        raise ValueError("La versión del perfil no es compatible.")
    mode, name, count, rules = (profile[key] for key in ("mode", "name", "points", "rules"))
    if type(mode) is not int or mode not in MODE_NAMES:
        raise ValueError("La plantilla del perfil no está disponible.")
    if (not isinstance(name, str) or name != name.strip() or not 1 <= len(name) <= 56
            or not name.isprintable()):
        raise ValueError("Introduce un nombre de perfil de 1 a 56 caracteres visibles.")
    if type(count) is not int or count not in range(1, len(POINT_IDS) + 1):
        raise ValueError("La partida debe tener entre 1 y 7 nodos.")
    if mode == 6 and count != 2:
        raise ValueError("Conquista encadenada requiere los nodos 1 y 2.")
    fields = rule_fields(mode)
    expected = set(DEMO_MISSION) if mode == 5 else set(fields)
    if not isinstance(rules, dict) or set(rules) != expected:
        raise ValueError("Los ajustes del perfil no corresponden a su plantilla.")
    for key, (label, _, minimum, maximum) in fields.items():
        if type(rules[key]) is not int or not minimum <= rules[key] <= maximum:
            raise ValueError(f"{label}: valor fuera de rango.")
    if mode == 1 and rules["warning_ms"] > rules["superiority_ms"]:
        raise ValueError("El aviso debe durar como máximo lo mismo que la superioridad.")
    if mode == 5:
        names, points = rules["army_names"], rules["points"]
        if type(rules["demo"]) is not bool:
            raise ValueError("Indica si las credenciales de la misión son de muestra.")
        if not isinstance(names, list) or len(names) != 2 or not all(map(display_name, names)):
            raise ValueError("Cada bando necesita un nombre de hasta 16 caracteres ASCII.")
        if not isinstance(points, list) or not 1 <= len(points) <= 8:
            raise ValueError("Configura entre 1 y 8 ubicaciones para la misión.")
        seen = set()
        for index, point in enumerate(points, 1):
            if not isinstance(point, dict) or set(point) != {"name", "coordinates", "password"}:
                raise ValueError(f"Ubicación {index}: faltan el nombre, las coordenadas o la clave.")
            if not display_name(point["name"]):
                raise ValueError(f"Ubicación {index}: usa un nombre de hasta 16 caracteres ASCII.")
            for key, limit in (("coordinates", 20), ("password", 12)):
                if not isinstance(point[key], str) or not re.fullmatch(rf"[0-9]{{1,{limit}}}", point[key]):
                    raise ValueError(f"Ubicación {index}: usa solo cifras en coordenadas y clave "
                                     f"(hasta 20 y 12, respectivamente).")
            if point["coordinates"] in seen:
                raise ValueError(f"Ubicación {index}: las coordenadas están repetidas.")
            seen.add(point["coordinates"])
    return profile


def firmware_settings(profile):
    validate_profile(profile)
    mode = profile["mode"]
    config = {"mode": mode, "active_nodes": profile["points"], "admin_pin": "246810"}
    for fields in (LOCAL_RULES, MODE_RULES[1], MODE_RULES[2]):
        config.update({key: field[1] for key, field in fields.items()})
    config["mission"] = profile["rules"] if mode == 5 else DEMO_MISSION
    if mode != 5:
        config.update({key: value for key, value in profile["rules"].items() if key != "relay_interval_ms"})
    serialized = json.dumps(config, separators=(",", ":"), sort_keys=True).encode("ascii")
    revision = 2 + zlib.crc32(serialized) % 65534
    return json.dumps({"v": 1, "revision": revision, "config": config},
                      separators=(",", ":")).encode("ascii")


def data_home():
    return Path(os.environ.get("LOCALAPPDATA") or Path.home()) / "IOP Dominion"


def read_profile(path):
    with path.open("rb") as source:
        contents = source.read(MAX_PROFILE_FILE + 1)
    if len(contents) > MAX_PROFILE_FILE:
        raise ValueError("El archivo es demasiado grande para ser un perfil de juego.")
    return validate_profile(json.loads(contents.decode("utf-8-sig")))


def write_json(path, value, *, replace=True):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as target:
        temporary = Path(target.name)
        try:
            with target:
                target.write((json.dumps(value, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))
            if replace:
                temporary.replace(path)
            else:
                os.link(temporary, path)
        finally:
            temporary.unlink(missing_ok=True)


def write_profile(path, profile):
    write_json(path, validate_profile(profile))


def validate_relay_plan(plan, profile):
    if not isinstance(plan, dict) or set(plan) != {"match_id", "interval_ms", "match_key"}:
        raise ValueError("La partida de relevo guardada tiene un formato inválido.")
    key = plan["match_key"]
    if (type(plan["match_id"]) is not int or not 1 <= plan["match_id"] <= 0xFFFFFFFF
            or type(plan["interval_ms"]) is not int
            or plan["interval_ms"] != profile["rules"]["relay_interval_ms"]
            or not isinstance(key, str) or not re.fullmatch(r"[a-f0-9]{64}", key)
            or key == "0" * 64):
        raise ValueError("La partida de relevo guardada contiene datos inválidos.")
    return plan


def relay_plan(home, profile, *, create=False, replace=False):
    validate_profile(profile)
    if profile["mode"] != 6:
        raise ValueError("El perfil no es de Conquista encadenada.")
    profile_key = json.dumps(profile, sort_keys=True).encode("utf-8")
    path = home / "relevos" / (hashlib.sha256(profile_key).hexdigest() + ".json")
    if create:
        plan = {"match_id": 1 + secrets.randbelow(0xFFFFFFFF),
                "interval_ms": profile["rules"]["relay_interval_ms"], "match_key": secrets.token_hex(32)}
        try:
            write_json(path, plan, replace=replace)
        except FileExistsError:
            pass
        else:
            return plan
    try:
        with path.open(encoding="utf-8") as file:
            return validate_relay_plan(json.load(file), profile)
    except FileNotFoundError:
        return None
