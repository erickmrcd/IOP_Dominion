"""Generate and synchronize the curated, public IOP Dominion Wiki."""

import argparse
from collections import Counter
from dataclasses import dataclass
import json
from pathlib import Path
import posixpath
import re
import subprocess
from urllib.parse import quote, unquote, urlsplit


ROOT = Path(__file__).resolve().parents[2]
REPO = "https://github.com/erickmrcd/IOP_Dominion"
WIKI = f"{REPO}/wiki"
MANAGED = "<!-- iop-dominion-wiki: managed -->"
SPECIAL = {"Home", "_Sidebar", "_Footer"}
SLUG = re.compile(r"[A-Za-z0-9][A-Za-z0-9-]*")
SHA = re.compile(r"[0-9a-f]{40}")
IMAGE_SUFFIXES = {".gif", ".jpeg", ".jpg", ".png", ".svg", ".webp"}
FENCE = re.compile(r"^\s*(`{3,}|~{3,})(.*)$")
HEADING = re.compile(r"^ {0,3}(#{1,6})\s+(.+?)\s*#*\s*$")
DESTINATION = r"<[^<>\n]+>|(?:\\.|[^\s()<>\\]|\([^()\s]*\))+"
LINK = re.compile(
    rf"(?P<code>(?P<ticks>`+).*?(?P=ticks)(?!`))"
    rf"|(?<!\\)(?P<label>!?\[(?:\\.|[^\]\\])*)\]\(\s*(?P<inline>{DESTINATION})"
    rf"""(?=\s*(?:(?:"[^"]*"|'[^']*'|\([^()]*\))\s*)?\))"""
    rf"|^ {{0,3}}\[[^\]]+\]:\s*(?P<reference>{DESTINATION})(?=\s|$)"
)
SENSITIVE = re.compile(
    r"-----BEGIN [A-Z ]*PRIVATE KEY-----|\b(?:github_pat_|gh[pousr]_)[A-Za-z0-9_]{20,}"
    r"|\.ota-keys[/\\]|\.pio[/\\][^\s`<>]+\.log\b"
    r"|\b\d{3,20}#\d{3,20}#"
    r"""|["'](?:pin|admin_pin|password|match_key)["']\s*:\s*["'][a-z0-9]{4,}["']"""
    r"|\b(?:PIN|c[oó]digo administrativo)(?: [\w-]+){0,5}\s*[:=]?\s*[`*]*\d{6,16}\b",
    re.IGNORECASE,
)


class WikiError(ValueError):
    """A validation error suitable for a public CI log."""


@dataclass(frozen=True)
class Heading:
    line: int
    level: int
    title: str
    anchor: str


def git_commit(root, path=None):
    args = ["rev-parse", "HEAD"] if path is None else ["log", "-1", "--format=%H", "--", path]
    revision = subprocess.check_output(["git", *args], cwd=root, text=True).strip()
    if not SHA.fullmatch(revision):
        raise WikiError("Falta el commit del recurso. Comprueba que se versionó y que Git tiene su historial.")
    return revision


def markdown_lines(body):
    fence = None
    for line in body.splitlines(keepends=True):
        match = FENCE.match(line)
        if fence is not None:
            yield line, False
            if match and match[1][0] == fence[0] and len(match[1]) >= len(fence) and not match[2].strip():
                fence = None
        elif match:
            fence = match[1]
            yield line, False
        else:
            yield line, not line.startswith(("    ", "\t"))
    if fence is not None:
        raise WikiError("Hay un bloque de código sin cerrar.")


def headings(body):
    used = set()
    suffixes = Counter()
    for index, (line, prose) in enumerate(markdown_lines(body)):
        match = HEADING.match(line) if prose else None
        if match:
            label = re.sub(r"!?\[([^\]]+)\]\([^)]*\)", r"\1", match[2]).lower()
            base = re.sub(r"[^\w\- ]", "", label).replace(" ", "-")
            anchor = base
            while anchor in used:
                suffixes[base] += 1
                anchor = f"{base}-{suffixes[base]}"
            used.add(anchor)
            yield Heading(index, len(match[1]), match[2], anchor)


