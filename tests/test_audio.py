# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess as sp
import tempfile
import unittest
import wave

ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / 'build' / 'bloodstudio-audio'
FFMPEG = shutil.which('ffmpeg')

# Deterministic Blood/pkg-audio renders for seed 1, pinned on Blood 0.0.29.
HASHES = {
    'jump': 'cffb234187fe3fbe4b823f007ecfdd1a3d0a707ecd441d00e496cff3bf6b9ffd',
    'coin': '9635327687fe57da5e573194762b93a4126386b8e0dec4aca884ad56f3949a4b',
    'click': '3836e407b4ed4d03cf89d5468d1d2198636889a17bb35cf4c462d31e987577d0',
    'hit': 'b204bc39891cd4355240c788dd951f618768267cf759eac4fbaea4e208619ba7',
    'explosion': '516c9b2c19dfe67061bdca26b5c82f2c0d98028be544f8d445553ab4c098e6e2',
    'laser': 'b47a87b95f4daea9e97bfe1956083d20f5350f4bcfcc6d63cfae04cb2d19cb73',
    'footsteps': '12a49f1a832d48dbaa40ab68752345bc6abc9c7d8da8b7f5bbcc00a70c8df84d',
}


def run(args, **kw):
    return sp.run([BIN, *args], capture_output=True, text=True, **kw)


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


class AudioCliTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not BIN.exists():
            raise unittest.SkipTest('build bloodstudio-audio with make studio')

    def test_presets_lists_sfx_and_music(self):
        data = json.loads(run(['presets']).stdout)
        self.assertEqual(data['sfx'], ['hit', 'jump', 'coin', 'explosion', 'laser', 'click', 'footsteps'])
        self.assertIn('loop', data['music'])

    def test_sfx_hashes_are_deterministic_and_wav_valid(self):
        with tempfile.TemporaryDirectory() as tmp:
            for preset, digest in HASHES.items():
                path = Path(tmp) / f'{preset}.wav'
                first = json.loads(run(['sfx', '--preset', preset, '--seed', '1', '--out', str(path)]).stdout)
                self.assertEqual(first['sha256'], digest)
                self.assertEqual(sha256(path), digest)
                again = Path(tmp) / f'{preset}-again.wav'
                run(['sfx', '--preset', preset, '--seed', '1', '--out', str(again)])
                self.assertEqual(sha256(again), digest)
                with wave.open(str(path), 'rb') as wav:
                    self.assertEqual(wav.getnchannels(), 2)
                    self.assertEqual(wav.getsampwidth(), 2)
                    self.assertEqual(wav.getframerate(), 48000)
                    self.assertGreater(wav.getnframes(), 100)
                header = path.read_bytes()[:12]
                self.assertEqual(header[:4], b'RIFF')
                self.assertEqual(header[8:], b'WAVE')

    def test_music_loop_and_loudness(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'loop.wav'
            report = json.loads(run(['music', '--preset', 'loop', '--bpm', '120',
                                     '--bars', '1', '--loop', '--out', str(path)]).stdout)
            self.assertEqual(report['sample_rate'], 48000)
            loud = json.loads(run(['loudness', '--in', str(path)]).stdout)
            self.assertEqual(loud['sample_rate'], 48000)
            self.assertEqual(loud['channels'], 2)
            self.assertEqual(loud['clipped_samples'], 0)
            self.assertLessEqual(loud['true_peak_dbtp'], -0.5)
            self.assertGreater(loud['duration_ms'], 500)

    def test_edit_layer_and_reject_unknown_preset(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp) / 'coin.wav'
            jump = Path(tmp) / 'jump.wav'
            edited = Path(tmp) / 'coin-edit.wav'
            layered = Path(tmp) / 'layer.wav'
            run(['sfx', '--preset', 'coin', '--seed', '1', '--out', str(src)])
            run(['sfx', '--preset', 'jump', '--seed', '1', '--out', str(jump)])
            out = json.loads(run(['edit', '--in', str(src), '--out', str(edited),
                                  '--trim-start', '0.01', '--fade-out', '0.03',
                                  '--normalize', '--speed', '1.1', '--pitch', '2']).stdout)
            self.assertTrue(edited.exists())
            self.assertNotEqual(out['sha256'], HASHES['coin'])
            run(['layer', '--in', str(src), '--in', str(jump), '--out', str(layered), '--start', '0.05'])
            self.assertTrue(layered.read_bytes().startswith(b'RIFF'))
            bad = run(['sfx', '--preset', 'laserbeam', '--out', str(Path(tmp) / 'x.wav')])
            self.assertEqual(bad.returncode, 2)
            self.assertIn(b'unknown SFX preset', bad.stderr.encode())

    def test_ai_hook_requires_env_keys(self):
        env = os.environ.copy()
        env.pop('BLOODSTUDIO_AUDIO_API_URL', None)
        env.pop('BLOODSTUDIO_AUDIO_API_KEY', None)
        with tempfile.TemporaryDirectory() as tmp:
            result = run(['ai', '--prompt', 'coin', '--out', str(Path(tmp) / 'ai.wav')], env=env)
            self.assertEqual(result.returncode, 2)
            self.assertIn('BLOODSTUDIO_AUDIO_API_KEY', result.stderr)

    @unittest.skipUnless(FFMPEG, 'ffmpeg is required for OGG/MP3 export')
    def test_ogg_and_mp3_export_are_valid_containers(self):
        with tempfile.TemporaryDirectory() as tmp:
            wav = Path(tmp) / 'jump.wav'
            ogg = Path(tmp) / 'jump.ogg'
            mp3 = Path(tmp) / 'jump.mp3'
            run(['sfx', '--preset', 'jump', '--seed', '1', '--out', str(wav)])
            run(['export', '--in', str(wav), '--out', str(ogg), '--format', 'ogg'])
            run(['export', '--in', str(wav), '--out', str(mp3), '--format', 'mp3'])
            self.assertEqual(ogg.read_bytes()[:4], b'OggS')
            mp3_bytes = mp3.read_bytes()
            self.assertTrue(mp3_bytes.startswith(b'ID3') or (mp3_bytes[0] == 0xFF and mp3_bytes[1] & 0xE0 == 0xE0))
            probe = sp.run([FFMPEG, '-v', 'error', '-i', str(ogg), '-f', 'null', '-'], capture_output=True)
            self.assertEqual(probe.returncode, 0, probe.stderr)
            probe = sp.run([FFMPEG, '-v', 'error', '-i', str(mp3), '-f', 'null', '-'], capture_output=True)
            self.assertEqual(probe.returncode, 0, probe.stderr)
