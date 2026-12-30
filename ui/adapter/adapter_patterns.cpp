/* adapter_patterns.cpp - [PATTERNS-REPL] réplica do tutorial Wolfram "Patterns"
 * na superfície do REPL (docs/patterns_wolfram_replica.md).
 *
 * Por que um parser PRÓPRIO em texto cru: a gramática C99 (parser.c) não tem
 * cabeças arbitrárias f(x_), blanks `_`/`__`, `..`, `|` nem `:` — o argv do
 * padrão viaja como TEXTO (mesmo precedente de dsolve: argv[0] nome-de-classe
 * cru). As ops são comando-único (sem forma-expressão aninhável), como dsolve.
 *
 * Gramática do padrão (precedência: `|` < `+`/`-` < `*`/`/` < `^` < unário):
 *   x_  _  __  ___  x__  x___        blank / sequência (1+ / 0+)
 *   x_Rational  _Integer  __List     blank/sequência tipada
 *   f(p, ...)                        headed (cabeça arbitrária)
 *   [p, ...]                         padrão de lista (List com parts)
 *   p | q                            alternativa
 *   x : p                            named (liga o todo o candidato)
 *   Except[p] / Except[p, q]         exceção
 *   Repeated[p, min, max] / Repeated[p, n]   (n = exato)
 *   p..  p...                        repeated 1+ / 0+
 *   Longest[p] / Shortest[p]         ordem de tentativa de sequência
 *   número / símbolo / a+b / x^2     literal estrutural (OfType com parts)
 * Template de `replace`: mesma gramática de expressão, mas `nome_` é
 * placeholder de binding e cabeças viram custom_function/FnKind.
 *
 * Contrastes documentados: binding de sequência é nó List (não Sequence com
 * splice); sem Flat/Orderless; `Repeated(p, n)` aqui é exato (WL: até n). */
#include "adapter_common.h"

#include <cctype>
#include <functional>

