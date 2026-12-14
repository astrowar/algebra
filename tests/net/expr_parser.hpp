// Parser mínimo de expressões matemáticas para os casos tabelados da rede de testes.
//
// Por que existir: os casos vivem em tests/net/net_corpus.hpp como TEXTO (mesma DSL dos probes de
// auditoria: "x^2+z-4", "-sqrt(4-z)", "1/3"). O runner C++ precisa converter esse texto em
// Expression sem depender de format()/parse do próprio produto (independência do motor).
//
// Gramática (subconjunto fechado e documentado em docs/tests/runner_schema.md):
//   expr  := term (('+'|'-') term)*
//   term  := factor (('*'|'/') factor)*
//   factor:= unary ('^' factor)?            // associativa à direita
//   unary := '-' unary | atom
//   atom  := número | símbolo | fn '(' expr (',' expr)* ')' | '(' expr ')' | '|' expr '|'
//   número:= dígitos ['/' dígitos]           // sempre RACIONAL exato; sem floats
//   fn    ∈ {sin cos tan exp log sqrt sinh cosh tanh arcsin arccos arctan abs floor sign pi}
// O MESMO subconjunto é aceito pelo verificador externo tools/audit/verify_net_cases.py
// (via sympy parse_expr + convert_xor), o que mantém a DSL única entre host e verificador.
#pragma once

#include "symmath/symmath.hpp"

#include <cctype>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace symmath::testing::net {

// Entrada malformada passa pelo MESMO ponto de decisão do produto (core/trap.hpp):
// com exceções vira domain_error capturável; sem exceções vira trap nomeado (abort).
[[noreturn]] inline void parse_error(const std::string& text, const std::string& reason) {
  symmath::reject("expr_parse: '" + text + "': " + reason);
}

class ExprParser {
 public:
  explicit ExprParser(std::string text) : text_(std::move(text)), pos_(0) {}

  Expression parse() {
    Expression result = parse_expr();
    skip_ws();
    if (pos_ != text_.size()) parse_error(text_, "texto não consumido por completo");
    return result;
  }

 private:
  std::string text_;
  std::size_t pos_;

