"""Discover and stage standalone Windows releases from the project repository."""

from dataclasses import dataclass
import hashlib
import json
from pathlib import Path, PureWindowsPath
import re
import shutil
import tempfile
from urllib.error import HTTPError
from urllib.parse import urlsplit
from urllib.request import HTTPRedirectHandler, Request, build_opener
import zipfile


VERSION = "2.2.0"
REPOSITORY = "erickmrcd/IOP_Dominion"
RELEASES_URL = f"https://github.com/{REPOSITORY}/releases"
ARCHIVE = "IOP-Dominio-Windows-x64.zip"
EXECUTABLE = "IOP-Dominio-Flasher.exe"
VERSION_PATTERN = r"(?:0|[1-9][0-9]{0,5})(?:\.(?:0|[1-9][0-9]{0,5})){2}"
MAX_PACKAGE = 128 * 1024 * 1024
MAX_RELEASE_RESPONSE = 8 * 1024 * 1024


@dataclass(frozen=True)
class Release:
    version: str
    tag: str
    digest: str
    size: int
    notes: str

    @property
    def download_url(self):
        return f"{RELEASES_URL}/download/{self.tag}/{ARCHIVE}"

    @property
    def page(self):
        return f"{RELEASES_URL}/tag/{self.tag}"


def version_key(version):
    if not isinstance(version, str) or not re.fullmatch(VERSION_PATTERN, version):
        raise ValueError("Versión de escritorio inválida.")
    return tuple(map(int, version.split(".")))


def find_release(releases, current):
    newest = version_key(current)
    result = None
    for item in releases:
        tag = item.get("tag_name", "")
        if (item.get("draft") is not False or item.get("prerelease") is not False or not isinstance(tag, str)
                or not re.fullmatch(f"desktop-v{VERSION_PATTERN}", tag)):
            continue
        version = tag.removeprefix("desktop-v")
        key = version_key(version)
        if key <= newest:
            continue
        for asset in item.get("assets", []):
            digest = asset.get("digest")
            size = asset.get("size")
            if (asset.get("name") != ARCHIVE or asset.get("state") != "uploaded"
                    or type(size) is not int or not 1 <= size <= MAX_PACKAGE
                    or not isinstance(digest, str) or not re.fullmatch(r"sha256:[a-f0-9]{64}", digest)):
                continue
            notes = item.get("body")
            candidate = Release(version, tag, digest[7:], size, notes[:4000] if isinstance(notes, str) else "")
            if asset.get("browser_download_url") == candidate.download_url:
                result, newest = candidate, key
                break
    return result


class GitHubRedirect(HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        url = urlsplit(newurl)
        hosts = {"github.com", "api.github.com", "release-assets.githubusercontent.com",
                 "objects.githubusercontent.com"}
        if url.scheme != "https" or url.netloc not in hosts:
            raise ValueError("GitHub devolvió una dirección de descarga inesperada.")
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def github_open(url, accept):
    request = Request(url, headers={"Accept": accept, "User-Agent": "IOP-Dominion-Desktop",
                                   "X-GitHub-Api-Version": "2022-11-28"})
    return build_opener(GitHubRedirect()).open(request, timeout=15)


def check_for_release(current):
    latest = None
    page = 1
    while True:
        url = f"https://api.github.com/repos/{REPOSITORY}/releases?per_page=100&page={page}"
        try:
            with github_open(url, "application/vnd.github+json") as response:
                body = response.read(MAX_RELEASE_RESPONSE + 1)
                has_next = 'rel="next"' in response.headers.get("Link", "")
        except HTTPError as error:
            if error.code == 404:
                raise ValueError("GitHub no ofrece acceso público al canal de actualizaciones.") from error
            raise
        if len(body) > MAX_RELEASE_RESPONSE:
            raise ValueError("El listado de GitHub supera el tamaño esperado.")
        releases = json.loads(body)
        if not isinstance(releases, list):
            raise ValueError("GitHub devolvió un listado de versiones inesperado.")
        candidate = find_release(releases, latest.version if latest else current)
        if candidate:
            latest = candidate
        if not has_next:
            return latest
        page += 1


def unpack_release(package, directory):
    top_level = {EXECUTABLE, "LEEME.txt", "firmware-manifest.json", "SHA256SUMS.txt"}
    with zipfile.ZipFile(package) as archive:
        entries = archive.infolist()
        if len(entries) > 4000 or sum(item.file_size for item in entries) > MAX_PACKAGE * 2:
            raise ValueError("El paquete de actualización supera los límites esperados.")
        used = set()
        for item in entries:
            parts = item.filename.split("/")
            allowed = (len(parts) == 1 and parts[0] in top_level) or (
                len(parts) > 1 and parts[0] in {"source", "licenses"})
            if not allowed or any(
                not re.fullmatch(r"[a-zA-Z0-9_. +()-]{1,160}", part)
                or part in {".", ".."} or part.endswith((".", " "))
                or PureWindowsPath(part).is_reserved() for part in parts
            ):
                raise ValueError("El paquete contiene una ruta no válida.")
            if item.filename.lower() in used:
                raise ValueError("El paquete repite un archivo.")
            used.add(item.filename.lower())
            target = directory.joinpath(*parts)
            target.parent.mkdir(parents=True, exist_ok=True)
            with archive.open(item) as source, target.open("xb") as output:
                shutil.copyfileobj(source, output)
    executable = directory / EXECUTABLE
    if not executable.is_file() or executable.stat().st_size == 0:
        raise ValueError("El paquete no contiene el ejecutable de Windows.")
    return executable


def stage_release(release, directory, progress):
    version_key(release.version)
    directory.mkdir(parents=True, exist_ok=True)
    destination = directory / f"{release.version}-{release.digest[:12]}"
    with tempfile.TemporaryDirectory(prefix="descarga-", dir=directory) as work:
        work = Path(work)
        package = work / ARCHIVE
        digest = hashlib.sha256()
        received = 0
        with github_open(release.download_url, "application/octet-stream") as response, package.open("wb") as file:
            while chunk := response.read(256 * 1024):
                received += len(chunk)
                if received > release.size:
                    raise ValueError("La descarga excede el tamaño publicado.")
                digest.update(chunk)
                file.write(chunk)
                progress(received * 100 // release.size)
        if received != release.size or digest.hexdigest() != release.digest:
            raise ValueError("La descarga no coincide con el SHA-256 publicado por GitHub.")
        extracted = work / "app"
        executable = unpack_release(package, extracted)
        try:
            extracted.rename(destination)
        except OSError:
            # A previous launch or another instance may already have staged this release.
            existing = destination / EXECUTABLE
            if not existing.is_file():
                raise
            with executable.open("rb") as new, existing.open("rb") as old:
                if hashlib.file_digest(new, "sha256").digest() != hashlib.file_digest(old, "sha256").digest():
                    raise ValueError("La copia instalada no coincide con esta descarga.")
    return destination / EXECUTABLE
