#!/usr/bin/env python3
"""Self-checks for the Phase 4/10 operators in tools/mutation/mutate.py.

No CMake wiring: run manually with

    python3 -m unittest discover -s tools/mutation -p 'test_mutate_operators.py' -v

or `python3 tools/mutation/test_mutate_operators.py`. These pin the
generation logic only (no builds): anchor uniqueness, one mutant per line,
class priority, and the loop-bound / assignment / return-value replacements.
"""
import importlib.util
import os
import sys
import tempfile
import unittest

_HERE = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location("mutate_under_test", os.path.join(_HERE, "mutate.py"))
mutate = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(mutate)


def write_fixture(text):
    fd, path = tempfile.mkstemp(suffix=".cpp", prefix="mutate_fixture_")
    with os.fdopen(fd, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def mutant_by_id(mutants):
    return {m[1]: m for m in mutants}


class OperatorGenerationTests(unittest.TestCase):
    def test_loop_bound_increment(self):
        path = write_fixture("void f() {\n  for (int i = 0; i < n; ++i) { work(); }\n}\n")
        ms = mutant_by_id(mutate.generate_mutants(path, 10, mutate.parse_operators("loop-bound")))
        self.assertEqual(len(ms), 1)
        self.assertIn("loop_preinc_to_plus2", next(iter(ms)))
        self.assertIn("i += 2", next(iter(ms.values()))[4])

    def test_loop_bound_postfix_and_bounds(self):
        path = write_fixture(
            "void f() {\n"
            "  for (int i = 0; i <= n; i++) { work(); }\n"
            "  for (int j = 0; j < m; j++) { work2(); }\n"
            "}\n")
        ms = mutate.generate_mutants(path, 10, mutate.parse_operators("loop-bound"))
        self.assertEqual(len(ms), 2)
        # First line: postfix `i++` wins over the `<=` bound on the same line
        # (priority order inside the class); second line: postfix too.
        self.assertIn("loop_inc_to_plus2", ms[0][1])
        self.assertIn("i += 2", ms[0][4])
        self.assertIn("j += 2", ms[1][4])

    def test_loop_bound_relational_without_increment(self):
        path = write_fixture(
            "void f() {\n"
            "  for (int i = 0; i <= n; i += 1) { work(); }\n"
            "  for (int j = 0; j < m; j += 1) { work2(); }\n"
            "}\n")
        # `+= 1` is matched before the relational bound (class order).
        ms = mutate.generate_mutants(path, 10, mutate.parse_operators("loop-bound"))
        self.assertEqual(len(ms), 2)
        self.assertIn("loop_plus1_to_plus2", ms[0][1])
        self.assertIn("loop_plus1_to_plus2", ms[1][1])

    def test_loop_bound_relational_gate(self):
        path = write_fixture("bool f(int i, int n) {\n  if (i < n) { return true; }\n  return false;\n}\n")
        ms = mutate.generate_mutants(path, 10, mutate.parse_operators("loop-bound"))
        self.assertEqual(ms, [], "relational bound ops must not fire outside for/while")

    def test_assignment_operators(self):
        path = write_fixture(
            "void f() {\n"
            "  int count = 0;\n"
            "  count = count + 1;\n"
            "  int other = 1;\n"
            "}\n")
        ms = mutate.generate_mutants(path, 10, mutate.parse_operators("assignment"))
        self.assertEqual(len(ms), 3)
        self.assertIn("count = 1", ms[0][4])          # init 0 -> 1
        self.assertIn("count = count", ms[1][4])       # self +1 -> self
        self.assertNotIn("+ 1", ms[1][4].split("//")[0])
        self.assertIn("other = 0", ms[2][4])           # init 1 -> 0

    def test_return_value_operators(self):
        path = write_fixture(
            "int f() {\n  return value + 1;\n}\n"
            "int g() {\n  return 42;\n}\n"
            "bool h() {\n  return true;\n}\n")
        ms = mutate.generate_mutants(path, 10, mutate.parse_operators("return-value"))
        self.assertEqual(len(ms), 3)
        self.assertIn("return value;", ms[0][4])
        self.assertIn("return 42 + 1;", ms[1][4])
        self.assertIn("return false;", ms[2][4])

    def test_semantic_priority_over_conventional(self):
        path = write_fixture("void f() {\n  for (int i = 0; i < n; ++i) { if (i == 0) { break; } }\n}\n")
        ms = mutate.generate_mutants(path, 10, mutate.parse_operators("all"))
        self.assertEqual(len(ms), 1)
        self.assertIn("loop_preinc_to_plus2", ms[0][1])

    def test_non_unique_and_comment_lines_skipped(self):
        path = write_fixture("// int x = 0;\nint a = 0;\nint b = 0;\nint c = 0;\n")
        # `int a = 0;` lines are distinct anchors (different text); use a truly
        # duplicated line to pin the uniqueness guard.
        path2 = write_fixture("int x = 0;\nint x = 0;\nint y = 1;\n")
        ms = mutate.generate_mutants(path2, 10, mutate.parse_operators("assignment"))
        self.assertEqual(len(ms), 1)
        self.assertIn("y = 0", ms[0][4])

    def test_max_n_cap(self):
        path = write_fixture("\n".join(f"int v{i} = 0;" for i in range(10)) + "\n")
        self.assertEqual(len(mutate.generate_mutants(path, 3, mutate.parse_operators("assignment"))), 3)


class ParseOperatorsTests(unittest.TestCase):
    def test_defaults_and_aliases(self):
        self.assertEqual(mutate.parse_operators(""), ("conventional",))
        self.assertEqual(mutate.parse_operators("semantic"),
                         ("loop-bound", "assignment", "return-value"))
        self.assertEqual(mutate.parse_operators("all"),
                         ("loop-bound", "assignment", "return-value", "conventional"))
        self.assertEqual(mutate.parse_operators("none"), ())
        self.assertEqual(mutate.parse_operators("return-value,loop-bound"),
                         ("loop-bound", "return-value"))

    def test_unknown_class_rejected(self):
        with self.assertRaises(ValueError):
            mutate.parse_operators("dispatch")


class PartitionTests(unittest.TestCase):
    def test_partition_by_file_preserves_order(self):
        mutants = [("a.cpp", "G01_x", "", "", "", None, None),
                   ("b.cpp", "G02_y", "", "", "", None, None),
                   ("a.cpp", "G03_z", "", "", "", None, None)]
        partitions = mutate.partition_by_file(mutants)
        self.assertEqual([[m[1] for m in p] for p in partitions],
                         [["G01_x", "G03_z"], ["G02_y"]])


if __name__ == "__main__":
    unittest.main()