def select_sections(body, item):
    if "sections" not in item:
        if not any(heading.level == 1 for heading in headings(body)):
            raise WikiError("El documento necesita un encabezado principal.")
        return body, {heading.anchor: heading.anchor for heading in headings(body)}

    original = list(headings(body))
    lines = body.splitlines(keepends=True)
    parts = [f"# {item['title']}"]
    kept = []
    section_titles = item["sections"]
    if not section_titles or len(set(section_titles)) != len(section_titles):
        raise WikiError("La selección de secciones está vacía o contiene duplicados.")
    if item.get("intro"):
        start = next((heading.line + 1 for heading in original if heading.level == 1), 0)
        end = next((heading.line for heading in original if heading.line >= start), len(lines))
        parts.append("".join(lines[start:end]).strip())
    for title in section_titles:
        matches = [heading for heading in original if heading.level == 2 and heading.title == title]
        if len(matches) != 1:
            raise WikiError(f"La sección autorizada «{title}» debe existir una sola vez.")
        start = matches[0].line
        end = next((heading.line for heading in original if heading.line > start and heading.level <= 2), len(lines))
        parts.append("".join(lines[start:end]).rstrip())
        kept.extend(heading.anchor for heading in original if start <= heading.line < end)
    selected = "\n\n".join(parts) + "\n"
    rendered = list(headings(selected))[1:]
    return selected, dict(zip(kept, (heading.anchor for heading in rendered), strict=True))


def source_file(root, path):
    file = root / path
    if not file.resolve().is_relative_to(root.resolve()) or not file.is_file():
        raise WikiError(f"El archivo autorizado debe existir dentro del repositorio ({path}).")
    return file


def page_link(slug, fragment=""):
    return f"{WIKI}/{slug}" + (f"#{quote(fragment)}" if fragment else "")


def rewrite_links(body, source, resolve):
    def replace(match):
        kind = "inline" if match["inline"] is not None else "reference"
        target = match[kind]
        if target is None:
            return match[0]
        destination = target[1:-1] if target.startswith("<") else target
        url = resolve(destination, source, (match["label"] or "").startswith("!"))
        start = match.start(kind) - match.start()
        return match[0][:start] + url + match[0][start + len(target):]

    rendered = []
    for number, (line, prose) in enumerate(markdown_lines(body), 1):
        if prose:
            try:
                if re.search(r"<(?:a|img)\b[^>]*\b(?:href|src)\s*=", line, re.IGNORECASE):
                    raise WikiError("Usa enlaces o imágenes Markdown en lugar de HTML con destinos.")
                line = LINK.sub(replace, line)
            except WikiError as error:
                raise WikiError(f"{source}, línea pública {number}. {error}") from None
        rendered.append(line)
    return "".join(rendered)


def generate(root=ROOT, commit=None, manifest=None):
    commit = commit or git_commit(root)
    if not SHA.fullmatch(commit):
        raise WikiError("Se necesita el SHA completo del commit de origen.")
    if manifest is None:
        manifest = json.loads((root / "tools/wiki/publication.json").read_text(encoding="utf-8"))
    categories = manifest["categories"]
    references = {
        path: (source_file(root, path), git_commit(root, path))
        for path in manifest["references"]
    }
    pages = {}
    sources = {}
    canonical = {slug.lower() for slug in SPECIAL}
    for category in categories:
        for item in category["pages"]:
            slug, path = item["slug"], item["path"]
            if not SLUG.fullmatch(slug) or slug.lower() in canonical or path in sources:
                raise WikiError("Hay una página con ID o documento duplicado o no válido.")
            if not path.endswith(".md") or not item["title"].strip():
                raise WikiError("Cada página requiere un documento Markdown y un título.")
            canonical.add(slug.lower())
            try:
                body, anchors = select_sections(source_file(root, path).read_text(encoding="utf-8-sig"), item)
            except WikiError as error:
                raise WikiError(f"{path}. {error}") from None
            pages[f"{slug}.md"] = body
            sources[path] = (slug, anchors)
    if not {"Versionado.md", "Compatibilidad.md"} <= pages.keys():
        raise WikiError("El índice necesita las páginas Versionado y Compatibilidad.")

    def resolve(target, source, image):
        parts = urlsplit(target)
        if parts.scheme or parts.netloc:
            if (parts.scheme not in {"https", "http", "mailto"} or parts.username or parts.password
                    or (parts.scheme in {"https", "http"} and not parts.hostname)):
                raise WikiError("Esquema de enlace o credenciales en URL no autorizados.")
            if any(target.startswith(prefix) for prefix in (f"{REPO}/blob/", f"{REPO}/tree/", f"{REPO}/raw/", "https://raw.githubusercontent.com/erickmrcd/IOP_Dominion/")):
                raise WikiError("Usa una ruta relativa para validar los enlaces a archivos del repositorio.")
            if target == WIKI or target.startswith(f"{WIKI}/"):
                raise WikiError("Enlaza al documento fuente y deja que se resuelva su página de Wiki.")
            return target

        path = unquote(parts.path)
        fragment = unquote(parts.fragment)
        if path:
            path = posixpath.normpath(posixpath.join(posixpath.dirname(source), path)) if not path.startswith("/") else posixpath.normpath(path.lstrip("/"))
        else:
            path = source
        if path in sources and not image:
            slug, anchors = sources[path]
            if fragment and fragment not in anchors:
                raise WikiError(f"La sección de destino de {path} no está generada o no existe.")
            if parts.query:
                raise WikiError("Los enlaces internos a páginas no admiten una consulta.")
            if path == source and fragment and not parts.path:
                return f"#{quote(anchors[fragment])}"
            return page_link(slug, anchors.get(fragment, ""))
        if path in references:
            file, revision = references[path]
            is_image = file.suffix.lower() in IMAGE_SUFFIXES
            if image and not is_image:
                raise WikiError("La referencia no es una imagen compatible.")
            mode = "raw" if is_image else "blob"
            url = f"{REPO}/{mode}/{revision}/{quote(path)}"
            return url + (f"?{parts.query}" if parts.query else "") + (f"#{quote(fragment)}" if fragment else "")
        raise WikiError("El enlace relativo no apunta a una página o un recurso autorizado.")

    for path, (slug, _) in sources.items():
        name = f"{slug}.md"
        pages[name] = rewrite_links(pages[name], path, resolve)
    pages["Home.md"] = (
        "# IOP Dominion\n\n"
        "Documentación pública de la plataforma, generada desde el repositorio.\n\n"
        f"Consulta [Versionado y madurez]({page_link('Versionado')}) para distinguir las versiones "
        f"estables y experimentales y [Compatibilidad]({page_link('Compatibilidad')}) para ver "
        "qué validaciones de software y de campo siguen pendientes.\n\n"
        + navigation(categories, "##")
    )
    pages["_Sidebar.md"] = f"[Inicio]({page_link('Home')})\n\n" + navigation(categories, "###")
    pages["_Footer.md"] = f"Documentación generada desde el [commit `{commit[:12]}`]({REPO}/commit/{commit})."
    for name, body in pages.items():
        if SENSITIVE.search(body):
            raise WikiError(f"{name} contiene un posible secreto, dato de misión o registro interno.")
    return {name: f"{MANAGED}\n\n{body.strip()}\n" for name, body in sorted(pages.items())}


