import hashlib
from pathlib import Path
import random
import tempfile
import unittest

from us_layout_data import BASE, locate, verify
from us_layout_reloc_assets import relocated_spans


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

    def test_asset_bridge_translates_pointer_from_verified_placement(self):
        jp_base = int(self.NAME[2:-4], 16)
        first = BASE + 0x200
        target = (first + 1).to_bytes(4, 'little')
        places = [dict(asset=self.NAME, offset=0, address=first, size=4),
                  dict(asset=self.NAME, offset=8, address=first+8, size=4)]
        loaded = {self.NAME: bytes(4) + (jp_base + 1).to_bytes(4, 'little') + bytes(4)}
        bridge = dict(asset=self.NAME, offset=4, address=first+4, size=4, sites=[4],
                      sha256=hashlib.sha256(target).hexdigest())
        self.assertEqual(relocated_spans(places, loaded, [bridge]), [(first+4, target)])
        with self.assertRaisesRegex(ValueError, 'overlaps'):
            relocated_spans(places, loaded, [bridge | {'address': first+2}])
        with self.assertRaisesRegex(ValueError, 'no verified address translation'):
            relocated_spans(places[1:], loaded, [bridge])
        with self.assertRaisesRegex(ValueError, 'digest changed'):
            relocated_spans(places, loaded, [bridge | {'sha256': '0' * 64}])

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
