import unittest
from parser import parse_line


class TestParser(unittest.TestCase):
    def test_valid_frame(self):
        self.assertEqual(parse_line("L,0,1000\n"), ("L", 0, 1000))

    def test_rejects_short_frame(self):
        with self.assertRaises(ValueError):
            parse_line("L,0\n")

    def test_rejects_non_numeric_field(self):
        with self.assertRaises(ValueError):
            parse_line("L,x,1\n")


if __name__ == "__main__":
    unittest.main()