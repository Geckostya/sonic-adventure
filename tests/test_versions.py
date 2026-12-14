import struct
import tempfile
import unittest
from pathlib import Path

from versions import (Map, align, checked, greedy, kept_words, laid_out, made, masked, model_arrays, reshaped, rewrite,
                      text_rows, translations, words)


def image(*words):
    return struct.pack(f'<{len(words)}I', *words)


# words that look like no address, each its own, so any six in a row occur once
PLAIN = [0x1000 + 7 * n for n in range(64)]
BASE = 0x0C900000


class Align(unittest.TestCase):
    def test_finds_data_the_version_moved_and_masks_its_addresses(self):
        # the version adds four words of code ahead of the data, and holds
        # the same pointer at its own address
        reference = image(*PLAIN[:20], BASE + 0x10, *PLAIN[20:40])
        version = image(1, 2, 3, 4, *PLAIN[:20], BASE + 0x20, *PLAIN[20:40])
        runs, _, _ = align(reference, version)
        self.assertEqual(runs, [[0, 4, 41]])

    def test_leaves_a_changed_word_out_of_any_run(self):
        reference = image(*PLAIN[:30])
        version = image(*PLAIN[:12], 0xDEAD, *PLAIN[13:30])
        runs, _, _ = align(reference, version)
        self.assertEqual(runs, [[0, 0, 12], [13, 13, 17]])


class LaidOut(unittest.TestCase):
    def test_copies_the_version_at_the_reference_s_addresses_and_rewrites_its_addresses(self):
        # the version's word 2 points at its own word 5, which the reference
        # holds at word 4
        image_map = Map(BASE, 32, runs=[(BASE, BASE + 4, 32)])
        version = image(0xFF, 10, 11, BASE + 24, 13, 14, 15, 16, 17)
        out = laid_out(image_map, version, [image_map])
        self.assertEqual(struct.unpack('<8I', out), (10, 11, BASE + 20, 13, 14, 15, 16, 17))

    def test_takes_a_point_row_before_the_map_and_keeps_the_address_s_view(self):
        image_map = Map(BASE, 8, runs=[(BASE, BASE, 8)], points={0x0C123456: 0x0C654320})
        out = laid_out(image_map, image(0x8C123456, 0x0C900004), [image_map])
        self.assertEqual(struct.unpack('<2I', out), (0x8C654320, 0x0C900004))

    def test_leaves_unplaced_bytes_zero_and_an_unmapped_address_as_it_is(self):
        image_map = Map(BASE, 12, runs=[(BASE + 4, BASE, 4)])
        out = laid_out(image_map, image(0x0C000010), [image_map])
        self.assertEqual(struct.unpack('<3I', out), (0, 0x0C000010, 0))

    def test_rewrites_through_the_next_map_where_the_first_places_nothing(self):
        own = Map(BASE, 4, runs=[(BASE, BASE, 4)])
        first = Map(0x0C010000, 8, runs=[(0x0C010000, 0x0C010004, 4)])
        self.assertEqual(rewrite(0x8C010004, [own, first]), 0x8C010000)


