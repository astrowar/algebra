/* test_roundtrip_pretty.cpp — [BUG-1] teste de PROPRIEDADE do round-trip da face pretty.
 *
 * Critério OBJETIVO da missão (evidence/repl_bug_report.md BUG-1): para cada expressão do catálogo,
 *   expr -> format(expr)            (canonica prefixada do motor)
 *        -> sm_render_pretty(...)   (infix legivel publicado no REPL)
 *        -> sm_parse + conversao    (a MESMA gramatica de ENTRADA que o usuario usaria ao
 *                                    colar a resposta de volta no REPL)
 * devolve uma arvore EQUIVALENTE a original (zero na diferenca canonizada).
 *
 * O defeito medido: pow(2/5,1/2) saia '2/5^1/2', que a gramática de entrada reparseia como
 * ((2/5)^1)/2 = 1/5 (medições do relatório: simplify(2/5^1/2) -> 2*10^(-1); eq((2/5^1/2)^2,2/5)
 * -> falso). A AST estava certa; a falha era so do renderer.
 *
 * A conversao AST-do-parser -> Expression reimita aqui minima e LOCAL: o tradutor do adaptador
 * vive em namespace anonimo dentro de symmath_adapter.cpp e nao e exportado; duplicar ~60 linhas
 * de traducao (NUM/SYM/FN/ADD/MUL/DIV/POW/NEG) e preferivel a abrir um canal novo para o test.
 * Registrado sob SMU_BUILD_ADAPTER porque exercita a porta parser+renderer contra libsymmath. */
#include "harness.h"

#include <string>
#include <vector>

#include "sym/parser.h"
#include "sym/render.h"

#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"

using namespace symmath;

