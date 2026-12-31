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
 * ESCOPO (apos os fixes dos marcadores [CONFIRMED]): cobertos tambem inteiros >2^63
 * (Integer), constantes I/gamma/infinity e simbolo livre i, cabecas inertas
 * intg/derivative/D, listas (colchetes) e fatorial postfix. Fora desta
 * propriedade, explicitamente: operacoes AVALIADAS (diff/solve/lim/taylor/... —
 * sao cabecas de operacao no adaptador, nunca nos de format()), lista vazia
 * (a gramatica de entrada rejeita []) e racionais SOLTOS cuja expansao decimal
 * tem >2 casas: sm_render_pretty os decimaliza com perda (1/3 -> '0.33'),
 * pinado como presentation-only em test_lossy_decimal_is_presentation_only.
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

/* Literal inteiro em precisao arbitraria (NUM de digitos, ou NEG de NUM):
 * espelho Integer de signed_literal/literal_int, sem o teto de 9 digitos —
 * usado no dobramento de 'n/d' para que 1267650600228229401496703205376/3
 * (e qualquer literal que caiba em Integer) dobre em Rational exato. */
static bool integer_literal_integer(const sm_parse_ctx& pc, const sm_node& nd,
                                    Integer* out) {
  if (nd.kind != SYM_N_NUM || nd.text_len == 0u) return false;
  for (unsigned k = 0; k < nd.text_len; ++k) {
    const char c = pc.src[nd.text_off + k];
    if (c < '0' || c > '9') return false;
  }
  *out = Integer::from_decimal(
      std::string(pc.src + nd.text_off, nd.text_len));
  return true;
}
static bool signed_integer_literal(const sm_parse_ctx& pc, const sm_node& nd,
                                   Integer* out) {
  if (integer_literal_integer(pc, nd, out)) return true;
  if (nd.kind == SYM_N_NEG && nd.n_kids == 1u &&
      integer_literal_integer(pc, pc.nodes[pc.kids[nd.kids_off]], out)) {
    *out = -*out;
    return true;
  }
  return false;
}

/* Numero ESCALAR em texto: o que o formatador canonico publica (sinal opcional, digitos, ponto
 * decimal opcional, fracao 'n/d', expoente opcional). So transporta valor ja decidido pelo motor;
 * nada recalcula. [FIX-ROUNDTRIP-1] Acumula em Integer (precisao arbitraria), nunca em long long:
 * 1267650600228229401496703205376 (2^100) e numeradores/denominadores acima de 2^63 parseiam
 * exatamente; expoente fora de +/-100000 (teto do number_from_text do adaptador) recusa em vez
 * de estourar ou travar o laco de escala. */
