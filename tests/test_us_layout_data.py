import hashlib
from pathlib import Path
import random
import tempfile
import unittest

from us_layout_data import BASE, locate, verify


class DataLayoutTests(unittest.TestCase):
    NAME = 'd_8c167ff0.bin'

    def test_discovery_and_replay_do_not_need_reference(self):
        data = random.Random(7).randbytes(512)
        original = bytes(100) + data + bytes(64)
        spans = locate({self.NAME: data}, original)
        self.assertEqual([(s['address'], s['size']) for s in spans], [(BASE + 100, len(data))])
        with tempfile.TemporaryDirectory() as scratch:
            path = Path(scratch)
            (path / self.NAME).write_bytes(data)
            self.assertEqual(verify(spans, path, path / 'out'), len(data))
            self.assertEqual((path / 'out' / f'{BASE + 100:08x}.bin').read_bytes(), data)
            (path / self.NAME).write_bytes(data[:-1])
            with self.assertRaisesRegex(ValueError, 'digest changed'):
                verify(spans, path)

    def test_ambiguous_copy_is_not_proven(self):
        data = random.Random(12).randbytes(384)
        self.assertEqual(locate({self.NAME: data}, data + data), [])

    def test_does_not_choose_between_overlapping_sources(self):
        data = random.Random(9).randbytes(256)
        second = 'd_8c1b0c88.bin'
        self.assertEqual(locate({self.NAME: data, second: data}, data), [])

    def test_replay_rejects_conflicting_ownership(self):
        data = bytes(128)
        span = dict(asset=self.NAME, offset=0, address=BASE, size=len(data),
                    sha256=hashlib.sha256(data).hexdigest())
        with tempfile.TemporaryDirectory() as scratch:
            path = Path(scratch)
            (path / self.NAME).write_bytes(data)
            with self.assertRaisesRegex(ValueError, 'overlapping span'):
                verify([span, span], path)


if __name__ == '__main__':
    unittest.main()
