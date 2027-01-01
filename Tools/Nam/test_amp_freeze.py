"""Regression tests for the NAM source boundary. Run in a full-history checkout."""
import ast
import hashlib
from pathlib import Path
import unittest
from unittest.mock import patch

import ci_sources


# Independent inventory for this capture revision. A missing local include must
# not shrink the set just because the production walker uses is_file().
HEADERS = {
    'Source/' + name + '.h' for name in (
        'Amplifier', 'AmpCatalog', 'NewAmpDSP', 'AmpNativeDSP',
        'AmpNativeCatalog', 'AmpNativeCalibration', 'OriginalAmpDSP',
        'OriginalAmpDefinition', 'NiflheimrDSP', 'NiflheimrDefinition',
    )
}
DISPLAY = 'Source/AmpDisplayNames.h'


class AmpFreezeTests(unittest.TestCase):
    def test_capture_and_dependency_policy(self):
        # A capture retarget or dependency upgrade needs its own review.
        self.assertEqual(ci_sources.LOCK, {
            'capture': 'be0ad28bf68a536fa2025c74103a0c7480c007cf',
            'juce': {'repository': 'juce-framework/JUCE',
                     'commit': 'd6181bde38d858c283c3b7bf699ce6340c050b5d'},
            'trainer': {'repository': 'sdatkinson/neural-amp-modeler',
                        'commit': '0072676419459f5d39e36f5b9fd4172f28d62cbf'},
            'player': {'repository': 'tone-3000/tone3000-plugin',
                       'commit': 'ef6f178ae1ac6412b55fec6f058d86e640e5aaaf'},
            'core': '1f42f88535884450104b8711d7595019afa0495b',
        })
        common = Path(__file__).with_name('common.py')
        module = ast.parse(common.read_text(encoding='utf-8'))
        references = [ast.literal_eval(node.value) for node in module.body
                      if isinstance(node, ast.Assign)
                      and any(isinstance(t, ast.Name) and t.id == 'SOURCE' for t in node.targets)]
        self.assertEqual(references, [ci_sources.LOCK['capture']])

    def test_complete_frozen_inventory(self):
        hashes = ci_sources.capture_hashes()
        self.assertEqual(set(hashes), HEADERS)
        self.assertNotIn(DISPLAY, hashes)
        for name, digest in hashes.items():
            data = (ci_sources.ROOT / name).read_bytes()
            self.assertEqual(digest, hashlib.sha256(data).hexdigest(), name)

    def changed_read(self, name, old, new):
        # Substitute one local file read only. The reference still comes from
        # git show at LOCK['capture']. No worktree or dependency writes.
        target = ci_sources.ROOT / name
        original = Path.read_bytes
        before = original(target)
        self.assertIn(old, before)
        after = before.replace(old, new, 1)
        self.assertNotEqual(after, before)
        return patch.object(Path, 'read_bytes',
                            lambda path: after if path == target else original(path))

    def test_display_only_edit_leaves_capture_unchanged(self):
        hashes = ci_sources.capture_hashes()
        with self.changed_read(DISPLAY, '"VIVØ"'.encode(), b'"UI probe"'):
            self.assertIn(b'"UI probe"', (ci_sources.ROOT / DISPLAY).read_bytes())
            self.assertEqual(ci_sources.capture_hashes(), hashes)

    def test_even_a_frozen_label_or_comment_is_rejected(self):
        for old, new in ((b'"Tight 515"', '"VIVØ"'.encode()), (b'// Brit Edge', b'// Albion 45')):
            with self.subTest(old=old), self.changed_read('Source/AmpCatalog.h', old, new):
                with self.assertRaisesRegex(RuntimeError, r'DSP differs from frozen source: Source/AmpCatalog\.h$'):
                    ci_sources.capture_hashes()

    def test_dsp_and_identity_changes_are_rejected(self):
        cases = (
            ('AmpCatalog', b'glass, britEdge', b'britEdge, glass'),
            ('AmpCatalog', b'AmpRole::lead|AmpRole::highGain', b'AmpRole::clean'),
            ('AmpCatalog', b'legacyAmpModelCount = 15', b'legacyAmpModelCount = 16'),
            ('AmpCatalog', b'ampModelCount - 1;', b'ampModelCount - 2;'),
            ('Amplifier', b'24.0f, 3.2f', b'24.1f, 3.2f'),
            ('OriginalAmpDefinition', b'3.5f,65,13000', b'3.6f,65,13000'),
            ('AmpNativeCalibration', b'-4.50f', b'-4.51f'),
            ('AmpNativeDSP', b'#include "AmpNativeCatalog.h"',
             b'#include "AmpNativeCatalog.h"\n#include "AmpDisplayNames.h"'),
        )
        for stem, old, new in cases:
            name = 'Source/' + stem + '.h'
            with self.subTest(name=name, old=old), self.changed_read(name, old, new):
                with self.assertRaisesRegex(RuntimeError, rf'DSP differs from frozen source: Source/{stem}\.h$'):
                    ci_sources.capture_hashes()


if __name__ == '__main__':
    unittest.main()
