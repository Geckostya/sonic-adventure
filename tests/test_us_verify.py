import hashlib
import tempfile
import unittest
from contextlib import ExitStack, redirect_stdout
from io import StringIO
from pathlib import Path
from unittest.mock import patch

from us_verify import verify_main


class VerifyMain(unittest.TestCase):
    def setUp(self):
        stack = ExitStack()
        self.addCleanup(stack.close)
        root = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        self.disc = root / 'orig'
        self.disc.mkdir()
        self.original = self.disc / '1ST_READ.BIN'
        self.original.write_bytes(b'abcde')
        self.output = root / 'rebuilt.bin'
        digest = hashlib.sha256(b'abcde').hexdigest()
        stack.enter_context(patch('us_verify.binaries', return_value=({'1ST_READ.BIN': digest}, {})))
        self.log = stack.enter_context(redirect_stdout(StringIO()))

    def test_equal_complete_file(self):
        self.output.write_bytes(b'abcde')
        self.assertTrue(verify_main(self.disc, self.output))

    def test_same_length_but_one_byte_differs(self):
        self.output.write_bytes(b'abXde')
        self.assertFalse(verify_main(self.disc, self.output))
        self.assertIn('file offset 0x2', self.log.getvalue())

    def test_truncated_matching_prefix(self):
        self.output.write_bytes(b'abcd')
        self.assertFalse(verify_main(self.disc, self.output))
        self.assertIn('file offset 0x4', self.log.getvalue())

    def test_rejects_missing_binary_or_the_original_as_output(self):
        self.assertFalse(verify_main(self.disc, self.output))
        with self.assertRaisesRegex(ValueError, 'output is the original'):
            verify_main(self.disc, self.original)

    def test_does_not_accept_an_unverified_reference(self):
        self.original.write_bytes(b'other')
        self.output.write_bytes(b'other')
        with self.assertRaisesRegex(ValueError, 'wrong US original'):
            verify_main(self.disc, self.output)
