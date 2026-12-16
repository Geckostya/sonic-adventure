import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))

from us_layout import conflicts, coverage


def obj(source, sections, stored=(), imports=None, exports=None):
    return dict(source=source, sections=sections, stored=dict.fromkeys(stored),
                imports=imports or {}, exports=exports or {})


class LayoutTests(unittest.TestCase):
    def test_adjacent_code_and_bss_do_not_overlap(self):
        a = obj('a', {'P': [4, 4], 'B': [32, 8]}, ['P'], {'_f': 8})
        b = obj('b', {'P': [8, 4], 'B': [40, 8]}, ['P'], exports={'_f': 8})
        self.assertEqual(conflicts([a, b]), [])
        self.assertEqual(coverage([a, b], 4, 12)[1], [])

    def test_detects_conflicting_import_and_export(self):
        a = obj('a', {}, imports={'_f': 4})
        b = obj('b', {}, exports={'_f': 8})
        self.assertEqual(conflicts([a, b])[0][1], {'a', 'b'})

    def test_detects_overlapping_bss(self):
        a = obj('a', {'B': [32, 8]})
        b = obj('b', {'B': [36, 4]})
        self.assertEqual(conflicts([a, b])[0][1], {'a', 'b'})

    def test_no_credit_for_unstored_spans_or_gaps(self):
        a = obj('a', {'P': [8, 4], 'B': [12, 4]}, ['P'])
        self.assertEqual(coverage([a], 4, 20)[1], [(4, 8), (12, 20)])

    def test_same_export_rejected_even_at_same_address(self):
        a = obj('a', {}, exports={'_f': 4})
        b = obj('b', {}, exports={'_f': 4})
        self.assertIn('multiply defined', conflicts([a, b])[0][0])


    def test_partial_section_does_not_credit_unchecked_bytes(self):
        a = obj('a', {'P': [4, 12]})
        a['fragments'] = {'P': [[1, 3, None], [6, 4, None]]}
        self.assertEqual(coverage([a], 4, 16)[1], [(4, 5), (8, 10), (14, 16)])
        a['fragments']['P'].append([9, 1, None])
        with self.assertRaisesRegex(ValueError, 'fragment outside section or overlapping'):
            coverage([a], 4, 16)


    def test_distinct_parts_can_share_a_source_name(self):
        first = obj('a', {'P': [4, 4]}, ['P']) | {'part': 1}
        second = obj('a', {'P': [8, 4]}, ['P']) | {'part': 2}
        self.assertEqual(conflicts([first, second]), [])
        self.assertEqual(coverage([first, second], 4, 12)[1], [])
        with self.assertRaisesRegex(ValueError, 'duplicate object'):
            conflicts([first, first])
