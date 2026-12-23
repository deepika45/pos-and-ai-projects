import os
import unittest
from pathlib import Path

from rag import Retriever, answer, load_chunks


class RagTests(unittest.TestCase):
    def setUp(self):
        os.environ.pop("AZURE_OPENAI_URL", None)
        self.r = Retriever(load_chunks(Path(__file__).parent / "manuals"))

    def test_finds_right_manual(self):
        self.assertEqual(self.r.search("card payment times out")[0][0], "payments.md")
        self.assertEqual(self.r.search("receipt printer offline")[0][0], "printer.md")

    def test_unknown_question(self):
        self.assertIn("don't know", answer("weather tomorrow", self.r))


if __name__ == "__main__":
    unittest.main()