class Made(unittest.TestCase):
    def test_records_what_makes_the_version_s_words_the_reference_s(self):
        # the version's pointer names a function whose code moved: no map row
        # places it, so a point row does. Word 3 holds what the reference
        # holds elsewhere, an at row
        reference = image(*PLAIN[:8], 0x0C900400, *PLAIN[8:16])
        version = image(*PLAIN[:8], 0x0C900500, *PLAIN[8:16])
        image_map = made('mod', reference, version, BASE, [])
        checked(image_map, reference, version, [image_map], [])
        self.assertEqual(image_map.points, {0x0C900500: 0x0C900400})
        self.assertEqual(laid_out(image_map, version, [image_map]), reference)

    def test_fills_a_gap_the_version_changed_at_its_length(self):
        reference = image(*PLAIN[:10], 7, 7, *PLAIN[10:20])
        version = image(*PLAIN[:10], 8, 8, *PLAIN[10:20])
        image_map = made('mod', reference, version, BASE, [])
        self.assertEqual(image_map.fills, [(BASE + 40, BASE + 40, 8)])
        self.assertEqual(laid_out(image_map, version, [image_map])[40:48], image(8, 8))

    def test_leaves_zeros_where_the_version_grew_or_shrank_a_gap(self):
        # the ends agree on their words' kinds, and take the version's; the
        # middle doesn't, a float where the reference has a small integer
        reference = image(*PLAIN[:10], 7, 0x444, 0x42, 7, *PLAIN[10:20])
        version = image(*PLAIN[:10], 8, 0xFF80007F, 8, *PLAIN[10:20])
        image_map = made('mod', reference, version, BASE, [])
        self.assertEqual(image_map.fills, [(BASE + 40, BASE + 40, 4), (BASE + 52, BASE + 48, 4)])
        self.assertEqual(laid_out(image_map, version, [image_map])[40:56], image(8, 0, 0, 8))

    def test_places_copies_in_a_gap_too_long_for_difflib(self):
        # two copies of one model: no window of theirs is unique, so only
        # greedy() places them, each at the version's next copy
        model = [0x3F800000 + n for n in range(8)]
        ref = masked(words(image(*model, *model)))
        ver = masked(words(image(5, *model, 6, *model)))
        self.assertEqual(greedy(ref, ver, 0, 16, 0, 18), [[0, 1, 8], [8, 10, 8]])

    def test_rewrites_through_rows_in_any_view(self):
        # 1ST_READ.BIN's rows name its addresses in the cached view
        image_map = Map(0x8C010000, 64, runs=[(0x8C010010, 0x8C010020, 16)])
        self.assertEqual(rewrite(0x8C010024, [image_map]), 0x8C010014)
        self.assertEqual(rewrite(0xAC010024, [image_map]), 0xAC010014)

    def test_reads_what_it_writes(self):
        image_map = Map(BASE, 16, runs=[(BASE, BASE + 4, 8)], fills=[(BASE + 8, BASE + 12, 4)],
                        points={0x0C900020: 0x0C900010}, ats={BASE + 12: 5})
        with tempfile.TemporaryDirectory() as scratch:
            path = Path(scratch) / 'mod.txt'
            image_map.write(path, 'MOD.PRS')
            read = Map.read(path, BASE)
        self.assertEqual((read.size, read.runs, read.fills, read.points, read.ats),
                         (16, [(BASE, BASE + 4, 8)], [(BASE + 8, BASE + 12, 4)], {0x0C900020: 0x0C900010},
                          {BASE + 12: 5}))




def model(base, strips, points, pad=0):
    """A model's bytes at base, with their length: its strips, with pad
    bytes of room past them, one meshset, its points, then the NJS_MODEL."""
    meshes = b''.join(struct.pack(f'<H{len(strip)}H', len(strip), *strip) for strip in strips)
    meshes += bytes(-len(meshes) % 4 + pad)
    meshset = base + len(meshes)
    at = meshset + 24
    body = meshes + struct.pack('<HHIIIII', 0xC000, len(strips), base, 0, 0, 0, 0)
    body += b''.join(struct.pack('<3f', *point) for point in points)
    body += struct.pack('<IIiIIHH3ff', at, 0, len(points), meshset, 0, 1, 0, 0.0, 0.0, 0.0, 1.0)
    return body, at + 12 * len(points)