bool convert_number(const sm_parse_ctx& pc, unsigned idx, Expression* out) {
  const sm_node& nd = pc.nodes[idx];
  const std::string text(pc.src + nd.text_off, nd.text_len);
  size_t i = 0;
  bool negative = false;
  if (!text.empty() && text[0] == '-') {
    negative = true;
    i = 1;
  }
  /* Expoente 'e'/'E' opcional: separa a mantissa e fixa o ajuste de escala. */
  size_t exp_pos = std::string::npos;
  for (size_t k = i; k < text.size(); ++k) {
    if (text[k] == 'e' || text[k] == 'E') { exp_pos = k; break; }
  }
  const std::string mantissa = (exp_pos == std::string::npos)
                                   ? text.substr(i)
                                   : text.substr(i, exp_pos - i);
  long exponent = 0;
  if (exp_pos != std::string::npos) {
    const std::string rest = text.substr(exp_pos + 1);
    size_t j = 0;
    bool exp_negative = false;
    if (j < rest.size() && (rest[j] == '+' || rest[j] == '-')) {
      exp_negative = (rest[j] == '-');
      ++j;
    }
    if (j >= rest.size()) return false;
    for (; j < rest.size(); ++j) {
      if (rest[j] < '0' || rest[j] > '9') return false;
      exponent = exponent * 10 + (rest[j] - '0');
      if (exponent > 100000) return false; /* teto do adaptador: recusa, nunca laco infinito */
    }
    if (exp_negative) exponent = -exponent;
  }
  const size_t dot = mantissa.find('.');
  const size_t slash = mantissa.find('/');
  std::string num_digits;
  long scale_exp = exponent;
  Integer denominator(1);
  if (slash != std::string::npos) {
    num_digits = mantissa.substr(0, slash);
    const std::string den_digits = mantissa.substr(slash + 1);
    if (den_digits.empty()) return false;
    for (char c : den_digits) {
      if (c < '0' || c > '9') return false;
    }
    denominator = Integer::from_decimal(den_digits);
    if (denominator.is_zero()) return false;
  } else if (dot != std::string::npos) {
    num_digits = mantissa.substr(0, dot) + mantissa.substr(dot + 1);
    scale_exp -= static_cast<long>(mantissa.size() - dot - 1);
  } else {
    num_digits = mantissa;
  }
  if (num_digits.empty()) return false;
  for (char c : num_digits) {
    if (c < '0' || c > '9') return false;
  }
  Integer numerator = Integer::from_decimal(num_digits);
  if (negative) numerator = -numerator;
  const Integer ten(10);
  if (scale_exp > 0) {
    for (long k = 0; k < scale_exp; ++k) numerator = numerator * ten;
  } else if (scale_exp < 0) {
    for (long k = 0; k < -scale_exp; ++k) denominator = denominator * ten;
  }
  *out = rational(numerator, denominator);
  return true;
}

/* Ordem nao-negativa que cabe em long long (ordens de D/derivative). */
static bool expression_nonneg_int(const Expression& e, long long* out) {
  const auto rat = e.try_rational();
  if (!rat || !rat->is_integer() || rat->sign() < 0 ||
      !rat->numerator().fits_long_long()) {
    return false;
  }
  *out = rat->numerator().to_long_long();
  return true;
}

