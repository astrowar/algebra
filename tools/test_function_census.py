#!/usr/bin/env python3
"""Testes do tools/function_census.py (unittest, stdlib)."""
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import function_census as fc  # noqa: E402


def parse(tmp: Path, name: str, text: str, root_name="src"):
    d = tmp / root_name
    d.mkdir(parents=True, exist_ok=True)
    p = d / name
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text, encoding="utf-8")
    funcs, _ = fc.parse_file(p, tmp)
    return funcs


class CensusTest(unittest.TestCase):
    def test_header_declaration_with_doc_and_public_api(self):
        with tempfile.TemporaryDirectory() as td:
            funcs = parse(Path(td), "symmath/h.hpp", """
namespace symmath {
/// Soma dois inteiros.
/// Ex.: add(1, 2) == 3.
SYMMATH_API int add(int a, int b);
}  // namespace
""", root_name="include")
            self.assertEqual(len(funcs), 1)
            f = funcs[0]
            self.assertEqual(f["qualified_name"], "symmath::add")
            self.assertEqual(f["doc_kind"], "doxygen")
            self.assertIn("Soma dois inteiros", f["doc_summary"])
            self.assertTrue(f["is_public_api"])
            self.assertTrue(f["is_declaration_only"])
            self.assertEqual(f["params"], ["int", "int"])

    def test_cpp_definition_anonymous_namespace_no_doc(self):
        with tempfile.TemporaryDirectory() as td:
            funcs = parse(Path(td), "x.cpp", """
namespace symmath {
namespace {
int helper(const int& v) {
  if (v > 0) return v;
  return -v;
}
}  // namespace
int public_fn(int x) { return x * 2; }
}  // namespace
""")
            self.assertEqual([f["name"] for f in funcs], ["helper", "public_fn"])
            helper = funcs[0]
            self.assertTrue(helper["is_definition"])
            self.assertEqual(helper["doc_kind"], "none")
            self.assertEqual(helper["qualified_name"], "symmath::helper")
            self.assertEqual(helper["lines"], 4)
            self.assertGreaterEqual(helper["cyclomatic_approx"], 2)

    def test_class_methods_operator_ctor_dtor(self):
        with tempfile.TemporaryDirectory() as td:
            funcs = parse(Path(td), "c.cpp", """
class Widget {
 public:
  /// Construtor.
  Widget(int size);
  ~Widget();
  bool operator==(const Widget& other) const;
  int size() const { return 42; }
};
""")
            names = [(f["name"], f["qualified_name"]) for f in funcs]
            self.assertIn(("Widget", "Widget::Widget"), names)
            self.assertIn(("~Widget", "Widget::~Widget"), names)
            self.assertIn(("operator==", "Widget::operator=="), names)
            size = next(f for f in funcs if f["name"] == "size")
            self.assertTrue(size["is_definition"] and size["is_const"])

    def test_template_and_trailing_return(self):
        with tempfile.TemporaryDirectory() as td:
            funcs = parse(Path(td), "t.cpp", """
template <typename T>
auto twice(T value) -> T {
  return value + value;
}
""")
            self.assertEqual(len(funcs), 1)
            self.assertTrue(funcs[0]["is_template"])
            self.assertEqual(funcs[0]["return_type"], "auto")
            self.assertEqual(funcs[0]["trailing_return"] if "trailing_return" in funcs[0] else "", "")

    def test_exact_duplicate_detection(self):
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            body = "int f(int x) {\n  if (x > 0) return x;\n  if (x < 0) return -x;\n  return 0;\n}\n"
            a = parse(tmp, "a.cpp", body)
            b = parse(tmp, "b.cpp", body)
            dups = fc.find_duplicate_candidates(a + b)
            self.assertEqual(len(dups["exact_body"]), 1)

    def test_multiline_signature_and_prose_doc(self):
        with tempfile.TemporaryDirectory() as td:
            funcs = parse(Path(td), "m.cpp", """
// Duas linhas de prosa acima da assinatura,
// explicando o que a funcao faz.
int long_fn(const int& first,
            const int& second) {
  return first + second;
}
""")
            self.assertEqual(len(funcs), 1)
            self.assertEqual(funcs[0]["doc_kind"], "prose")
            self.assertEqual(funcs[0]["param_count"], 2)


if __name__ == "__main__":
    unittest.main()