  void skip_ws() {
    while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) ++pos_;
  }
  bool peek(char expected) {
    skip_ws();
    return pos_ < text_.size() && text_[pos_] == expected;
  }
  bool consume(char expected) {
    if (!peek(expected)) return false;
    ++pos_;
    return true;
  }
  char current() {
    skip_ws();
    if (pos_ >= text_.size()) parse_error(text_, "entrada truncada");
    return text_[pos_];
  }

  static bool is_ident_start(char c) {
    return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
  }
  static bool is_ident_char(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
  }

  Expression parse_expr() {
    Expression acc = parse_term();
    while (true) {
      if (consume('+')) { acc = acc + parse_term(); }
      else if (consume('-')) { acc = acc - parse_term(); }
      else break;
    }
    return acc;
  }

  Expression parse_term() {
    Expression acc = parse_factor();
    while (true) {
      if (consume('*')) { acc = acc * parse_factor(); }
      else if (consume('/')) {
        const Expression den = parse_factor();
        // Divisão por coeficiente literal 1 não deixa o fator "1" plantado: "1/x"
        // sai canonicamente como pow(x,-1), não mul(1, pow(x,-1)) — equivalent()
        // não normaliza multiplicação por 1 hoje (medição @HEAD, probe9).
        bool unit_numerator = false;
        if (acc.type() == NodeType::Rational) {
          const Rational rv = acc.rational_value();
          unit_numerator = rv.numerator().to_decimal() == "1" && rv.denominator().to_decimal() == "1";
        }
        acc = unit_numerator ? symmath::pow(den, number(-1)) : acc / den;
      }
      else break;
    }
    return acc;
  }

  Expression parse_factor() {
    // '-' liga ao poder COMPLETO (-x^2 = -(x^2), convenção matemática); expoentes
    // à direita aceitam sinal próprio (x^(1/-2), x^-3).
    return parse_unary();
  }

  Expression parse_unary() {
    skip_ws();
    // Sinal colado a LITERAL NUMÉRICO vira racional negativo exato (não mul(-1,n)):
    // o motor exige expoente/coeficiente canonicamente normalizado.
    if ((pos_ < text_.size() && (text_[pos_] == '-' || text_[pos_] == '+'))
        && pos_ + 1 < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_ + 1]))) {
      return parse_number();
    }
    if (pos_ < text_.size() && text_[pos_] == '-') { ++pos_; return -parse_pow_chain(parse_atom()); }
    if (pos_ < text_.size() && text_[pos_] == '+') { ++pos_; return parse_pow_chain(parse_atom()); }
    return parse_pow_chain(parse_atom());
  }

  Expression parse_pow_chain(Expression base) {
    if (peek('^')) {
      ++pos_;
      const Expression exponent = parse_exponent();   // associativa à direita
      return symmath::pow(base, exponent);
    }
    return base;
  }

  // Expoente: inteiro opcionalmente sinalizado (colado ao literal), cadeia à direita
  // (x^2^3 = x^(2^3)), ou expressão entre parênteses. NÃO gruda '/': x^2/2 = (x^2)/2.
  Expression parse_exponent() {
    skip_ws();
    long long sign = 1;
    if (pos_ < text_.size() && text_[pos_] == '-') { sign = -1; ++pos_; skip_ws(); }
    else if (pos_ < text_.size() && text_[pos_] == '+') { ++pos_; skip_ws(); }
    Expression magnitude;
    if (pos_ < text_.size() && text_[pos_] == '(') {
      ++pos_;
      magnitude = parse_expr();
      if (!consume(')')) parse_error(text_, "expoente entre parênteses não fechado");
    } else {
      const std::size_t start = pos_;
      while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) ++pos_;
      if (start == pos_) parse_error(text_, "expoente sem dígito nem parênteses");
      magnitude = symmath::number(sign * std::atoll(text_.substr(start, pos_ - start).c_str()));
      if (peek('^')) {   // cadeia à direita: x^2^3 = x^(2^3)
        ++pos_;
        magnitude = symmath::pow(magnitude, parse_exponent());
      }
    }
    return magnitude;
  }

  Expression parse_atom() {
    skip_ws();
    if (pos_ >= text_.size()) parse_error(text_, "entrada truncada");
    const char c = text_[pos_];
    if (c == '(') {
      ++pos_;
      Expression inner = parse_expr();
      if (!consume(')')) parse_error(text_, "parêntese não fechado");
      return inner;
    }
    if (c == '|') {   // valor absoluto: |expr|
      ++pos_;
      Expression inner = parse_expr();
      if (!consume('|')) parse_error(text_, "barra de |.| não fechada");
      return symmath::abs(inner);
    }
    if (std::isdigit(static_cast<unsigned char>(c))) return parse_number();
    if (is_ident_start(c)) return parse_identifier();
    parse_error(text_, std::string("caractere inesperado '") + c + "'");
  }

  Expression parse_number() {
    skip_ws();
    long long sign = 1;
    if (pos_ < text_.size() && text_[pos_] == '-') { sign = -1; ++pos_; }
    else if (pos_ < text_.size() && text_[pos_] == '+') { ++pos_; }
    std::size_t start = pos_;
    while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) ++pos_;
    if (start == pos_) parse_error(text_, "número sem dígitos");
    long long numerator = sign * std::atoll(text_.substr(start, pos_ - start).c_str());
    // racional "a/b" SÓ com dígito colado; "1/(x-1)" é divisão de expressão.
    const std::size_t slash = pos_;
    if (pos_ < text_.size() && text_[pos_] == '/'
        && pos_ + 1 < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_ + 1]))) {
      ++pos_;
      std::size_t dstart = pos_;
      while (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) ++pos_;
      long long denominator = std::atoll(text_.substr(dstart, pos_ - dstart).c_str());
      return symmath::rational(numerator, denominator);
    }
    pos_ = slash;   // rollback do '/': deixa o term-loop tratar como divisão
    return symmath::number(numerator);
  }

  Expression parse_identifier() {
    std::size_t start = pos_;
    while (pos_ < text_.size() && is_ident_char(text_[pos_])) ++pos_;
    const std::string name = text_.substr(start, pos_ - start);
    skip_ws();
    if (pos_ < text_.size() && text_[pos_] == '(') {
      ++pos_;
      std::vector<Expression> args;
      if (!peek(')')) {
        while (true) {
          args.push_back(parse_expr());
          if (consume(',')) continue;
          break;
        }
      }
      if (!consume(')')) parse_error(text_, "chamada de função não fechada");
      return build_function(name, args);
    }
    // Constantes fixas antes de symbol(): identidade tipada igual à API pública.
    if (name == "pi") return symmath::pi();
    if (name == "e") return symmath::euler();
    if (name == "posinf") return symmath::positive_infinity();
    if (name == "neginf") return symmath::negative_infinity();
    return symmath::symbol(name);
  }

  static Expression build_function(const std::string& name, const std::vector<Expression>& args) {
    auto one = [&](auto factory) {
      if (args.size() != 1) parse_error(name, "aridade incorreta");
      return factory(args[0]);
    };
    if (name == "pow" && args.size() == 2) return symmath::pow(args[0], args[1]);
    if (name == "sin") return one(symmath::sin);
    if (name == "cos") return one(symmath::cos);
    if (name == "tan") return one(symmath::tan);
    if (name == "exp") return one(symmath::exp);
    if (name == "log") return one(symmath::log);
    if (name == "sqrt") return one([](const Expression& e) { return symmath::sqrt(e); });
    if (name == "sinh") return one(symmath::sinh);
    if (name == "cosh") return one(symmath::cosh);
    if (name == "tanh") return one(symmath::tanh);
    if (name == "arcsin") return one(symmath::arcsin);
    if (name == "arccos") return one(symmath::arccos);
    if (name == "arctan") return one(symmath::arctan);
    if (name == "abs") return one(symmath::abs);
    parse_error(name, "função fora do subconjunto documentado da DSL");
  }
};