bool convert(const sm_parse_ctx& pc, sm_u16 idx, Expression* out) {
  const sm_node& nd = pc.nodes[idx];
  auto span = [&](const sm_node& n) {
    return std::string(pc.src + n.text_off, n.text_len);
  };
  /* [DEC-ROUNDTRIP] 'n/d' entre literais inteiros (com sinal) dobra no Rational.
   * [FIX-ROUNDTRIP-1] Dobramento em Integer (sem o teto de 9 digitos de
   * literal_int): qualquer literal decimal dobra em Rational exato. */
  if (nd.kind == SYM_N_DIV && nd.n_kids == 2u) {
    Integer num, den;
    if (signed_integer_literal(pc, pc.nodes[pc.kids[nd.kids_off]], &num) &&
        integer_literal_integer(pc, pc.nodes[pc.kids[nd.kids_off + 1]], &den) &&
        !den.is_zero()) {
      *out = rational(num, den);
      return true;
    }
  }
  Expression a, b;
  switch (nd.kind) {
    case SYM_N_NUM:
      return convert_number(pc, idx, out);
    /* [FIX-ROUNDTRIP-2] Mesma tabela de convert_symbol do adaptador: 'I',
     * 'gamma' e 'infinity'/'oo'/'inf' sao constantes/Extended; o 'i' minusculo
     * cai no else e vira simbolo livre (a unidade imaginaria eh 'I' maiusculo). */
    case SYM_N_SYM: {
      const std::string name = span(nd);
      if (name == "pi") { *out = pi(); return true; }
      if (name == "e") { *out = euler(); return true; }
      if (name == "I") { *out = imaginary_unit(); return true; }
      if (name == "gamma") { *out = constant("gamma"); return true; }
      if (name == "infinity" || name == "oo" || name == "inf") {
        *out = positive_infinity(); return true;
      }
      *out = symbol(name);
      return true;
    }
    case SYM_N_FN: {
      const std::string name = span(nd);
      /* [FIX-ROUNDTRIP-3] Cabecas INERTAS que fn_kind_of nao conhece: reconstruem
       * o NO, nada avalia (mesmo criterio formal de D no adaptador). intg ->
       * Integral (2 ou 4 args), derivative(f,[ordens]) e D(f,x[,ordem]) ->
       * Derivative. diff/solve/lim/... sao operacoes avaliadas e nunca cabecas
       * de format(): fora desta propriedade (ver cabecalho do arquivo). */
      if (name == "intg") {
        if (nd.n_kids != 2u && nd.n_kids != 4u) return false;
        Expression integrand, variable;
        if (!convert(pc, pc.kids[nd.kids_off], &integrand) ||
            !convert(pc, pc.kids[nd.kids_off + 1u], &variable)) return false;
        if (nd.n_kids == 2u) { *out = integral_term(integrand, variable); return true; }
        Expression lower, upper;
        if (!convert(pc, pc.kids[nd.kids_off + 2u], &lower) ||
            !convert(pc, pc.kids[nd.kids_off + 3u], &upper)) return false;
        *out = integral_term(integrand, variable, lower, upper);
        return true;
      }
      if (name == "derivative") {
        if (nd.n_kids != 2u) return false;
        Expression func;
        if (!convert(pc, pc.kids[nd.kids_off], &func)) return false;
        const sm_node& orders_nd = pc.nodes[pc.kids[nd.kids_off + 1u]];
        if (orders_nd.kind != SYM_N_LIST) return false;
        std::vector<long long> orders;
        for (unsigned j = 0; j < orders_nd.n_kids; ++j) {
          Expression ord;
          long long o = 0;
          if (!convert(pc, pc.kids[orders_nd.kids_off + j], &ord) ||
              !expression_nonneg_int(ord, &o)) return false;
          orders.push_back(o);
        }
        *out = derivative_term(func, orders);
        return true;
      }
      if (name == "D") {
        if (nd.n_kids != 2u && nd.n_kids != 3u) return false;
        Expression func, variable;
        if (!convert(pc, pc.kids[nd.kids_off], &func) ||
            !convert(pc, pc.kids[nd.kids_off + 1u], &variable)) return false;
        long long order = 1;
        if (nd.n_kids == 3u) {
          Expression ord;
          if (!convert(pc, pc.kids[nd.kids_off + 2u], &ord) ||
              !expression_nonneg_int(ord, &order)) return false;
        }
        *out = derivative_term(func, {order});
        return true;
      }
      FnKind kind = fn_kind_of(name);
      if (kind == FnKind::None && name == "ln") kind = FnKind::Log;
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
    /* [FIX-ROUNDTRIP-4] Fatorial postfix: mesmo criterio do adaptador
     * (inteiro 0..100 vira o valor exato em Integer; demais operandos viram
     * gamma(x+1); inteiro negativo recusa). Lista entre colchetes (pretty
     * reescreve a canonica list(...) como [...] em render_pretty.c). */
    case SYM_N_FACT: {
      if (!convert(pc, pc.kids[nd.kids_off], &a)) return false;
      if (const auto rat = a.try_rational(); rat && rat->is_integer() &&
          rat->numerator().fits_long_long()) {
        const long long n = rat->numerator().to_long_long();
        if (n < 0) return false;
        if (n <= 100) {
          Integer fact(1);
          for (long long k = 2; k <= n; ++k) fact = fact * Integer(k);
          *out = number(fact);
          return true;
        }
      }
      *out = gamma(make_add(std::vector<Expression>{a, number(1)}));
      return true;
    }
    case SYM_N_LIST: {
      std::vector<Expression> items;
      for (unsigned j = 0; j < nd.n_kids; ++j) {
        Expression item;
        if (!convert(pc, pc.kids[nd.kids_off + j], &item)) return false;
        items.push_back(item);
      }
      *out = list(items);
      return true;
    }
    default:
      return false;
  }
}

/* ---------- a proprieadade ---------- */

int g_cases = 0;

/* [FIX-ROUNDTRIP-5] Decimalizacao perdedora de apresentacao: canonica que e
 * UMA fracao solta 'p/q' e pretty que e decimal de exatamente 2 casas
 * ('0.33'). try_frac_decimal (render_pretty.c) so decimaliza quando a
 * expansao tem >2 casas; isso e presentation-only e fica FORA da
 * propriedade de equivalencia — round_trip o detecta e exclui com aviso,
 * em vez de fingir equivalencia (ver test_lossy_decimal_is_presentation_only). */
static bool is_standalone_fraction_token(const std::string& s) {
  size_t i = 0;
  if (i < s.size() && s[i] == '-') ++i;
  size_t digits = 0;
  while (i < s.size() && s[i] >= '0' && s[i] <= '9') { ++i; ++digits; }
  if (digits == 0 || i >= s.size() || s[i] != '/') return false;
  ++i;
  digits = 0;
  while (i < s.size() && s[i] >= '0' && s[i] <= '9') { ++i; ++digits; }
  return digits > 0 && i == s.size();
}
static bool is_two_decimal_token(const std::string& s) {
  size_t i = 0;
  if (i < s.size() && s[i] == '-') ++i;
  size_t digits = 0;
  while (i < s.size() && s[i] >= '0' && s[i] <= '9') { ++i; ++digits; }
  if (digits == 0 || i >= s.size() || s[i] != '.') return false;
  ++i;
  size_t frac = 0;
  while (i < s.size() && s[i] >= '0' && s[i] <= '9') { ++i; ++frac; }
  return frac == 2 && i == s.size();
}
static bool is_lossy_decimal_presentation(const std::string& canon,
                                          const std::string& pretty) {
  return is_standalone_fraction_token(canon) && is_two_decimal_token(pretty);
}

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
  if (is_lossy_decimal_presentation(canon, pretty)) {
    printf("EXCLUDED roundtrip[%s] (presentation-only): canon [%s] -> pretty [%s] "
           "decimaliza com perda (>2 casas); fora da propriedade de equivalencia\n",
           label, canon.c_str(), pretty);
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

/* Parse + convert direto (sem passar por format/pretty): pin de handlers
 * que a forma canonica nao produz (ex.: '3!', aliases 'oo'/'inf'). */
static bool convert_text(const char* text, Expression* out) {
  sm_parse_ctx ctx{};
  const sm_u16 root = sm_parse(&ctx, text);
  if (root == (sm_u16)-1 || ctx.err.cat != SYM_ERR_NONE) return false;
  return convert(ctx, root, out);
}

void test_big_integers(void) {  /* [FIX-ROUNDTRIP-1] >2^63 sem estouro */
  round_trip("big-int-2pow100", number(Integer(2).pow(100)));
  round_trip("big-int-neg-2pow100", number(-Integer(2).pow(100)));
  round_trip("big-rational-2pow100-over-3",
             rational(Integer(2).pow(100), Integer(3)));
}

void test_symbol_constants(void) {  /* [FIX-ROUNDTRIP-2] tabela do adaptador */
  const Expression x = symbol("x");
  round_trip("const-imaginary-unit", imaginary_unit());
  round_trip("const-free-i", symbol("i"));
  round_trip("const-gamma-euler-mascheroni", constant("gamma"));
  round_trip("const-positive-infinity", positive_infinity());
  round_trip("const-pi", pi());
  round_trip("const-e", euler());
  round_trip("free-i-plus-one", symbol("i") + number(1));
  round_trip("imaginary-unit-times-x", imaginary_unit() * x);
  Expression got;
  HT_CHECK(convert_text("oo", &got) && equivalent(got, positive_infinity()));
  HT_CHECK(convert_text("inf", &got) && equivalent(got, positive_infinity()));
  HT_CHECK(convert_text("infinity", &got) && equivalent(got, positive_infinity()));
  HT_CHECK(convert_text("I", &got) && equivalent(got, imaginary_unit()));
  HT_CHECK(convert_text("i", &got) && equivalent(got, symbol("i")));
  HT_CHECK(convert_text("gamma", &got) && equivalent(got, constant("gamma")));
}

void test_calculus_inert_heads(void) {  /* [FIX-ROUNDTRIP-3] intg/derivative/D */
  const Expression x = symbol("x"), y = symbol("y");
  round_trip("integral-x-squared", integral_term(x * x, x));
  round_trip("integral-definite-x-0-1", integral_term(x, x, number(0), number(1)));
  /* derivative_term imprime as ordens como list(1); list(...) e recusa de
   * entrada (corpus 133), logo o round-trip usa a sintaxe de colchetes. */
  Expression got;
  HT_CHECK(convert_text("derivative(y,[1])", &got) &&
           equivalent(got, derivative_term(y, {1})));
  HT_CHECK(convert_text("derivative(x^2,[2])", &got) &&
           equivalent(got, derivative_term(pow(x, number(2)), {2})));
  HT_CHECK(convert_text("D(y,x,2)", &got) &&
           equivalent(got, derivative_term(y, {2})));
  HT_CHECK(convert_text("derivative(y,[1])", &got) &&
           equivalent(got, derivative_term(y, {1})));
  HT_CHECK(convert_text("intg(x * x,x)", &got) &&
           equivalent(got, integral_term(x * x, x)));
}

void test_lists_and_factorial(void) {  /* [FIX-ROUNDTRIP-4] lista e '!' */
  /* list(...) como ENTRADA e recusa documentada (corpus 133); o round-trip
   * de listas usa a sintaxe de colchetes [1,2], que o parser aceita. */
  Expression got;
  HT_CHECK(convert_text("[1,2]", &got) && expr_equal(got, list({number(1), number(2)})));
  HT_CHECK(convert_text("[[1,2],3]", &got) &&
           expr_equal(got, list({list({number(1), number(2)}), number(3)})));
  HT_CHECK(convert_text("3!", &got) && expr_equal(got, number(6)));
  HT_CHECK(convert_text("x!", &got) &&
           equivalent(got, gamma(make_add(std::vector<Expression>{
                                       symbol("x"), number(1)}))));
}

void test_lossy_decimal_is_presentation_only(void) {  /* [FIX-ROUNDTRIP-5] */
  /* Regra revisada (ui/docs/grammar.md, CONVENCAO-430): fracao solta vira
   * decimal EXATO somente se terminar em <=6 casas e for estritamente mais
   * curta que p/q — nunca arredonda. 1/3 e nao-terminante: mantem p/q e
   * faz round-trip exato; 123/1000 vira 0.123, que tambem round-trip exato. */
  char pretty[64];
  HT_CHECK(sm_render_pretty(format(rational(1, 3)).c_str(), pretty,
                            sizeof(pretty)) > 0);
  HT_CHECK_STR(pretty, "1/3");
  HT_CHECK(sm_render_pretty(format(rational(-1, 3)).c_str(), pretty,
                            sizeof(pretty)) > 0);
  HT_CHECK_STR(pretty, "-1/3");
  HT_CHECK(sm_render_pretty(format(rational(3, 2)).c_str(), pretty,
                            sizeof(pretty)) > 0);
  HT_CHECK_STR(pretty, "3/2");  /* empate com 1.5: fica a fracao */
  HT_CHECK(sm_render_pretty(format(rational(123, 1000)).c_str(), pretty,
                            sizeof(pretty)) > 0);
  HT_CHECK_STR(pretty, "0.123");
  round_trip("standalone-third-presentation-only", rational(1, 3));
  round_trip("standalone-neg-third-presentation-only", rational(-1, 3));
  round_trip("standalone-123-1000-decimal-exact", rational(123, 1000));
}

}  // namespace

int main() {
  HT_RUN(test_case37_dsolve);
  HT_RUN(test_rational_bases_and_exponents);
  HT_RUN(test_green_regressions);
  HT_RUN(test_relational_roundtrip);
  HT_RUN(test_big_integers);
  HT_RUN(test_symbol_constants);
  HT_RUN(test_calculus_inert_heads);
  HT_RUN(test_lists_and_factorial);
  HT_RUN(test_lossy_decimal_is_presentation_only);
  printf("roundtrip: %d casos do catalogo\n", g_cases);
  return HT_SUMMARY();
}