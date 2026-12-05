import importlib.util
from pathlib import Path
import unittest


SOURCE = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("convert_banks", SOURCE / "scripts/convert_banks.py")
converter = importlib.util.module_from_spec(spec)
spec.loader.exec_module(converter)


class ConverterTests(unittest.TestCase):
    def test_verbatim_text_and_quoted_semicolons(self):
        line = 'B-001-002-003;"Question; en?";One;Two;Three;Four;Question fr?;Un;Deux;Trois;"Quatre; oui"'
        question_id, english, french, recovered = converter.parse_row(line, "B")
        self.assertEqual(question_id, "B-001-002-003")
        self.assertEqual(english["q"], "Question; en?")
        self.assertEqual(french["o"][-1], "Quatre; oui")
        self.assertEqual(french["s"], "B-001")
        self.assertEqual(french["a"], 0)
        self.assertTrue(recovered)

    def test_quoted_semicolon_with_ric_literal_quotes(self):
        line = ('B-001-002-003;"What; why?";"CQ" followed by an answer;b;c;d;'
                'Question fr?;un;deux;trois;quatre')
        _, en, fr, recovered = converter.parse_row(line, "B")
        self.assertEqual(en["q"], "What; why?")
        self.assertEqual(en["o"][0], '"CQ" followed by an answer')
        self.assertEqual(fr["q"], "Question fr?")
        self.assertTrue(recovered)

    def test_quoted_semicolon_does_not_hide_missing_field(self):
        with self.assertRaises(ValueError):
            converter.parse_row('B-001-002-003;"Q; detail";1;2;3;4;Q;1;2;3', "B")

    def test_rejoins_extra_tail_pieces(self):
        row = "A-002-003-004;Question?;a;b;c;d;Question?;un;deux;trois;quatre; oui"
        _, _, french, recovered = converter.parse_row(row, "A")
        self.assertEqual(french["o"][-1], "quatre; oui")
        self.assertTrue(recovered)

    def test_rejects_bad_rows(self):
        for row in (
            "invalid;Q;1;2;3;4;Q;1;2;3;4",
            "B-001-002-003;Q;1;2;3;4;Q;1;2;3",
            "B-001-002-003;Q;1;2;3;4;Q;1;2;3; ",
            "B-001-002-003;Q;1;2;3;4;Q;1;2;3; 1",
        ):
            with self.subTest(row=row), self.assertRaises(ValueError):
                converter.parse_row(row, "B")

    def test_official_pools(self):
        for name, rows, topics in (("basic", 984, 100), ("advanced", 549, 50)):
            en, fr = converter.read_bank(SOURCE / "data/raw", name)
            self.assertEqual(len(en), rows)
            self.assertEqual(len({row["id"][:-4] for row in en}), topics)
            self.assertEqual([r["id"] for r in en], [r["id"] for r in fr])


if __name__ == "__main__":
    unittest.main()
