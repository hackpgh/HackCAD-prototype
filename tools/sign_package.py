#!/usr/bin/env python3
"""Makes signing keys and signed library packages (R-APP-019), with the openssl program; no cryptography of its own.

A package is a zip archive with package.json ({"name": ..., "version": ...}) and part files (.json), followed by the line
"HackCAD signature 1 <key> <signature in hex>": an ECDSA P-256 signature with SHA-256 over every byte before that line.

    python3 tools/sign_package.py keygen PRIVATE.pem NAME.key   a key pair: keep the .pem secret, hand out the .key
    python3 tools/sign_package.py pack FOLDER PACKAGE.zip       the archive of a folder, not yet signed
    python3 tools/sign_package.py sign PACKAGE.zip PRIVATE.pem KEY OUT.hcpackage
    python3 tools/sign_package.py fixtures FOLDER               the packages of the tests, with keys thrown away after

The space's admin puts NAME.key into the folder keys of the space's shared folder; the app then accepts packages signed
with KEY = NAME. HackCAD's own key goes into src/core/library/package.cpp once the developer has made one; its private
half lives only in the secret LIBRARY_SIGNING_KEY of the repository, never in a file of it.
"""
import argparse
import json
import shutil
import stat
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATE = (1980, 1, 1, 0, 0, 0)  # equal content, equal bytes


def openssl(*arguments, data=None):
    program = shutil.which("openssl")
    if not program:
        sys.exit("sign_package: the openssl program is needed")
    return subprocess.run([program, *arguments], input=data, capture_output=True, check=True).stdout


def keygen(private, public):
    """A P-256 key pair: the private one as PEM, the public one as hexadecimal SubjectPublicKeyInfo DER."""
    openssl("ecparam", "-name", "prime256v1", "-genkey", "-noout", "-out", str(private))
    Path(private).chmod(0o600)
    der = openssl("ec", "-in", str(private), "-pubout", "-outform", "DER")
    Path(public).write_text(der.hex() + "\n", encoding="ascii")


def archive(files, links=()):
    """A zip archive, stored, with these files ({name: bytes}) and symbolic links ({name: target})."""
    with tempfile.TemporaryFile() as out:
        with zipfile.ZipFile(out, "w", zipfile.ZIP_STORED) as zip_file:
            for name, data in files.items():
                zip_file.writestr(zipfile.ZipInfo(name, DATE), data)
            for name, target in dict(links).items():
                info = zipfile.ZipInfo(name, DATE)
                info.create_system = 3  # Unix, whose attributes say that it is a link
                info.external_attr = (stat.S_IFLNK | 0o777) << 16
                zip_file.writestr(info, target)
        out.seek(0)
        return out.read()


def pack(folder):
    folder = Path(folder)
    return archive({path.name: path.read_bytes() for path in sorted(folder.iterdir()) if path.is_file()})


def sign(content, private, key):
    with tempfile.TemporaryDirectory() as temporary:
        unsigned = Path(temporary) / "content"
        unsigned.write_bytes(content)
        signature = openssl("dgst", "-sha256", "-sign", str(private), str(unsigned))
    return content + f"\nHackCAD signature 1 {key} {signature.hex()}\n".encode("ascii")


def part(name, title):
    """A library part: the built-in 608 bearing with an ID and a name of its own."""
    text = json.loads((ROOT / "data" / "library" / "ball-bearing-608.json").read_text(encoding="utf-8"))
    text["id"], text["name"] = name, title
    return json.dumps(text, sort_keys=True, separators=(",", ":")).encode("utf-8")


def manifest(version):
    return json.dumps({"name": "demo", "version": version}).encode("utf-8")


def fixtures(folder):
    """The packages of tests/core/library/package_test.cpp, signed with two keys whose private halves are thrown away."""
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    one = {"package.json": manifest("1.0"), "bearing.json": part("demo-bearing", "Demo bearing 1.0")}
    newer = {"package.json": manifest("1.1"), "bearing.json": part("demo-bearing", "Demo bearing 1.1"),
             "washer.json": part("demo-washer", "Demo washer"), "spacer.json": part("demo-spacer", "Demo spacer")}
    with tempfile.TemporaryDirectory() as temporary:
        keys = {}
        for key in ("test", "other"):
            keys[key] = Path(temporary) / f"{key}.pem"
            keygen(keys[key], folder / f"{key}.key")
        made = {
            "demo-1.0": sign(archive(one), keys["test"], "test"),
            "demo-1.1": sign(archive(newer), keys["test"], "test"),
            "demo-1.1-other": sign(archive(newer), keys["other"], "other"),
            "demo-0.9": sign(archive({**one, "package.json": manifest("0.9")}), keys["test"], "test"),
            "script": sign(archive({**newer, "run.sh": b"#!/bin/sh\necho hello\n"}), keys["test"], "test"),
            "link": sign(archive(newer, {"passwd.json": "/etc/passwd"}), keys["test"], "test"),
        }
    for name, data in made.items():
        (folder / f"{name}.hcpackage").write_bytes(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    command = commands.add_parser("keygen")
    command.add_argument("private")
    command.add_argument("public")
    command = commands.add_parser("pack")
    command.add_argument("folder")
    command.add_argument("out")
    command = commands.add_parser("sign")
    command.add_argument("package")
    command.add_argument("private")
    command.add_argument("key")
    command.add_argument("out")
    command = commands.add_parser("fixtures")
    command.add_argument("folder")
    arguments = parser.parse_args()
    if arguments.command == "keygen":
        keygen(arguments.private, arguments.public)
    elif arguments.command == "pack":
        Path(arguments.out).write_bytes(pack(arguments.folder))
    elif arguments.command == "sign":
        Path(arguments.out).write_bytes(sign(Path(arguments.package).read_bytes(), arguments.private, arguments.key))
    else:
        fixtures(arguments.folder)


if __name__ == "__main__":
    main()