namespace {

bool is_alpha_c(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_'; }
bool is_alnum_c(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

/* --- predicados tipados (identidade estável para pattern_equal) ---------- */

NamedPredicate type_predicate(const std::string& id, NodeIdentity target) {
  return NamedPredicate{Identifier{id}, [target](const Expression& e) { return e.type() == target; }};
}
NamedPredicate integer_predicate() {
  return NamedPredicate{Identifier{"is_integer"},
                        [](const Expression& e) {
                          if (e.type() != identity_of(NumericNodeType::Rational)) return false;
                          const auto r = e.try_rational();
                          return r.has_value() && r->is_integer();
                        }};
}
/* Devolve false se `head` não é um tipo conhecido de blank tipado. */
bool head_type_of(const std::string& head, NodeIdentity* target, bool* is_integer) {
  *is_integer = false;
  if (head == "Integer") {
    *is_integer = true;
    return true;
  }
  static const struct {
    const char* name;
    NodeIdentity target;
  } kHeads[] = {{"Rational", identity_of(NumericNodeType::Rational)}, {"Symbol", identity_of(AtomicNodeType::Symbol)},
                {"Constant", identity_of(AtomicNodeType::Constant)},  {"Add", identity_of(AlgebraicNodeType::Add)},
                {"Mul", identity_of(AlgebraicNodeType::Mul)},            {"Pow", identity_of(AlgebraicNodeType::Pow)},
                {"Fn", identity_of(FunctionalNodeType::Fn)},              {"List", identity_of(StructuralNodeType::List)},
                {"Numeric", identity_of(NumericNodeType::Approximate)},    {"Complex", identity_of(NumericNodeType::Complex)}};
  for (const auto& h : kHeads)
    if (head == h.name) {
      *target = h.target;
      return true;
    }
  return false;
}

Pattern typed_node(NodeIdentity target, std::vector<Pattern> parts) {
  Pattern p;
  p.kind = PatternKind::OfType;
  p.target = target;
  p.parts = std::move(parts);
  return p;
}
Pattern typed_blank(const std::string& name, const std::string& head) {
  NodeIdentity target;
  bool is_integer = false;
  // REVIEW(defect)[CONFIRMED]: __Foo / ___Foo -> sequence of an empty pattern matches anything, instead of a syntax error; expected typed_blank to set failed (the single-underscore path does).
  if (!head_type_of(head, &target, &is_integer)) return Pattern(); /* erro sinalizado pelo chamador */
  const NamedPredicate pred = is_integer ? integer_predicate() : type_predicate("is_" + head, target);
  if (name.empty()) return is_integer ? satisfying(pred) : of_type(target);
  return conditional(variable(Identifier{name}), pred);
}

/* --- parser de padrões ---------------------------------------------------- */

// Cursor de texto comum aos dois parsers (PatternParser e TemplateParser):
// campos e helpers skip_ws/peek/eat/parse_ident eram copias identicas.
struct TextCursorParser {
  const char* text;
  std::size_t pos = 0;
  bool failed = false;

  void skip_ws() {
    while (text[pos] == ' ' || text[pos] == '	') ++pos;
  }
  char peek() {
    skip_ws();
    return text[pos];
  }
  bool eat(char c) {
    skip_ws();
    if (text[pos] == c) {
      ++pos;
      return true;
    }
    return false;
  }
  std::string parse_ident() {
    skip_ws();
    if (!is_alpha_c(text[pos])) {
      failed = true;
      return {};
    }
    const std::size_t start = pos;
    while (is_alnum_c(text[pos])) ++pos;
    return std::string(text + start, pos - start);
  }
};

struct PatternParser : TextCursorParser {
  bool expect(char c) {
    if (!eat(c)) {
      failed = true;
      return false;
    }
    return true;
  }
  bool parse_int(long long* out) {
    skip_ws();
    bool negative = false;
    if (text[pos] == '-') { /* Repeated(p, 0, -1): -1 = sem teto (mesma
                              * convenção do motor engine/patterns.hpp) */
      ++pos;
      negative = true;
    }
    if (!std::isdigit(static_cast<unsigned char>(text[pos]))) {
      failed = true;
      return false;
    }
    long long v = 0;
    while (std::isdigit(static_cast<unsigned char>(text[pos]))) {
      // REVIEW(defect)[CONFIRMED]: Repeated(_, 999999999999999999999) matches a single value (signed overflow in the accumulator, undefined behaviour); expected an overflow guard before accumulating.
      v = v * 10 + (text[pos] - '0');
      ++pos;
    }
    *out = negative ? -v : v;
    return true;
  }
  std::string parse_number_text() {
    skip_ws();
    const std::size_t start = pos;
    while (std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
    if (text[pos] == '.' && std::isdigit(static_cast<unsigned char>(text[pos + 1]))) {
      ++pos;
      while (std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
    }
    if (text[pos] == 'e' || text[pos] == 'E') {
      const std::size_t save = pos;
      ++pos;
      if (text[pos] == '+' || text[pos] == '-') ++pos;
      if (std::isdigit(static_cast<unsigned char>(text[pos]))) {
        while (std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
      } else {
        pos = save;
      }
    }
    return std::string(text + start, pos - start);
  }

  Pattern parse_pattern() { return parse_alt(); }

  Pattern parse_alt() {
    Pattern left = parse_postfix();
    if (failed) return left;
    std::vector<Pattern> branches;
    while (peek() == '|') {
      ++pos; /* '|' */
      branches.push_back(left);
      left = parse_postfix();
      if (failed) return left;
    }
    if (branches.empty()) return left;
    branches.push_back(left);
    Pattern alt;
    alt.kind = PatternKind::Alternative;
    alt.parts = std::move(branches);
    return alt;
  }

  Pattern parse_postfix() {
    Pattern base = parse_add();
    if (failed) return base;
    while (peek() == '.') {
      // REVIEW(defect)[LIKELY]: pattern ending in a lone '.' reads text[pos + 2] past the NUL terminator; expected the pos + 1 check first (or a bounds-checked peek).
      if (text[pos + 2] == '.' && text[pos + 1] == '.') { /* '...' */
        pos += 3;
        base = repeated(base, 0, -1);
      } else if (text[pos + 1] == '.') { /* '..' */
        pos += 2;
        base = repeated(base, 1, -1);
      } else {
        break;
      }
      if (failed) return base;
    }
    return base;
  }

  /* `ident` já lido: decide blank / headed / Except / Repeated / Longest /
   * literal-comprado. `is_blank`/`name`/`underscores` vêm do chamador. */
  Pattern finish_ident(const std::string& ident, const std::string& name, int underscores) {
    if (underscores > 0) return blank_pattern(name, underscores);
    if (peek() == ':') {
      ++pos;
      Pattern inner = parse_alt();
      return failed ? inner : named(Identifier{name}, inner);
    }
    if (peek() == '(') {
      ++pos;
      if (ident == "Except") return finish_except();
      if (ident == "Repeated") return finish_repeated();
      if (ident == "Longest" || ident == "Shortest") return finish_longest_shortest(ident == "Longest");
      std::vector<Pattern> args;
      if (!eat(')')) {
        for (;;) {
          args.push_back(parse_pattern());
          if (failed) return Pattern();
          if (eat(',')) continue;
          break;
        }
        if (!expect(')')) return Pattern();
      }
      Pattern head;
      head.kind = PatternKind::Headed;
      head.name = Identifier{ident};
      head.parts = std::move(args);
      return head;
    }
    /* literal: folha simbólica (a, x^2, a+b combinados pelos níveis de precedência) */
    return literal(symbol(ident));
  }

  Pattern blank_pattern(const std::string& name, int underscores, const std::string& head = "") {
    if (underscores == 1) {
      if (!head.empty()) {
        NodeIdentity t;
        bool is_int = false;
        if (!head_type_of(head, &t, &is_int)) {
          failed = true;
          return Pattern();
        }
        return typed_blank(name, head);
      }
      return name.empty() ? any() : variable(Identifier{name});
    }
    Pattern element = head.empty() ? any() : typed_blank("", head);
    if (!head.empty() && failed) return Pattern();
    return underscores == 2 ? sequence_one_or_more(element, Identifier{name})
                            : sequence_zero_or_more(element, Identifier{name});
  }

  Pattern finish_except() {
    Pattern exception = parse_pattern();
    if (failed) return exception;
    if (eat(',')) {
      Pattern inner = parse_pattern();
      if (failed) return inner;
      if (!expect(')')) return Pattern();
      return except(exception, inner);
    }
    if (!expect(')')) return Pattern();
    return except(exception);
  }
  Pattern finish_repeated() {
    Pattern element = parse_pattern();
    if (failed) return element;
    if (!eat(',')) {
      failed = true;
      return element;
    }
    long long first = 0;
    if (!parse_int(&first)) return element;
    long long second = first; /* Repeated[p, n] = exato (divergência documentada) */
    if (eat(',')) {
      if (!parse_int(&second)) return element;
    }
    if (!expect(')')) return element;
    return repeated(element, first, second);
  }
  Pattern finish_longest_shortest(bool longest) {
    Pattern inner = parse_pattern();
    if (failed) return inner;
    if (!expect(')')) return inner;
    if (inner.kind != PatternKind::Sequence) {
      failed = true; /* Longest/Shortest só se aplica a sequência */
      return inner;
    }
    inner.longest = longest;
    return inner;
  }

  Pattern parse_primary() {
    const char c = peek();
    if (c == '(') {
      ++pos;
      Pattern inner = parse_pattern();
      if (failed) return inner;
      return expect(')') ? inner : Pattern();
    }
    if (c == '[') {
      ++pos;
      std::vector<Pattern> items;
      if (!eat(']')) {
        for (;;) {
          items.push_back(parse_pattern());
          if (failed) return Pattern();
          if (eat(',')) continue;
          break;
        }
        if (!expect(']')) return Pattern();
      }
      return typed_node(identity_of(StructuralNodeType::List), std::move(items));
    }
    if (std::isdigit(static_cast<unsigned char>(c))) {
      bool ok = false;
      const Expression num = number_from_text(parse_number_text(), &ok);
      if (!ok || num.is_null()) {
        failed = true;
        return Pattern();
      }
      return literal(num);
    }
    if (is_alpha_c(c)) {
      std::string ident = parse_ident();
      if (failed) return Pattern();
      /* separa run de underscores finais: x__ -> name=x, underscores=2 */
      std::size_t run = 0;
      while (run < ident.size() && ident[ident.size() - 1 - run] == '_') ++run;
      if (run > 3u) {
        failed = true;
        return Pattern();
      }
      if (run > 0u && ident.size() == run) {
        /* só underscores: _ / __ / ___ */
        return blank_pattern("", static_cast<int>(run));
      }
      if (run > 0u) {
        return finish_ident(ident.substr(0, ident.size() - run),
                            ident.substr(0, ident.size() - run), static_cast<int>(run));
      }
      /* blank com cabeça: nome[_]cabeça — x_Rational, _Integer, __List. */
      {
        const std::size_t first_us = ident.find('_');
        if (first_us != std::string::npos) {
          std::size_t lead = 0;
          while (first_us + lead < ident.size() && ident[first_us + lead] == '_') ++lead;
          if (lead <= 3u && first_us + lead < ident.size()) {
            const std::string name = ident.substr(0, first_us);
            const std::string head = ident.substr(first_us + lead);
            if (is_alpha_c(head[0]))
              return blank_pattern(name, static_cast<int>(lead), head);
          }
        }
      }
      return finish_ident(ident, ident, 0);
    }
    failed = true;
    return Pattern();
  }

  /* Níveis de precedência sobre folhas (parse_primary devolve a folha já
   * completa): ^ (direita) > * / > + -. Literais compostos viram OfType com
   * parts — precedência única, sem tail recursivo. */
  // REVIEW(unhandled)[CONFIRMED]: parse_mul/parse_power call parse_primary, never parse_unary, so patterns '-x', '2 * -3' are syntax errors; expected the precedence chain to route through parse_unary.
  Pattern parse_power() {
    Pattern base = parse_primary();
    if (failed) return base;
    if (peek() == '^') {
      ++pos;
      bool negative = false;
      if (peek() == '-') { /* expoente assinado: x^-2 (paridade com o parser C99) */
        ++pos;
        negative = true;
      }
      Pattern exponent = parse_power();
      if (failed) return Pattern();
      if (negative)
        exponent = typed_node(identity_of(AlgebraicNodeType::Mul), {literal(number(-1)), exponent});
      return typed_node(identity_of(AlgebraicNodeType::Pow), {base, exponent});
    }
    return base;
  }
  Pattern parse_unary() {
    if (peek() == '-') {
      ++pos;
      Pattern inner = parse_unary();
      if (failed) return inner;
      return typed_node(identity_of(AlgebraicNodeType::Mul), {literal(number(-1)), inner});
    }
    return parse_power();
  }
  Pattern parse_mul() {
    Pattern left = parse_power();
    if (failed) return left;
    while (peek() == '*' || peek() == '/') {
      const char op = text[pos++];
      Pattern right = parse_power();
      if (failed) return left;
      if (op == '*') {
        left = typed_node(identity_of(AlgebraicNodeType::Mul), {left, right});
      } else {
        left = typed_node(identity_of(AlgebraicNodeType::Mul), {left, typed_node(identity_of(AlgebraicNodeType::Pow), {right, literal(number(-1))})});
      }
    }
    return left;
  }
  Pattern parse_add() {
    Pattern left = parse_mul();
    if (failed) return left;
    while (peek() == '+' || peek() == '-') {
      const char op = text[pos++];
      Pattern right = parse_mul();
      if (failed) return right;
      if (op == '+') {
        left = typed_node(identity_of(AlgebraicNodeType::Add), {left, right});
      } else {
        left = typed_node(identity_of(AlgebraicNodeType::Add),
                          {left, typed_node(identity_of(AlgebraicNodeType::Mul), {literal(number(-1)), right})});
      }
    }
    return left;
  }
};

/* --- parser de templates (lado direito de `replace`) --------------------- */

struct TemplateParser : TextCursorParser {
  Expression parse_expr() { return parse_add(); }
  Expression parse_add() {
    Expression left = parse_mul();
    if (failed) return left;
    while (peek() == '+' || peek() == '-') {
      const char op = text[pos++];
      Expression right = parse_mul();
      if (failed) return right;
      left = op == '+' ? make_add({left, right}) : make_add({left, -right});
    }
    return left;
  }
  Expression parse_mul() {
    Expression left = parse_power();
    if (failed) return left;
    while (peek() == '*' || peek() == '/') {
      const char op = text[pos++];
      Expression right = parse_power();
      if (failed) return right;
      left = op == '*' ? make_mul({left, right}) : make_mul({left, make_pow(right, number(-1))});
    }
    return left;
  }
  Expression parse_power() {
    Expression base = parse_unary();
    if (failed) return base;
    if (peek() == '^') {
      ++pos;
      Expression exponent = parse_power(); /* direita */
      if (failed) return Expression();
      return make_pow(base, exponent);
    }
    return base;
  }
  Expression parse_unary() {
    if (peek() == '-') {
      ++pos;
      Expression inner = parse_unary();
      return failed ? Expression() : -inner;
    }
    return parse_primary();
  }
  Expression parse_primary() {
    const char c = peek();
    if (c == '(') {
      ++pos;
      Expression inner = parse_expr();
      if (!eat(')')) {
        failed = true;
        return Expression();
      }
      return inner;
    }
    if (c == '[') {
      ++pos;
      std::vector<Expression> items;
      if (!eat(']')) {
        for (;;) {
          items.push_back(parse_expr());
          if (failed) return Expression();
          if (eat(',')) continue;
          break;
        }
        if (!eat(']')) {
          failed = true;
          return Expression();
        }
      }
      return list(items);
    }
    // REVIEW(unhandled)[CONFIRMED]: template/subject '1.5e2' -> pattern_syntax_error, although the pattern parser accepts exponents; expected exponent handling here too.
    if (std::isdigit(static_cast<unsigned char>(c))) {
      const std::size_t start = pos;
      while (std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
      if (text[pos] == '.' && std::isdigit(static_cast<unsigned char>(text[pos + 1]))) {
        ++pos;
        while (std::isdigit(static_cast<unsigned char>(text[pos]))) ++pos;
      }
      bool ok = false;
      const Expression num = number_from_text(std::string(text + start, pos - start), &ok);
      if (!ok || num.is_null()) failed = true;
      return num;
    }
    if (is_alpha_c(c)) {
      const std::string ident = parse_ident();
      if (failed) return Expression();
      if (ident == "pi" || ident == "e" || ident == "I") return constant(ident);
      if (peek() == '(') {
        ++pos;
        std::vector<Expression> args;
        if (!eat(')')) {
          for (;;) {
            args.push_back(parse_expr());
            if (failed) return Expression();
            if (eat(',')) continue;
            break;
          }
          if (!eat(')')) {
            failed = true;
            return Expression();
          }
        }
        const FnKind kind = fn_kind_of(ident);
        return kind == FnKind::None ? custom_function(Identifier{ident}, args)
                                    : make_fn(kind, args);
      }
      /* `nome_` = placeholder de binding; `nome` = símbolo literal */
      if (!ident.empty() && ident.back() == '_') return symbol(ident);
      return symbol(ident);
    }
    failed = true;
    return Expression();
  }
};

/* Instancia um template: Symbol `nome_` vira a ligação `nome`. */
Expression instantiate_template(const Expression& templ, const MatchResult& m, bool* unbound) {
  if (templ.is_null()) return Expression();
  if (templ.type() == identity_of(AtomicNodeType::Symbol)) {
    const std::string text(templ.symbol_identity().text());
    if (!text.empty() && text.back() == '_') {
      const Identifier name{text.substr(0, text.size() - 1)};
      if (!m.has(name)) {
        *unbound = true;
        return Expression();
      }
      return m.bound(name).value_or(Expression());
    }
    return templ;
  }
  std::vector<Expression> rebuilt;
  for (const Expression& child : templ.args()) {
    const Expression inst = instantiate_template(child, m, unbound);
    if (*unbound) return Expression();
    rebuilt.push_back(inst);
  }
  if (rebuilt.empty()) return templ;
  /* custom_function ANTES de Fn: fn_kind() de custom é None (medido: p(x_)
   * virava <fn-sem-cabecalho> quando caía no make_fn(None, ...)). */
  if (is_custom_function(templ)) return custom_function(custom_function_name(templ), rebuilt);
    if (is_kind(templ.type(), AlgebraicNodeType::Add)) {
  return make_add(rebuilt);
  } else if (is_kind(templ.type(), AlgebraicNodeType::Mul)) {
  return make_mul(rebuilt);
  } else if (is_kind(templ.type(), AlgebraicNodeType::Pow)) {
  return make_pow(rebuilt[0], rebuilt[1]);
  } else if (is_kind(templ.type(), StructuralNodeType::List)) {
  return list(rebuilt);
  } else if (is_kind(templ.type(), FunctionalNodeType::Fn)) {
  return make_fn(templ.fn_kind(), rebuilt);
  } else {
   return templ;
  }

}

bool parse_pattern_text(const char* text, Pattern* out) {
  PatternParser parser{text, 0, false};
  *out = parser.parse_pattern();
  if (parser.failed || parser.peek() != '\0') return false;
  return true;
}

bool parse_template_text(const char* text, Expression* out) {
  TemplateParser parser{text, 0, false};
  *out = parser.parse_expr();
  if (parser.failed || parser.peek() != '\0') return false;
  return true;
}

void refuse_qualifier(const char* qualifier, sm_result* out) {
  copy_capped(qualifier, out->qualifier, sizeof(out->qualifier), NULL_BOOL());
}

sm_status publish_bool(bool value, sm_result* out) {
  out->n_entries = 1;
  out->exact = true;
  copy_capped(value ? "verdadeiro" : "falso", out->text, sizeof(out->text), NULL_BOOL());
  copy_capped("decidido", out->qualifier, sizeof(out->qualifier), NULL_BOOL());
  return SYM_OP_OK;
}

}  // namespace

sm_status op_matchq(const char* const* argv, int argc, sm_result* out) {
  Expression subject;
  Pattern pattern;
  if (argc != 2 || !parse_template_text(argv[0], &subject) ||
      !parse_pattern_text(argv[1], &pattern)) {
    refuse_qualifier("pattern_syntax_error", out);
    return SYM_OP_INVALID_ARG;
  }
  return publish_bool(match(subject, pattern), out);
}

sm_status op_match(const char* const* argv, int argc, sm_result* out) {
  Expression subject;
  Pattern pattern;
  bool too_big = false;
  if (argc != 2 || !parse_template_text(argv[0], &subject) ||
      !parse_pattern_text(argv[1], &pattern)) {
    refuse_qualifier("pattern_syntax_error", out);
    return SYM_OP_INVALID_ARG;
  }
  const MatchResult found = match_with_bindings(subject, pattern);
  if (!found.matched()) {
    refuse_qualifier("pattern_no_match", out);
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> rules;
  for (const auto& binding : found.bindings())
    rules.push_back(cond_equal(symbol(binding.first), binding.second));
  out->n_entries = 1;
  out->exact = true;
  return expr_to_text(list(rules), out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
}

sm_status op_cases(const char* const* argv, int argc, sm_result* out) {
  Expression subject;
  Pattern pattern;
  bool too_big = false;
  if (argc != 2 || !parse_template_text(argv[0], &subject) ||
      !parse_pattern_text(argv[1], &pattern)) {
    refuse_qualifier("pattern_syntax_error", out);
    return SYM_OP_INVALID_ARG;
  }
  if (!is_list(subject)) {
    refuse_qualifier("cases_requires_list", out);
    return SYM_OP_INVALID_ARG;
  }
  std::vector<Expression> hits;
  for (const Expression& element : subject.args())
    if (match(element, pattern)) hits.push_back(element);
  out->n_entries = 1;
  out->exact = true;
  return expr_to_text(list(hits), out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
}

sm_status op_replace_pat(const char* const* argv, int argc, sm_result* out) {
  Expression subject, templ;
  Pattern pattern;
  bool too_big = false;
  if (argc != 3 || !parse_template_text(argv[0], &subject) ||
      !parse_pattern_text(argv[1], &pattern) || !parse_template_text(argv[2], &templ)) {
    refuse_qualifier("pattern_syntax_error", out);
    return SYM_OP_INVALID_ARG;
  }
  bool unbound = false;
  const RewriteRule rule{1, pattern,
                         [&templ, &unbound](const MatchResult& m) {
                           return instantiate_template(templ, m, &unbound);
                         }};
  const Expression rewritten = replace_all(subject, {rule});
  if (unbound) {
    refuse_qualifier("replace_template_unbound", out);
    return SYM_OP_INVALID_ARG;
  }
  out->n_entries = 1;
  out->exact = true;
  return expr_to_text(rewritten, out, &too_big) ? SYM_OP_OK : SYM_OP_RESOURCE_LIMIT;
}