class Reshaped(unittest.TestCase):
    POINTS = [(float(n), float(n + 1), float(n + 2)) for n in range(0, 12, 3)]

    def images(self, ours, theirs, pad=0):
        """The reference's image with a model of ours strips, the version's
        with theirs, and the model's address in each."""
        head = image(*PLAIN[:8])
        reference, at = model(BASE + len(head), ours, self.POINTS, pad)
        version, to = model(BASE + len(head) + 16, theirs, self.POINTS)
        tail = image(*PLAIN[8:16])
        return head + reference + tail, head + bytes(16) + version + tail, at, to

    def test_reads_a_models_arrays_by_its_counts(self):
        reference, _, at, _ = self.images([[0, 1, 2], [1, 2, 3, 0]], [[0, 1, 2]])
        arrays = model_arrays(reference, BASE, at)
        self.assertEqual(arrays['points'], (at - 48, 48))
        self.assertEqual(arrays['meshes', 0], (BASE + 32, 18))
        self.assertEqual(arrays['meshsets'], (BASE + 32 + 20, 24))
        self.assertIsNone(model_arrays(reference, BASE, BASE))

    def test_places_a_shorter_models_strips_whole_at_the_rooms_start(self):
        ours, theirs = [[0, 1, 2], [1, 2, 3, 0], [2, 3, 0]], [[0, 1, 3], [3, 1, 2]]
        reference, version, at, to = self.images(ours, theirs)
        image_map = made('test', reference, version, BASE, [])
        maps = [image_map]
        checked(image_map, reference, version, maps, [])
        cleared, left = reshaped([at], image_map, reference, version)
        self.assertEqual(left, [])
        out = laid_out(image_map, version, maps)
        found = model_arrays(bytes(out), BASE, at)
        want = model_arrays(version, BASE, to)
        self.assertEqual(found['meshes', 0], (BASE + 32, want['meshes', 0][1]))
        start, length = want['meshes', 0]
        self.assertEqual(out[32:32 + length], version[start - BASE:start - BASE + length])
        # the meshset's count is the version's, and its pointer the reference's
        self.assertEqual(struct.unpack_from('<HHI', out, found['meshsets'][0] - BASE), (0xC000, 2, BASE + 32))
        self.assertEqual(cleared, [(BASE + 32 + length, BASE + 32 + 26)])
        # no word the reference held in the room comes back as an at row
        kept_words(image_map, reference, [], (), cleared)
        self.assertFalse([place for place in image_map.ats if BASE + 32 <= place < BASE + 58])

    def test_leaves_a_model_that_outgrew_its_room_apart(self):
        ours, theirs = [[0, 1, 2]], [[0, 1, 2], [1, 2, 3, 0], [2, 3, 0]]
        reference, version, at, to = self.images(ours, theirs)
        image_map = made('test', reference, version, BASE, [])
        checked(image_map, reference, version, [image_map], [])
        rows = (list(image_map.runs), list(image_map.fills))
        cleared, left = reshaped([at], image_map, reference, version)
        self.assertEqual((cleared, left), ([], [(at, to)]))
        self.assertEqual((image_map.runs, image_map.fills), rows)

    def test_leaves_a_model_the_alignment_placed_whole(self):
        strips = [[0, 1, 2], [1, 2, 3, 0]]
        reference, version, at, _ = self.images(strips, strips)
        image_map = made('test', reference, version, BASE, [])
        checked(image_map, reference, version, [image_map], [])
        rows = (list(image_map.runs), list(image_map.fills), dict(image_map.points))
        self.assertEqual(reshaped([at], image_map, reference, version), ([], []))
        self.assertEqual((image_map.runs, image_map.fills, image_map.points), rows)

if __name__ == '__main__':
    unittest.main()


def strings(*texts):
    """texts, each with its null, on 4."""
    out = b''
    for text in texts:
        out += text + b'\0' * (4 - len(text) % 4)
    return out


class Texts(unittest.TestCase):
    def test_reads_a_table_of_five_lists_one_for_each_language(self):
        # five lists of two, Japanese, English, French, Spanish and German,
        # then the table of them, then the strings
        table_at, strings_at = BASE + 40, BASE + 60
        texts = [b'\x82\xa0', b'\x82\xa2', b'Hi', b'Yo', b'Salut', b'Yo', b'Hola', b'Yo', b'Hallo', b'Yo']
        places, at = [], strings_at
        for text in texts:
            places.append(at)
            at += len(text) + 4 - len(text) % 4
        version = image(*places) + image(*[BASE + 8 * k for k in range(5)]) + strings(*texts)
        self.assertEqual(translations(version, BASE), [[(places[0], places[2]), (places[1], places[3])]])

    def test_gives_a_text_the_english_of_the_japanese_string_the_version_keeps(self):
        # the reference's text is the Japanese string the version keeps in its
        # table; its English is longer than the reference's room for it
        japanese = b'\a\x82\xa0\x82\xa2'
        reference = strings(japanese) + image(*PLAIN[:12])
        texts = [japanese, b'\aHello there', b'F', b'S', b'G']
        table = BASE + len(strings(japanese)) + 4 * 12
        places, at = [], table + 20
        for text in texts:
            places.append(at)
            at += len(text) + 4 - len(text) % 4
        version = strings(japanese) + image(*PLAIN[:12]) + image(*places) + strings(*texts)
        image_map = made('mod', reference, version, BASE, [])
        self.assertEqual(text_rows(image_map, reference, version, [image_map]), {BASE: places[1]})


class Kept(unittest.TestCase):
    def test_keeps_the_reference_s_pointers_and_counts_where_no_row_places_its_data(self):
        reference = image(*PLAIN[:10], BASE + 4, 3, 0x3F800000, *PLAIN[10:20])
        image_map = made('mod', reference, image(*PLAIN[:10], 9, *PLAIN[10:20]), BASE, [])
        image_map.fills = []
        self.assertEqual(kept_words(image_map, reference, []), 2)
        self.assertEqual(image_map.ats, {BASE + 40: BASE + 4, BASE + 44: 3})
