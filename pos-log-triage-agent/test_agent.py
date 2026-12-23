import unittest

from agent import report, run


class AgentTests(unittest.TestCase):
    def test_picks_worst_component(self):
        log = "d t ERROR payment a\nd t ERROR payment b\nd t ERROR printer c"
        self.assertIn("payment (2 errors)", report(run(log)))

    def test_clean_log(self):
        self.assertEqual(report(run("d t INFO scanner ok")), "No errors found.")

    def test_rejects_unknown_tool(self):
        with self.assertRaises(ValueError):
            run("", planner=lambda memory: ("delete_files", None))


if __name__ == "__main__":
    unittest.main()
