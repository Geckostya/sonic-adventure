from pathlib import Path
import tempfile
import unittest

from shc_object import records, section_table
from us_layout_joint import rename_object
from us_layout_asset_object import data_directives


def record(kind, body=b''):
    fields = bytes((kind, len(body) + 3)) + body
    return fields + bytes(((255 - sum(fields)) & 0xff,))


def section(name, size, align):
    body = bytearray(16)
    body[5:9] = size.to_bytes(4, 'big')
    body[9:13] = align.to_bytes(4, 'big')
    body[13] = 0x10
    return record(0x88, bytes(body) + bytes((len(name),)) + name.encode())


class JointLayoutTests(unittest.TestCase):
    def test_rename_preserves_section_order_and_other_records(self):
        payload = record(0x9c, b'example non-section record')
        end = record(0xff)
        with tempfile.TemporaryDirectory() as temp:
            src, dst = (Path(temp) / n for n in ('src.obj', 'dst.obj'))
            src.write_bytes(section('P', 60, 32) + section('D', 40, 4) + payload + end)
            self.assertEqual(rename_object(src, dst, 'G00'), {'P': 'G000', 'D': 'G001'})
            self.assertEqual(list(section_table(dst).items()),
                             [('G000', (60, 32, False)), ('G001', (40, 4, False))])
            self.assertEqual([r for _, r in records(dst)][-2:], [payload, end])

    def test_rename_changes_both_repeated_unit_names(self):
        header = record(0x84, bytes(28) + b"\x04draw\x02SH")
        module = record(0x86, bytes(7) + b"\x04draw\x04C_SHtail")
        with tempfile.TemporaryDirectory() as temp:
            src, dst = (Path(temp) / n for n in ('input.obj', 'output.obj'))
            src.write_bytes(header + module + section('P', 60, 4) + record(0xff))
            rename_object(src, dst, 'GBF')
            got = [raw for _, raw in records(dst)]
            self.assertEqual(got[0][30:-1], b"\x03GBF\x02SH")
            self.assertEqual(got[1][9:-1], b"\x03GBF\x04C_SHtail")

    def test_asset_assembler_words_do_not_align_away_leading_bytes(self):
        lines = list(data_directives(bytes(range(10)), 0x8c010002))
        self.assertEqual(lines, [
            "        .DATA.B H'00",
            "        .DATA.B H'01",
            "        .DATA.L H'05040302,H'09080706",
        ])

    def test_rename_rejects_multiple_entries_in_same_record(self):
        with tempfile.TemporaryDirectory() as temp:
            src, dst = (Path(temp) / n for n in ('src.obj', 'dst.obj'))
            two = section('C', 4, 4)[2:-1] + section('D', 4, 4)[2:-1]
            src.write_bytes(record(0x88, two) + record(0xff))
            with self.assertRaisesRegex(ValueError, 'unsupported section record'):
                rename_object(src, dst, 'G00')


if __name__ == '__main__':
    unittest.main()