def navigation(categories, level):
    return "\n\n".join(
        f"{level} {category['title']}\n\n"
        + "\n".join(f"- [{item['title']}]({page_link(item['slug'])})" for item in category["pages"])
        for category in categories
    )


def preview_links(pages):
    pattern = re.compile(rf"{re.escape(WIKI)}/([A-Za-z0-9-]+)(?=[#)\s])")
    return {name: pattern.sub(r"\1.md", body) for name, body in pages.items()}


def managed_page(path):
    if path.suffix != ".md" or not (path.stem in SPECIAL or SLUG.fullmatch(path.stem)):
        return False
    if path.is_symlink() or not path.is_file():
        return False
    with path.open(encoding="utf-8", errors="replace") as stream:
        return stream.readline().rstrip("\r\n") == MANAGED


def synchronize(destination, pages):
    destination.mkdir(parents=True, exist_ok=True)
    existing = {path.name: path for path in destination.iterdir()}
    managed = {name: path for name, path in existing.items() if managed_page(path)}
    planned = {Path(name).stem.casefold(): name for name in pages}
    for path in existing.values():
        name = planned.get(path.stem.replace(" ", "-").casefold())
        if name and (path.name != name or path.name not in managed):
            if (
                path.name == name == "Home.md"
                and not path.is_symlink()
                and path.is_file()
                and path.read_bytes().rstrip(b"\r\n") == b"Welcome to the IOP_Dominion wiki!"
            ):
                continue
            raise WikiError(f"Colisión con una página no gestionada o de nombre ambiguo ({name}).")

    deleted = sorted(managed.keys() - pages.keys())
    changed = [
        name for name, body in pages.items()
        if name not in managed or managed[name].read_text(encoding="utf-8") != body
    ]
    if not deleted and changed == ["_Footer.md"]:
        old = managed["_Footer.md"].read_text(encoding="utf-8")
        provenance = rf"commit `[0-9a-f]{{12}}`\]\({re.escape(REPO)}/commit/[0-9a-f]{{40}}\)"
        if re.sub(provenance, "", old) == re.sub(provenance, "", pages["_Footer.md"]):
            return []
    for name in changed:
        (destination / name).write_text(pages[name], encoding="utf-8", newline="\n")
    for name in deleted:
        managed[name].unlink()
    return sorted(changed + deleted)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True, help="Directorio de vista previa o clon de la Wiki.")
    parser.add_argument("--preview", action="store_true", help="Enlaza entre archivos Markdown locales.")
    args = parser.parse_args()
    try:
        pages = generate()
        if args.preview:
            pages = preview_links(pages)
        changed = synchronize(args.output, pages)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.exit(1, f"Wiki: {error}\n")
    print(f"Wiki: {len(pages)} páginas validadas, {len(changed)} archivos modificados.")
    for name in changed:
        print(f"- {name}")


if __name__ == "__main__":
    main()
