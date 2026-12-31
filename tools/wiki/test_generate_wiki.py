import hashlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from generate_wiki import MANAGED, REPO, WIKI, WikiError, generate, managed_page, preview_links, synchronize


SOURCE = "1" * 40
NEW_SOURCE = "2" * 40
ASSET = "3" * 40


class WikiTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.output = self.root / "output"
        self.manifest = {
            "categories": [
                {"title": "Guías", "pages": [
                    {"slug": "Versionado", "title": "Versionado", "path": "docs/versions.md"},
                    {"slug": "Compatibilidad", "title": "Compatibilidad", "path": "docs/compat.md",
                     "sections": ["Guía de instalación", "Uso"]},
                ]},
                {"title": "Avanzado", "pages": [
                    {"slug": "Desarrollo", "title": "Desarrollo", "path": "CONTRIBUTING.md"},
                ]},
            ],
            "references": ["assets/a diagram.svg", "assets/manual.pdf"],
        }
        self.write("docs/versions.md", "# Versionado\n\n| A | B |\n|---|---|\n| 1 | 2 |\n")
        self.write("docs/compat.md", "# Documento mixto\n\n## Guía de instalación\n\nTexto.\n\n## Uso\nUso.\n")
        self.write("CONTRIBUTING.md", "# Desarrollo\n\n[Versionado](docs/versions.md)\n")
        self.write("assets/a diagram.svg", "<svg></svg>")
        self.write("assets/manual.pdf", "%PDF-1.4")
        self.write("docs/informe-interno.md", "# Informe interno\nDato reservado para la prueba.\n")

    def write(self, name, body):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(body, encoding="utf-8", newline="\n")

    def pages(self, commit=SOURCE, asset=ASSET):
        with patch("generate_wiki.git_commit", return_value=asset):
            return generate(self.root, commit, self.manifest)

    def test_builds_pages_and_retains_code_tables_and_headings(self):
        code = "```bash\n# Título de ejemplo\n[no interpretar](informe-interno.md)\n```"
        self.write("docs/versions.md", f"# Versionado\n\n{code}\n\n| A | B |\n|---|---|\n| 1 | 2 |\n")
        pages = self.pages()
        self.assertIn(code, pages["Versionado.md"])
        self.assertIn("| A | B |\n|---|---|\n| 1 | 2 |", pages["Versionado.md"])
        self.assertIn("# Compatibilidad\n\n## Guía de instalación", pages["Compatibilidad.md"])
        self.assertIn(f"{REPO}/commit/{SOURCE}", pages["_Footer.md"])

    def test_builds_the_index_and_sidebar_in_manifest_order(self):
        pages = self.pages()
        for name in ("Home.md", "_Sidebar.md"):
            index = pages[name]
            self.assertLess(index.index("Guías"), index.index(f"- [Versionado]({WIKI}/Versionado)"))
            self.assertLess(index.index(f"- [Compatibilidad]({WIKI}/Compatibilidad)"), index.index("Avanzado"))
            self.assertIn(f"[Desarrollo]({WIKI}/Desarrollo)", index)

    def test_preview_navigation_works_between_local_markdown_files(self):
        pages = preview_links(self.pages())
        self.assertIn("[Desarrollo](Desarrollo.md)", pages["Home.md"])
        self.assertIn("[Versionado](Versionado.md)", pages["Desarrollo.md"])
        self.assertIn(f"{REPO}/commit/{SOURCE}", pages["_Footer.md"])

    def test_resolves_pages_anchors_references_and_assets(self):
        self.write("docs/versions.md", """# Versionado

[Manual con ancla](compat.md#gu%C3%ADa-de-instalaci%C3%B3n "título")
[Este documento](#versionado)
![Diagrama](<../assets/a diagram.svg>)
[PDF][manual]
[manual]: ../assets/manual.pdf
[Ejemplo externo](https://example.com/doc_(wiki))
`[referencia de código](informe-interno.md)`
""")
        page = self.pages()["Versionado.md"]
        self.assertIn(f'({WIKI}/Compatibilidad#gu%C3%ADa-de-instalaci%C3%B3n "título")', page)
        self.assertIn("[Este documento](#versionado)", page)
        self.assertIn(f"![Diagrama]({REPO}/raw/{ASSET}/assets/a%20diagram.svg)", page)
        self.assertIn(f"[manual]: {REPO}/blob/{ASSET}/assets/manual.pdf", page)
        self.assertIn("[Ejemplo externo](https://example.com/doc_(wiki))", page)
        self.assertIn("`[referencia de código](informe-interno.md)`", page)

    def test_fails_on_unpublished_section_or_broken_link(self):
        for url in ("compat.md#privado", "#no-existe", "informe-interno.md", "../not-found.pdf"):
            with self.subTest(url=url):
                self.write("docs/versions.md", f"# Versionado\n\n[Guía]({url})\n")
                with self.assertRaises(WikiError):
                    self.pages()
        self.manifest["categories"][0]["pages"][1]["sections"] = ["No existe"]
        with self.assertRaisesRegex(WikiError, "debe existir"):
            self.pages()

    def test_excludes_non_selected_sources_and_sections(self):
        self.write("docs/compat.md", """# Documento mixto

## Guía de instalación

Pública.

## Interno

Reservado, ficha no autorizada, 012345#6789#.

## Uso

Público.
""")
        output = "\n".join(self.pages().values())
        self.assertNotIn("Interno", output)
        self.assertNotIn("Dato reservado", output)
        self.assertNotIn("012345#6789#", output)

    def test_blocks_secrets_and_internal_report_paths_inside_public_material(self):
        for content in ('{"pin":"123456"}', "012345#6789#", "`.pio/informe.log`", "-----BEGIN PRIVATE KEY-----"):
            with self.subTest(content=content):
                self.write("docs/versions.md", f"# Versionado\n\n```text\n{content}\n```\n")
                with self.assertRaisesRegex(WikiError, "posible secreto"):
                    self.pages()

    def test_recognizes_managed_pages_and_preflights_manual_collisions(self):
        self.write("output/Home.md", "# Inicio escrito a mano\n")
        self.write("output/Legacy.md", f"{MANAGED}\n\n# Página retirada\n")
        self.write("output/Manual.md", f"# Manual\n\nEste ejemplo incluye {MANAGED}\n")
        self.assertTrue(managed_page(self.output / "Legacy.md"))
        self.assertFalse(managed_page(self.output / "Manual.md"))
        with self.assertRaisesRegex(WikiError, "Colisión"):
            synchronize(self.output, self.pages())
        self.assertEqual(len(list(self.output.iterdir())), 3)
        self.assertTrue((self.output / "Legacy.md").exists())
        (self.output / "Home.md").rename(self.output / "Home.markdown")
        with self.assertRaisesRegex(WikiError, "Home.md"):
            synchronize(self.output, self.pages())
        (self.output / "Home.markdown").rename(self.output / "Inicio-original.markdown")
        self.assertIn("Legacy.md", synchronize(self.output, self.pages()))
        self.assertFalse((self.output / "Legacy.md").exists())
        self.assertIn("escrito a mano", (self.output / "Inicio-original.markdown").read_text(encoding="utf-8"))
        self.assertIn("ejemplo", (self.output / "Manual.md").read_text(encoding="utf-8"))

    def test_replaces_only_the_unedited_default_home(self):
        welcome = "Welcome to the IOP_Dominion wiki!\n\n"
        self.write("output/Home.md", welcome + "Nota del equipo.\n")
        with self.assertRaisesRegex(WikiError, "Home.md"):
            synchronize(self.output, self.pages())

        self.write("output/Home.md", welcome)
        self.assertIn("Home.md", synchronize(self.output, self.pages()))
        self.assertTrue(managed_page(self.output / "Home.md"))
        self.assertEqual(synchronize(self.output, self.pages()), [])

    def test_is_deterministic_and_leaves_existing_files_when_content_is_identical(self):
        self.assertEqual(self.pages(), self.pages())
        synchronize(self.output, self.pages())
        path = self.output / "_Footer.md"
        mtime = path.stat().st_mtime_ns
        before = hashlib.sha256(path.read_bytes()).digest()
        self.assertEqual(synchronize(self.output, self.pages()), [])
        self.assertEqual(synchronize(self.output, self.pages(NEW_SOURCE)), [])
        self.assertEqual(path.stat().st_mtime_ns, mtime)
        self.assertEqual(hashlib.sha256(path.read_bytes()).digest(), before)
        self.write("docs/versions.md", "# Versionado\n\nAñade una nota al contenido.\n")
        self.assertEqual(synchronize(self.output, self.pages(NEW_SOURCE)), ["Versionado.md", "_Footer.md"])
        self.assertIn(NEW_SOURCE, path.read_text(encoding="utf-8"))

    def test_asset_revision_changes_update_the_page(self):
        self.write("docs/versions.md", "# Versionado\n\n![Diagrama](<../assets/a diagram.svg>)\n")
        synchronize(self.output, self.pages())
        self.assertEqual(
            synchronize(self.output, self.pages(NEW_SOURCE, "4" * 40)),
            ["Versionado.md", "_Footer.md"],
        )


if __name__ == "__main__":
    unittest.main()
