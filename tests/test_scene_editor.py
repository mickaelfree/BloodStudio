# SPDX-License-Identifier: GPL-3.0-only
"""Integration checks for desktop scene operations. No graphical display needed."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from desktop.editor import Document, EditorError, HERE


class DesktopTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.doc = Document.open(HERE / 'example.scene')

    def test_move_resize_and_history(self):
        self.assertEqual(len(self.doc.parts), 13)
        original = self.doc.xml
        self.doc.selected = 11
        self.doc.translate((0, 1, 0))
        changed = self.doc.xml
        self.assertNotEqual(changed, original)
        self.doc.undo()
        self.assertEqual(self.doc.xml, original)
        self.doc.undo(True)
        self.assertEqual(self.doc.xml, changed)
        with self.assertRaises(EditorError):
            self.doc.apply((1, 0, 2), True)
        self.assertEqual(self.doc.xml, changed)
        self.doc.apply((2, 4, 6), True)
        self.assertEqual(self.doc.active.size, (2, 4, 6))

    def test_export_reopen_with_id_holes(self):
        self.doc.selected = 3
        self.doc.change('delete')
        dest = self.root / 'copy.rbxlx'
        self.doc.save(dest, export=True)
        other = Document.open(dest)
        self.assertFalse(other.readonly)
        self.assertEqual(self.doc.xml, other.xml)
        with self.assertRaises(EditorError):
            self.doc.save(dest, export=True)

    def test_protect_source_changed_on_disk(self):
        dest = self.root / 'work.scene'
        self.doc.save(dest)
        self.doc.translate((1, 0, 0))
        dest.write_text('# external changes\n')
        with self.assertRaises(EditorError):
            self.doc.save(dest)
        self.assertEqual(dest.read_text(), '# external changes\n')

    def test_binary_inspection_cannot_overwrite_place(self):
        dest = self.root / 'copy.rbxl'
        dest.write_bytes(b'placeholder')
        with patch('desktop.editor.run', return_value=b'{"classes":0,"instances":0,"types":[]}'):
            doc = Document.open(dest)
        self.assertTrue(doc.readonly)
        with self.assertRaises(EditorError):
            doc.save(dest)
        self.assertEqual(dest.read_bytes(), b'placeholder')


if __name__ == '__main__':
    unittest.main()
