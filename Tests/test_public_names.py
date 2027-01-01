#!/usr/bin/env python3
"""Bounded public-document naming regressions; never rewrites research evidence."""
from __future__ import annotations

import ast
import json
from pathlib import Path
import re
import shutil
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
import check_public_names as names


class PublicPresentationContracts(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        policy = self.root / names.POLICY_PATH
        policy.parent.mkdir(parents=True)
        shutil.copyfile(ROOT / names.POLICY_PATH, policy)
        self.policy = names.load_policy(self.root)
        for relative in ["README.md", "COPYRIGHT.txt"] + ["docs/" + name for name in self.policy["public_documents"]]:
            self.write(relative, "Chimera product documentation.\n")

    def write(self, relative, text):
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        return path

    def test_actual_shipped_source_documents_use_product_names(self):
        result = names.validate_source(ROOT)
        self.assertEqual(result["source_documents_checked"], len(self.policy["public_documents"]) + 2)

    def test_original_names_in_captions_tooltips_and_html_data_are_rejected(self):
        for text in ("Original amp: Fender Twin Reverb", "POST: Neve 1073",
                     '<button title="B&#79;SS SD-1">Yellow Asym</button>',
                     'const model = {caption: "Manley Variable Mu"};',
                     "Reference: Mu\u2011Tron III", "  original:  TC  Electronic 2290 "):
            with self.subTest(text=text), self.assertRaisesRegex(RuntimeError, "Original amp/effect name"):
                names.validate_text(text, "injected public presentation", policy=self.policy)

    def test_source_scan_ignores_private_research_catalogs_and_immutable_evidence(self):
        self.write("Source/AmpCatalog.h", 'private_reference = "Fender Twin Reverb";')
        evidence = self.write("docs/evidence/historical/raw.txt", "BOSS SD-1 measured reference\n")
        before = evidence.read_bytes()
        names.validate_source(self.root)
        self.assertEqual(evidence.read_bytes(), before)
        self.write("docs/MANUAL.html", '<script>const catalog=["Fender Twin Reverb"]</script>')
        with self.assertRaisesRegex(RuntimeError, "MANUAL.html"):
            names.validate_source(self.root)

    def test_aliases_descriptors_and_stable_ids_remain_valid(self):
        for text in ("Amber Crown / dense low mids", "Náströnd / Niflheimr", "VIVØ / Chime 30",
                     "Mid-forward soft clipping", "board0_m29_boss_drive", "amatchless.png",
                     "A DRIVE / B DRIVE / A > B / B > A"):
            names.validate_text(text, "preserved product identity", policy=self.policy)

    def test_amp_display_names_keep_released_indices_and_manual_routes(self):
        expected = {
            1: "Albion 45", 2: "VIVØ", 3: "Dual Kiln", 4: "Marked IV", 5: "Vesper VR",
            6: "Rail 800", 7: "Obsidian 751", 10: "Vintage Valve", 14: "Teuton 900",
            18: "Vesper CL", 21: "Sable 100", 23: "Foundry 670", 24: "Náströnd",
            25: "Niflheimr", 27: "Plexus 87",
        }
        source = (ROOT / "Source/AmpCatalog.h").read_text(encoding="utf-8")
        enum = re.search(r"enum class AmpModel\s*:\s*int\s*\{(.*?)\bcount\s*\}", source, re.S)
        self.assertIsNotNone(enum)
        ids = [key.strip() for key in enum.group(1).split(",") if key.strip()]
        display = (ROOT / "Source/AmpDisplayNames.h").read_text(encoding="utf-8")
        entries = re.findall(r'\{\s*AmpModel::(\w+)\s*,\s*"([^"]+)"\s*\}', display)
        self.assertEqual(len(ids), 37)
        self.assertEqual([key for key, _ in entries], ids)
        labels = [label for _, label in entries]
        self.assertEqual(len(set(labels)), 37)
        self.assertEqual((ids[16], labels[16]), ("ironCompact", "Iron Compact"))
        for label in labels:
            names.validate_text(label, "public amp display", policy=self.policy)
        # All unchanged names stay at the original slots. Presentation is never
        # granted an exception to the independent byte-for-byte NAM gate.
        frozen = source.split("ampCatalog{{", 1)[1].split("}};", 1)[0]
        old = re.findall(r'\{\s*"([^"]+)"\s*,', frozen)
        self.assertEqual(len(old), 37)
        self.assertEqual(labels, [expected.get(i, label) for i, label in enumerate(old)])
        manual = (ROOT / "docs/MANUAL.html").read_text(encoding="utf-8")
        routes = ast.literal_eval(manual.split("const AMP_ROUTES=", 1)[1].split("];", 1)[0] + "]")
        models = ast.literal_eval(manual.split("const AMP=", 1)[1].split("];", 1)[0] + "]")
        # The manual is grouped for browsing. Its row numbers are not state IDs.
        active = [label for i, label in enumerate(labels) if i != 16]
        self.assertCountEqual([row[0] for row in routes], active)
        self.assertCountEqual([row[1] for row in models], active)
        for index, label in expected.items():
            with self.subTest(index=index):
                self.assertEqual(labels[index], label)
                self.assertIn(label, [row[0] for row in routes])
                self.assertIn(label, [row[1] for row in models])

    def test_pre_and_post_menu_aliases_match_released_keys_and_manual(self):
        # Check the generator without running its source-file writer.
        script = ast.parse((ROOT / "Tools/generate_pedal_catalog.py").read_text(encoding="utf-8"))
        generated = next(ast.literal_eval(node.value) for node in ast.walk(script)
                         if isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name)
                         and node.targets[0].id == "public_names")
        board = (ROOT / "Source/PedalBoardCatalog.h").read_text(encoding="utf-8")
        menus = (ROOT / "Source/EffectSelectionCatalog.h").read_text(encoding="utf-8")
        effects = (ROOT / "Source/ModelCatalog.h").read_text(encoding="utf-8")
        manual = (ROOT / "docs/MANUAL.html").read_text(encoding="utf-8")

        def cards(section):
            return ast.literal_eval(manual.split(f"const {section}=", 1)[1].split("];", 1)[0] + "]")

        rows = re.findall(r'\{"([^"]+)","([^"]+)","[^"]+",(?:true|false),\d+,', board)
        pedals = re.findall(r'\{"([^"]+)",PedalMenuKind::\w+\}', menus)
        self.assertEqual([name for key, name in rows], list(generated))
        self.assertEqual(pedals[1:], list(generated[1:]))  # Slot 0 is the add-pedal action.
        self.assertCountEqual([row[1] for row in cards("PRE")], pedals[1:])
        renamed = {
            1: ("legacy.drive.0", "Green Howl"), 2: ("legacy.drive.1", "Aurum"),
            4: ("legacy.drive.3", "NoAmp DI"), 5: ("legacy.drive.4", "Onyx B3"),
            6: ("legacy.comp.0", "Clockwork 87"), 7: ("legacy.comp.1", "Red Squeeze"),
            9: ("legacy.comp.3", "Falcon 76"), 11: ("legacy.filter.0", "Q Tide"),
            12: ("legacy.filter.1", "Mu III"), 13: ("legacy.filter.2", "Mu III Down"),
            14: ("legacy.filter.3", "Deep 82"), 16: ("legacy.fuzz.0", "Blackwing Pi"),
            17: ("legacy.fuzz.1", "Full Circle"), 18: ("legacy.fuzz.2", "Bent II"),
            19: ("legacy.fuzz.3", "Mammoth Wool"), 20: ("legacy.fuzz.4", "Fuzz Foundry"),
            22: ("legacy.boost.1", "Rangecrown"), 23: ("legacy.boost.2", "Micro 133"),
            24: ("legacy.boost.3", "Echo Pre"), 26: ("planned.sd1", "Solar Drive"),
            28: ("planned.distortion-plus", "Cross 104"), 29: ("planned.jb2", "Angry Blue"),
            32: ("pre.mod.0", "Azure Chorus"), 42: ("pre.tightboost", "XXXIII"),
            47: ("pre.multiwah", "Q 535"), 51: ("pre.pitchbend", "Red Arc"),
        }
        for index, pair in renamed.items():
            with self.subTest(index=index):
                self.assertEqual(rows[index], pair)

        # POST modulation reuses six PRE aliases. Each family then appends
        # three choices from effectExtensionCatalog in its released order.
        post = cards("POST")
        extensions = effects.split("effectExtensionCatalog{{", 1)[1].split("}};", 1)[0]
        model_names = re.compile(r'\{"([^"]+)","[^"]+","[^"]+",0x')
        extra = model_names.findall(extensions)
        groups = [
            ("Delay", "delay", ["Vector 229", "Orbit 201", "Memory Trail", "Tap Cloud", "Bloom Delay", "Dual Digital"]),
            ("Reverb", "reverb", ["Steel 140", "Hall 224", "Spring Tank", "Hall Prime", "Void Space", "Gated Room"]),
            ("Modulation", "mod", pedals[32:38] + ["Spin Cabinet", "Lunar Vibe", "Ring Forge"]),
        ]
        for slot, (group, key, expected) in enumerate(groups):
            with self.subTest(group=group):
                family = effects.split(f'"{key}model"', 1)[1].split("}}}", 1)[0]
                base = model_names.findall(family)
                if key != "mod":
                    menu = menus.split(" " + key + "{", 1)[1].split("}", 1)[0]
                    self.assertEqual(json.loads("[" + menu + "]"), base)
                self.assertEqual(base + extra[3*slot:3*slot+3], expected)
                self.assertEqual([row[1] for row in post if row[0] == group], expected)

        # Legacy choices must use the same names as their native rack panels.
        native = (ROOT / "Source/PostNativeCatalog.h").read_text(encoding="utf-8")
        rack = re.findall(r'^    \{"([^"]+)","[^"]+",\d+, \{\{', native, re.M)
        self.assertEqual(len(rack), 18)
        for i, (group, key, menu_key) in enumerate([("Bus Compressor", "bus", "compressor"),
                                                    ("Preamp", "preamp", "preamp"),
                                                    ("Equalizer", "eq", "equalizer")]):
            with self.subTest(group=group):
                family = effects.split(f'"{key}model"', 1)[1].split("}}}", 1)[0]
                menu = menus.split(" " + menu_key + "{", 1)[1].split("}", 1)[0]
                self.assertEqual(json.loads("[" + menu + "]"), rack[i*6:i*6+3])
                self.assertEqual(model_names.findall(family), rack[i*6:i*6+3])
                self.assertEqual([row[1] for row in post if row[0] == group], rack[i*6:i*6+6])

    def test_only_exact_attribution_fragments_are_exempt(self):
        source = "\n".join(self.policy["required_attribution_exceptions"]["THIRD_PARTY_NOTICES.md"])
        path = self.write("docs/THIRD_PARTY_NOTICES.md", source)
        names.validate_document(path, root=self.root)
        self.write("docs/THIRD_PARTY_NOTICES.md", source + "\nOur new ENGL amplifier.\n")
        with self.assertRaisesRegex(RuntimeError, "Original amp/effect name"):
            names.validate_document(path, root=self.root)
        with self.assertRaisesRegex(RuntimeError, "Original amp/effect name"):
            names.validate_document(self.write("docs/MANUAL.html", source), root=self.root)

    def test_unexpected_extra_packaged_text_is_still_checked(self):
        stage = self.root / "payload"
        stage.mkdir()
        (stage / "MANUAL.html").write_text("Chimera sound controls", encoding="utf-8")
        (stage / "payload-manifest.json").write_text(json.dumps({"id": "board0_m29_boss_drive"}), encoding="utf-8")
        names.validate_stage(stage, self.root)
        for file in ("extra-caption.txt", "Verification.txt", "CTest.log"):
            path = stage / file
            path.write_text("BOSS SD-1 reference", encoding="utf-8")
            with self.subTest(file=file), self.assertRaisesRegex(RuntimeError, "Original amp/effect name"):
                names.validate_stage(stage, self.root)
            path.unlink()

    def test_research_document_is_not_an_allowed_public_attachment(self):
        with self.assertRaisesRegex(RuntimeError, "Research/unreviewed document"):
            names.validate_document_names(["MANUAL.html", "MODELS_AND_REFERENCE.md"], self.root)
        path = self.write("payload/ARTWORK_PROMPTS.json", "{}")
        with self.assertRaisesRegex(RuntimeError, "Research document"):
            names.validate_stage(path.parent, self.root)

    def test_missing_public_document_does_not_silently_pass(self):
        (self.root / "docs/MANUAL.html").unlink()
        with self.assertRaisesRegex(RuntimeError, "missing"):
            names.validate_source(self.root)


if __name__ == "__main__":
    unittest.main()
