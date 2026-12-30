# SPDX-License-Identifier: GPL-3.0-only
"""The build tests use private temporary fixtures and no desktop or network."""
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from desktop.project import Conflict, Project, ProjectError, Source


class ProjectTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.config = self.root / 'demo place.project.json'
        self.config.write_text(json.dumps({'tree': {'A': {'$path': 'src'},
                                                   'B': {'$path': 'only.lua'}}}))
        src = self.root / 'src'
        src.mkdir()
        self.file = src / 'test.server.luau'
        self.file.write_bytes(b'\xef\xbb\xbfprint(1)\r\n')
        (src / 'ignored.json').write_text('{}')
        (self.root / 'only.lua').write_text('return 1')
        (self.root / 'unused.luau').write_text('return 0')
        (src / 'link.lua').symlink_to(self.root / 'unused.luau')
        self.project = Project(self.config)
        self.env = patch.dict(os.environ, {'BLOODSTUDIO_POSTPROCESS': '', 'ROJO_BIN': 'rojo',
                                           'BLOODSTUDIO_BIN': 'check', 'LUNE_BIN': 'lune',
                                           'RUSTUDIO_BIN': 'rustudio'})
        self.env.start()
        self.addCleanup(self.env.stop)

    def test_scoped_scripts(self):
        self.assertEqual(set(self.project.scripts()), {'src/test.server.luau', 'only.lua'})

    def test_bad_config_and_outside_source(self):
        for data in ([], {'tree': {'A': {'$path': '../other'}}}):
            self.config.write_text(json.dumps(data))
            with self.assertRaises(ProjectError):
                self.project.scripts()

    def test_removed_source_is_not_recreated(self):
        doc = Source(self.root, self.file)
        self.file.unlink()
        with self.assertRaises(Conflict):
            doc.save('changed')
        self.assertFalse(self.file.exists())

    def test_preserve_encoding_and_detect_external_change(self):
        doc = Source(self.root, self.file)
        self.assertEqual(doc.text, 'print(1)\n')
        doc.save('print(2)\n')
        self.assertEqual(self.file.read_bytes(), b'\xef\xbb\xbfprint(2)\r\n')
        self.file.write_text('external')
        with self.assertRaises(Conflict):
            doc.save('lost')
        self.assertEqual(self.file.read_text(), 'external')

    def test_symlink_replacement_rejected(self):
        doc = Source(self.root, self.file)
        self.file.unlink()
        self.file.symlink_to(self.root / 'only.lua')
        with self.assertRaises(ProjectError):
            doc.save('changed')
        self.assertEqual((self.root / 'only.lua').read_text(), 'return 1')

    def fake_run(self, args, **kw):
        self.assertEqual(Path(kw['cwd']), self.root)
        if args[0] == 'rojo':
            self.assertEqual(args[1:4], ['build', self.config.name, '-o'])
            Path(args[-1]).write_bytes(b'raw')
        elif args[0] == 'lune':
            self.assertEqual(args[1], 'run')
            self.assertEqual(Path(args[-2]).read_bytes(), b'raw')
            Path(args[-1]).write_bytes(b'processed')
        else:
            self.assertEqual(args[:2], ['check', '--classes'])
            self.assertTrue(Path(args[-1]).exists())
        return subprocess.CompletedProcess(args, 0, b'{"instances":3,"classes":2}', b'')

    def test_build_postprocess_and_protect_external_edit(self):
        with patch('desktop.project.subprocess.run', side_effect=self.fake_run):
            self.assertEqual(self.project.build()['instances'], 3)
            self.assertEqual(self.project.output.read_bytes(), b'raw')
            os.environ['BLOODSTUDIO_POSTPROCESS'] = 'transform.luau'
            (self.root / 'transform.luau').write_text('return')
            self.project.build()
            self.assertEqual(self.project.output.read_bytes(), b'processed')
            self.project.output.write_bytes(b'from editor')
            with self.assertRaises(Conflict):
                self.project.build()
            self.assertEqual(self.project.output.read_bytes(), b'from editor')
            self.project.build(approval=self.project.external_revision())
            self.assertEqual(self.project.output.read_bytes(), b'processed')
            self.assertEqual(len([p for p in self.project.output.parent.glob('*.rbxl')
                                  if p.read_bytes() == b'from editor']), 1)

    def test_edited_while_building(self):
        def changed(args, **kw):
            item = self.fake_run(args, **kw)
            if args[0] == 'check':
                self.project.output.write_bytes(b'external')
            return item
        with patch('desktop.project.subprocess.run', side_effect=changed):
            with self.assertRaises(Conflict):
                self.project.build()
        self.assertEqual(self.project.output.read_bytes(), b'external')

    def test_failed_validation_preserves_previous_copy(self):
        def fail(args, **kw):
            if args[0] == 'check':
                return subprocess.CompletedProcess(args, 1, b'', b'bad rbxl')
            return self.fake_run(args, **kw)
        with patch('desktop.project.subprocess.run', side_effect=self.fake_run):
            self.project.build()
        with patch('desktop.project.subprocess.run', side_effect=fail):
            with self.assertRaisesRegex(ProjectError, 'bad rbxl'):
                self.project.build()
        self.assertEqual(self.project.output.read_bytes(), b'raw')

    def test_confirmation_only_covers_the_approved_revision(self):
        self.project.output.parent.mkdir(exist_ok=True)
        self.project.output.write_bytes(b'editor v1')
        approved = self.project.external_revision()
        self.project.output.write_bytes(b'editor v2')
        with patch('desktop.project.subprocess.run') as run:
            with self.assertRaises(Conflict):
                self.project.build(approval=approved)
            run.assert_not_called()
        self.assertEqual(self.project.output.read_bytes(), b'editor v2')

    def test_open_only_local_copy(self):
        with patch('desktop.project.subprocess.Popen') as popen:
            with self.assertRaises(ProjectError):
                self.project.launch(play=True)
            self.project.output.parent.mkdir(exist_ok=True)
            self.project.output.write_bytes(b'local')
            self.project.launch(play=True)
            self.assertEqual(popen.call_args.args[0], ['rustudio', str(self.project.output), '--play'])
            self.project.launch(play=False)
            self.assertEqual(popen.call_args.args[0], ['rustudio', str(self.project.output)])
