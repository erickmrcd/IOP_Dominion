"""Sign a PlatformIO application for Dominion Control. Requires cryptography."""
import argparse
import base64
import hashlib
import json
import re
from pathlib import Path

from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec


ROOT = Path(__file__).resolve().parents[1]
PUBLIC = ROOT / "include/config/ota_public_key.h"
KEY = ROOT / ".ota-keys/release.pem"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("firmware", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--key", type=Path, default=KEY)
    args = parser.parse_args()
    image = args.firmware.read_bytes()
    profiles = set(re.findall(rb"IOP-OTA-PROFILE:([a-z0-9_]{1,40})\x00", image))
    if image[:1] != b"\xe9" or len(profiles) != 1 or len(image) > 0x140000:
        parser.error("Se requiere firmware.bin OTA de un solo perfil ESP32 compatible")
    profile = profiles.pop().decode("ascii")
    key = serialization.load_pem_private_key(args.key.read_bytes(), password=None)
    public = key.public_key().public_bytes(serialization.Encoding.PEM,
                                           serialization.PublicFormat.SubjectPublicKeyInfo)
    if (public not in PUBLIC.read_bytes().replace(b"\r\n", b"\n") or
            public not in image):
        parser.error("La clave no corresponde al firmware de este proyecto")
    digest = hashlib.sha256(image).hexdigest()
    signed = f"IOP-OTA-1\n{profile}\n{len(image)}\n{digest}\n".encode("ascii")
    signature = key.sign(signed, ec.ECDSA(hashes.SHA256()))
    header = dict(profile=profile, size=len(image), sha256=digest,
                  sig=base64.b64encode(signature).decode("ascii"))
    args.output.write_bytes(json.dumps(header).encode("ascii") + b"\n" + image)


if __name__ == "__main__":
    main()