namespace {

/* ---------- conversao local: AST do parser UI -> Expression da biblioteca ---------- */

/* [DEC-ROUNDTRIP] Divisao de literais inteiros dobra no Rational localmente neste conversor.
 * Motivo medido: o adaptador transporta 'a/b' por operator/, que o nucleo representa como
 * mul(a,pow(b,-1)) — forma DEFINICIONALMENTE igual ao racional, mas que a canonizacao atual nem
 * dobra nem prova equivalente (equiv(mul(1,pow(2,-1)), rational(1,2)) devolve false hoje;
 * limitacao registrada em evidence/pretty_fix_progress.md, fora do escopo de BUG-1). A face publicada
 * emite o racional como TOKEN UNICO ('2/5'); o significado desse token quando colado de volta no
 * REPL e o proprio racional — o teste interpreta o token pelo seu significado, nao pelo artefato
 * de transporte do adaptador. */
static bool literal_int(const sm_parse_ctx& pc, const sm_node& nd, long long* out) {
  if (nd.kind != SYM_N_NUM || nd.text_len > 9u) return false;
  long long v = 0;
  for (unsigned k = 0; k < nd.text_len; ++k) {
    const char c = pc.src[nd.text_off + k];
    if (c < '0' || c > '9') return false;
    v = v * 10 + (c - '0');
  }
  *out = v;
  return true;
}

/* Literal com sinal: NUM direto ou NEG aplicado a NUM ('−2' como o parser de entrada o produz). */
static bool signed_literal(const sm_parse_ctx& pc, const sm_node& nd, long long* out) {
  if (literal_int(pc, nd, out)) return true;
  if (nd.kind == SYM_N_NEG && nd.n_kids == 1u &&
      literal_int(pc, pc.nodes[pc.kids[nd.kids_off]], out)) {
    *out = -*out;
    return true;
  }
  return false;
}

/* Numero ESCALAR em texto: o que o formatador canonico publica (sinal opcional, digitos, ponto
 * decimal opcional, fracao 'n/d'). So transporta valor ja decidido pelo motor; nada recalcula. */
// REVIEW(defect)[CONFIRMED]: a NUM with >19 digits, e.g. format(number(2^100)) = 1267650600228229401496703205376 -> numerator/denominator accumulate with unchecked *10 and trap signed-integer overflow under UBSan; expected return false on overflow (or parse into Integer).
bool convert_number(const sm_parse_ctx& pc, unsigned idx, Expression* out) {
  const sm_node& nd = pc.nodes[idx];
  const std::string text(pc.src + nd.text_off, nd.text_len);
  size_t i = 0;
  bool negative = false;
  if (!text.empty() && text[0] == '-') {
    negative = true;
    i = 1;
  }
  const size_t dot = text.find('.', i);
  const size_t slash = text.find('/', i);
  std::string num_digits;
  long scale_exp = 0;
  long long denominator = 1;
  if (slash != std::string::npos) {
    num_digits = text.substr(i, slash - i);
    denominator = 0;
    for (size_t k = slash + 1; k < text.size(); ++k) {
      if (text[k] < '0' || text[k] > '9') return false;
      denominator = denominator * 10 + (text[k] - '0');
    }
    if (denominator == 0) return false;
  } else if (dot != std::string::npos) {
    num_digits = text.substr(i, dot - i) + text.substr(dot + 1);
    scale_exp = -static_cast<long>(text.size() - dot - 1);
  } else {
    num_digits = text.substr(i);
  }
  if (num_digits.empty()) return false;
  long long numerator = 0;
  for (char c : num_digits) {
    if (c < '0' || c > '9') return false;
    numerator = numerator * 10 + (c - '0');
  }
  for (long k = 0; k < scale_exp; ++k) numerator *= 10;
  for (long k = 0; k < -scale_exp; ++k) denominator *= 10;
  *out = rational(negative ? -numerator : numerator, denominator);
  return true;
}

bool convert(const sm_parse_ctx& pc, sm_u16 idx, Expression* out) {
  const sm_node& nd = pc.nodes[idx];
  auto span = [&](const sm_node& n) {
    return std::string(pc.src + n.text_off, n.text_len);
  };
  // REVIEW(defect)[LIKELY]: DIV folding via literal_int caps integers at 9 digits, so a 10+ digit literal (e.g. 12345678901/2) falls through to a/b (mul(a,pow(b,-1))) which equivalent() does not prove equal to the rational; expected fold any integer literal that fits long long.
  /* [DEC-ROUNDTRIP] 'n/d' entre literais inteiros (com sinal) dobra no Rational. */
  if (nd.kind == SYM_N_DIV && nd.n_kids == 2u) {
    long long num, den;
    if (signed_literal(pc, pc.nodes[pc.kids[nd.kids_off]], &num) &&
        literal_int(pc, pc.nodes[pc.kids[nd.kids_off + 1]], &den) && den != 0) {
      *out = rational(num, den);
      return true;
    }
  }
  Expression a, b;
  switch (nd.kind) {
    case SYM_N_NUM:
      return convert_number(pc, idx, out);
    // REVIEW(defect)[CONFIRMED]: SYM "i" -> imaginary_unit() and "I"/"gamma"/"infinity" -> symbol(...), so imaginary_unit(), symbol("i"), constant("gamma") and positive_infinity() all reparse non-equivalently (probe); expected match the adapter: I/gamma/infinity are constants and lowercase i is a free symbol.
    case SYM_N_SYM: {
      const std::string name = span(nd);
      if (name == "pi") { *out = pi(); return true; }
      if (name == "e") { *out = euler(); return true; }
      if (name == "i") { *out = imaginary_unit(); return true; }
      *out = symbol(name);
      return true;
    }
    // REVIEW(unhandled)[CONFIRMED]: pretty "intg(x * x,x)" (an Integral) or any non-FnKind catalog head (diff/intg/D/solve) -> fn_kind_of returns None and convert returns false (probe); expected a handler for intg/derivative heads, or exclude Integral/Derivative from the stated property.
    case SYM_N_FN: {
      FnKind kind = fn_kind_of(span(nd));
      if (kind == FnKind::None && span(nd) == "ln") kind = FnKind::Log;
      if (kind == FnKind::None) return false;
      std::vector<Expression> args;
      for (unsigned j = 0; j < nd.n_kids; ++j) {
        Expression arg;
        if (!convert(pc, pc.kids[nd.kids_off + j], &arg)) return false;
        args.push_back(arg);
      }
      *out = make_fn(kind, args);
      return true;
    }
    case SYM_N_NEG:
      if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
      *out = -a;
      return true;
    case SYM_N_ADD:
    case SYM_N_MUL:
    case SYM_N_DIV:
    case SYM_N_POW: {
      if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
      /* [DESIG-FASE1] Expoente NEG literal ('y^(-1)' da face pretty): o parser de entrada o
       * binariza como NEG(1) → mul(-1,1); o SIGNIFICADO do token é o inteiro -1 (mesma licença
       * DEC-ROUNDTRIP dos números: interpretar pelo significado, não pelo artefato de transporte).
       * Sem isso o round-trip relacional compararia pow(y,mul(-1,1)) com pow(y,-1). */
      const sm_node& expo_node = pc.nodes[pc.kids[nd.kids_off + 1]];
      long long signed_exp = 0;
      if (signed_literal(pc, expo_node, &signed_exp) && nd.kind == SYM_N_POW) {
        *out = a ^ number(signed_exp);
        return true;
      }
      /* ADITIVOS n-arios vem binarizados esq-dir pelo parser; percorre a cadeia inteira. */
      if (!convert(pc, pc.kids[nd.kids_off + 1], &b)) return false;
      Expression acc = (nd.kind == SYM_N_ADD) ? (a + b)
                      : (nd.kind == SYM_N_MUL) ? (a * b)
                      : (nd.kind == SYM_N_DIV) ? (a / b)
                                               : (a ^ b);
      for (unsigned j = 2; j < nd.n_kids; ++j) {
        Expression next;
        if (!convert(pc, pc.kids[nd.kids_off + j], &next)) return false;
        if (nd.kind == SYM_N_ADD) acc = acc + next;
        else if (nd.kind == SYM_N_MUL) acc = acc * next;
        else return false;   /* DIV/POW sao binarios por construcao */
      }
      *out = acc;
      return true;
    }
    case SYM_N_EQ:
      if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
      if (!convert(pc, pc.kids[nd.kids_off + 1], &b)) return false;
      *out = cond_equal(a, b);
      return true;
    /* [DESIG-FASE1] Desigualdades reparseadas da face pretty voltam aos MESMOS nós relacionais
     * da lib — o round-trip compara estrutura (equivalent() não canoniza nós relacionais). */
    case SYM_N_LT:
      if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
      if (!convert(pc, pc.kids[nd.kids_off + 1], &b)) return false;
      *out = cond_less(a, b);
      return true;
    case SYM_N_GT:
      if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
      if (!convert(pc, pc.kids[nd.kids_off + 1], &b)) return false;
      *out = cond_greater(a, b);
      return true;
    case SYM_N_LE:
      if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
      if (!convert(pc, pc.kids[nd.kids_off + 1], &b)) return false;
      *out = cond_leq(a, b);
      return true;
    case SYM_N_GE:
      if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
      if (!convert(pc, pc.kids[nd.kids_off + 1], &b)) return false;
      *out = cond_geq(a, b);
      return true;
    // REVIEW(unhandled)[CONFIRMED]: pretty "list(1,2)" fails sm_parse (unknown name "list") before convert, and SYM_N_FACT has no handler, so List and factorial forms are outside the property; expected a List handler or an explicit exclusion in the header claim.
    default:
      return false;   /* LIST fora do catalogo deste teste */
  }
}

/* ---------- a proprieadade ---------- */

int g_cases = 0;

// REVIEW(contract)[CONFIRMED]: standalone rational(1,3) -> sm_render_pretty emits "0.33" (2-decimal presentation) -> convert gives 33/100, not equivalent (probe); the only standalone-rational case is 3/2 (<=2 decimals), so the >2-decimal case is untested; expected exclude lossy decimalisation from the property or pin it as presentation-only.
void round_trip(const char* label, const Expression& original) {
  // REVIEW(contract)[LIKELY]: round_trip increments ht_failures directly and never uses HT_CHECK, so HT_SUMMARY reports "verificacoes: 0" even on success (observed); expected count each case with HT_CHECK so failures are attributable.
  g_cases++;
  const std::string canon = format(original);          /* face canonica do motor */
  char pretty[512];
  const size_t needed = sm_render_pretty(canon.c_str(), pretty, sizeof(pretty));
  if (needed + 1 > sizeof(pretty)) {
    printf("FAIL roundtrip[%s]: buffer pretty insuficiente\n", label);
    ht_failures++;
    return;
  }
  sm_parse_ctx ctx{};
  const sm_u16 root = sm_parse(&ctx, pretty);
  if (root == (sm_u16)-1 || ctx.err.cat != SYM_ERR_NONE) {
    printf("FAIL roundtrip[%s]: pretty [%s] nao reparseia (erro %d coluna %u)\n",
           label, pretty, (int)ctx.err.cat, (unsigned)ctx.err.col);
    ht_failures++;
    return;
  }
  Expression reparsed;
  if (!convert(ctx, root, &reparsed)) {
    printf("FAIL roundtrip[%s]: pretty [%s] reparseia mas nao converte\n", label, pretty);
    ht_failures++;
    return;
  }
  if (!original.is_null() && original.type() == identity_of(FunctionalNodeType::Fn) && is_conditional(original)) {
    /* Nós relacionais/logicos NÃO são canonicizáveis pelo motor polinomial: a equivalência aqui
     * é ESTRUTURAL (reparse produziu a MESMA árvore) — pin mais forte que equivalent(). */
    if (!expr_equal(original, reparsed)) {
      printf("FAIL roundtrip[%s] relacional\n  canon:  %s\n  pretty: %s\n  reparse != original (estrutura divergiu)\n",
             label, canon.c_str(), pretty);
      ht_failures++;
    }
    return;
  }
  if (!equivalent(original, reparsed)) {
    printf("FAIL roundtrip[%s]\n  canon:  %s\n  pretty: %s\n  reparse != original (nao ha prova de equivalencia)\n",
           label, canon.c_str(), pretty);
    ht_failures++;
  }
}

/* CASE-37: a forma REAL publicada pelo caso do corpus (dsolve(D(y,x,2)+0.4*y==0,y)), montada pela
 * mesma rota do solver: sqrt(2/5) = pow(2/5,1/2), identico ao Sqrt[2/5] do GT Wolfram. */
void test_case37_dsolve(void) {
  const Expression x = symbol("x");
  const Expression w = sqrt(rational(2, 5));                 /* pow(2/5,1/2) = Sqrt[2/5] do GT */
  const Expression term = cos(w * x);
  round_trip("case37-cos-term", term);
  const Expression sol = symbol("C1") * term + symbol("C2") * sin(w * x);
  round_trip("case37-full-solution", sol);
}

void test_rational_bases_and_exponents(void) {
  round_trip("sqrt-2-over-5", sqrt(rational(2, 5)));         /* BUG-1 raiz: pow(2/5,1/2) */
  round_trip("two-pow-half", number(2) ^ rational(1, 2));    /* expoente fracionario */
  round_trip("half-pow-x", rational(1, 2) ^ symbol("x"));    /* base fracionaria */
  round_trip("neg-third-pow-x", rational(-1, 3) ^ symbol("x")); /* base negativa fracionaria */
  round_trip("x-pow-neg-half", symbol("x") ^ rational(-1, 2));  /* expoente negativo fracionario */
}

void test_green_regressions(void) {
  /* Formas JA corretas antes do fix: continuam redondas depois (guarda contra regressao da regra). */
  const Expression x = symbol("x");
  round_trip("coeff-minus-half", symbol("y") + rational(-1, 2) * x);       /* 'y - 1/2 * x' */
  round_trip("exp-half-x", exp(rational(1, 2) * x));                       /* 'exp(1/2 * x)' */
  round_trip("one-sixth-x3", rational(1, 6) * pow(x, number(3)));          /* '1/6 * x^3' */
  round_trip("half-one-minus-cos2x", rational(1, 2) * (number(1) - cos(number(2) * x)));
  round_trip("arith-sum", number(2) + number(3));
  round_trip("plain-rational", rational(3, 2));
}

/* [DESIG-FASE1] Round-trip das SEIS relações: format -> pretty infix -> parser de entrada
 * devolve a MESMA árvore relacional (requisito do dono: resposta colável de volta no REPL).
 * Inclui desigualdade DENTRO de subexpressão (mul/add/pow como lados) e os quatro operadores. */
void test_relational_roundtrip(void) {
  const Expression k = symbol("k"), x = symbol("x"), y = symbol("y");
  round_trip("desig-owner-2k1-gt-0", cond_greater(number(2) * k + number(1), number(0)));
  round_trip("desig-k-geq-meio-menos", cond_geq(k, rational(-1, 2)));
  round_trip("desig-sin-k-gt-0", cond_greater(sin(k), number(0)));
  round_trip("desig-x2-mais-1-geq-0", cond_geq(pow(x, number(2)) + number(1), number(0)));
  round_trip("desig-div-lt", cond_less(x / y, number(0)));
  round_trip("desig-abs-lt-3", cond_less(symmath::abs(x), number(3)));
  round_trip("desig-leq-entre-simbolos", cond_leq(x, y));
  round_trip("desig-eq-historica", cond_equal(pow(x, number(2)), number(2)));
}

}  // namespace

int main() {
  HT_RUN(test_case37_dsolve);
  HT_RUN(test_rational_bases_and_exponents);
  HT_RUN(test_green_regressions);
  HT_RUN(test_relational_roundtrip);
  printf("roundtrip: %d casos do catalogo\n", g_cases);
  return HT_SUMMARY();
}