inline Expression parse_expression(std::string_view view) { return ExprParser(std::string(view)).parse(); }

// Serializador s-expression no MESMO esquema textual dos probes de auditoria
// (tools/audit/eq_probe.cpp / calc_probe.cpp): ["tag",arg,arg,...]. Consumido diretamente
// pelo verificador externo verify_net_cases.py — independente de format().
inline std::string net_fn_name(FnKind kind) {
  switch (kind) {
    case FnKind::Sin: return "sin"; case FnKind::Cos: return "cos"; case FnKind::Tan: return "tan";
    case FnKind::ArcSin: return "arcsin"; case FnKind::ArcCos: return "arccos";
    case FnKind::ArcTan: return "arctan"; case FnKind::Erf: return "erf";
    case FnKind::Floor: return "floor"; case FnKind::Sign: return "sign";
    case FnKind::Sinh: return "sinh"; case FnKind::Cosh: return "cosh";
    case FnKind::Tanh: return "tanh"; case FnKind::Exp: return "exp";
    case FnKind::Log: return "log"; case FnKind::Gamma: return "gamma";
    case FnKind::Abs: return "abs"; default: return "?";
  }
}

inline std::string ser(const Expression& e) {
  if (e.is_null()) return "null";
  auto qa = [&](const std::string& tag) {
    std::string out = "[\"" + tag + "\"";
    for (const Expression& arg : e.args()) out += "," + ser(arg);
    return out + "]";
  };
  switch (e.type()) {
    case NodeType::Rational: {
      const Rational r = e.rational_value();
      return "[\"rat\"," + r.numerator().to_decimal() + "," + r.denominator().to_decimal() + "]";
    }
    case NodeType::Symbol: return "[\"sym\",\"" + std::string(e.symbol_identity().text()) + "\"]";
    case NodeType::Constant:
      return "[\"const\",\"" + std::string(e.symbol_identity().text()) + "\"]";
    case NodeType::Add: return qa("add");
    case NodeType::Mul: return qa("mul");
    case NodeType::Pow: return qa("pow");
    case NodeType::Fn:
      return qa(is_custom_function(e) ? "cfn:" + std::string(custom_function_name(e).text())
                                      : net_fn_name(e.fn_kind()));
    case NodeType::Extended:
      return "[\"ext\",\"" + std::string(extended_kind_name(extended_kind_of(e))) + "\"]";
    default: return "[\"other\"]";
  }
}

}  // namespace symmath::testing::net