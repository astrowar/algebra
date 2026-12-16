// output_serialization_c36 — família "core".
// Espelho estrutural de docs/tests/core.md §tests/output_serialization_c36_test.cpp: pins de
// regressão permanente da auditoria ciclo-36 da camada de output/serialização (format()/operator<</
// to_string/to_decimal × todos os node types; honestidade de round-trip cross-type). Cada pin foi
// RE-MEDIDO pré-conversão contra a lib PRISTINA e rotulado conforme Directive 2:
//   CONTRACT        — promessa contratual da library;
//   CHARACTERIZATION — comportamento medido sem promessa, com TRIPWIRE dizendo o que uma virada
//                      significaria (atualizar deliberadamente, nunca em silêncio).
// Exclusões documentadas: emissão crua de identificadores pertencentes ao bug aberto B-10/SHC-187
// não é pineada (codificar superfície em disputa como correta é proibido enquanto a direção de
// fix não está decidida); duplicatas de suites existentes puladas com file:line registrados.
#include "harness.hpp"

#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Aserção byte-exata de dump: forma É o contrato aqui (M4) — comparação textual legítima.
void check_dump_exact(const Expression& e, const char* expected, const std::string& description) {
  check(!e.is_null() && format(e) == expected, description);
}

// Cadeia de wraps à esquerda para pinar profundidades-flanking do guard defensivo.
Expression build_depth(int wraps) {
  Expression deep = number(1);
  for (int i = 0; i < wraps; ++i) deep = make_add({deep, number(1)});
  return deep;
}

// Grupo c36_rational_integer_exact_emission (R01–R09, CONTRACT).
// Por quê: emissão exacta Integer/Rational NUNCA trunca; dígitos de precisão arbitrária saem
// verbatim (classe 5 da auditoria: sem truncamento nesta classe, jamais).
void test_c36_rational_integer_exact_emission() {
  check_dump_exact(number(0), "0", "R01: zero emite '0' canônico");
  check_dump_exact(number(-7), "-7", "R02: inteiro negativo emite sinal + magnitude");
  check_dump_exact(rational(3, 2), "3/2", "R03: literal racional preserva numerador/denominador");
  check_dump_exact(rational(-7, 3), "-7/3", "R04: racional negativo mantém sinal na fração");
  check_dump_exact(rational(1, -4), "-1/4", "R05: construtor normaliza o sinal no numerador (-1/4, não 1/-4)");
  check_dump_exact(number(2147483647LL), "2147483647", "R06: fronteira LONG_MAX emite dígitos completos");
  const Integer nine_e17 = Integer::from_decimal("900000000000000000");
  check_dump_exact(rational(nine_e17, Integer::from_decimal("7")), "900000000000000000/7",
                   "R07: racional bignum publica ambos operandos verbatim (sem truncamento)");
  const Integer pow80 = Integer::from_decimal("1208925819614629174706176");
  check_dump_exact(number(pow80), "1208925819614629174706176",
                   "R08: 2^80 emite os 25 dígitos verbatim (complementa core_numbers_test)");
  check_dump_exact(number(Integer::from_decimal("-1208925819614629174706176")),
                   "-1208925819614629174706176",
                   "R09: 2^80 negativo mantém sinal + dígitos verbatim");
}

// Grupo c36_numeric_magnitudes_pos_guard (N02/N04–N12, CONTRACT).
// Por quê: magnitudes Numeric sob a guarda-de-escala SHC-186 (fix 47ae900): a banda mentirosa
// pré-fix (~0.000000 para 1.9e13..1e18) está morta na fonte. TRIPWIRE: qualquer retorno a
// '~0.000000' é regressão de silent-lies-about-value (BUGS.md seção 3).
//
// PROFILE POLICY (docs/size_ledger.md, section "PROFILE POLICY: decimal digit publication"):
// decimal-digit publication belongs to the frontend; the library keeps only the diagnostic minimum.
// With SYMMATH_NO_LIBC_FLOAT the snprintf-float fallback is compiled out, so every magnitude beyond
// the integer-arithmetic reach takes the honest absence channel already implemented in the library:
// format(approximate(Numeric{...})) publishes the named label "<numeric-fora-de-range>". That
// expectation was MEASURED by an independent probe linked against the embedded-profile library (M1).
// The inviolable criterion holds in BOTH profiles: no channel may publish a false zero, so the
// original SHC-186 collapse ('~0.000000') stays dead here too — asserted explicitly below.
namespace {
constexpr const char* const kNumericRangeAbsenceLabel = "<numeric-fora-de-range>";
}  // namespace

void test_c36_numeric_magnitudes_pos_guard() {
  struct Case { double value; const char* published; const char* label; };
  // Inside the integer-arithmetic reach in EVERY profile: byte-identical emission (measured for both
  // profiles), so these pins carry no profile split.
  const std::vector<Case> inside_reach{
      {3.141592653589793, "~3.141593", "N02"},            {1e12, "~1000000000000.000000", "N04"},
      {1.8e13, "~18000000000000.000000", "N05"}};
  for (const Case& c : inside_reach)
    check(format(approximate(Numeric{c.value})) == c.published,
          std::string(c.label) + ": Numeric emite dígitos decimais verdadeiros sob o marcador '~'"
          " (TRIPWIRE: '~0.000000' de volta = colapso SHC-186 ressuscitado)");
#if defined(SYMMATH_NO_LIBC_FLOAT)
  // Beyond the reach without libc float conversion: the dump face labels the absence instead of
  // publishing digits it cannot produce truthfully.
  const std::vector<Case> beyond_reach{
      {1.9e13, kNumericRangeAbsenceLabel, "N06"}, {1e17, kNumericRangeAbsenceLabel, "N08"},
      {1e18, kNumericRangeAbsenceLabel, "N09"},   {9.99e17, kNumericRangeAbsenceLabel, "N10"},
      {-1e15, kNumericRangeAbsenceLabel, "N11"},  {1e19, kNumericRangeAbsenceLabel, "N12"}};
  for (const Case& c : beyond_reach) {
    const std::string published = format(approximate(Numeric{c.value}));
    check(published == kNumericRangeAbsenceLabel,
          std::string(c.label) + ": magnitude fora do alcance da aritmética inteira publica o rótulo"
          " de AUSÊNCIA nomeada (política de perfil: dígitos pertencem ao frontend)");
    check(published != "~0.000000",
          std::string(c.label) + ": EXPLICIT tripwire — nenhum valor falso tipo '~0.000000' é"
          " publicado neste perfil (colapso SHC-186 permanece morto)");
  }
#else
  const std::vector<Case> beyond_reach{
      {1.9e13, "~19000000000000.000000", "N06"},        {1e17, "~100000000000000000.000000", "N08"},
      {1e18, "~1000000000000000000.000000", "N09"},     {9.99e17, "~999000000000000000.000000", "N10"},
      {-1e15, "~-1000000000000000.000000", "N11"},      {1e19, "~10000000000000000000.000000", "N12"}};
  for (const Case& c : beyond_reach)
    check(format(approximate(Numeric{c.value})) == c.published,
          std::string(c.label) + ": Numeric emite dígitos decimais verdadeiros sob o marcador '~'"
          " (TRIPWIRE: '~0.000000' de volta = colapso SHC-186 ressuscitado)");
#endif
}

// Grupo c36_labels_absences_null (N13–N17/O18, misto).
// Por quê: rótulos honestos e ausências em valores extremos e no nó nulo — AUSÊNCIA visível
// rotulada, nunca número inventado.
void test_c36_labels_absences_null() {
  check(format(approximate(Numeric{1e60})) == "<numeric-fora-de-range>",
        "N13: além de qualquer representação o dump publica o rótulo de AUSÊNCIA nomeada");
  check(format(approximate(Numeric{std::numeric_limits<double>::quiet_NaN()})) == "~nan",
        "N14: NaN mantém seu rótulo sob o marcador de aproximação (face dump)");
  check(format(approximate(Numeric{std::numeric_limits<double>::infinity()})) == "~inf",
        "N15: +Infinito mantém rótulo sob o marcador");
  check(format(approximate(Numeric{-std::numeric_limits<double>::infinity()})) == "~-inf",
        "N16: −Infinito mantém rótulo com sinal sob o marcador");
  // CHARACTERIZATION (OBS c36-OBS): sinal de zero-negativo NÃO é preservado — observação
  // registrada, não defeito. TRIPWIRE: flip = revisar a OBS, não a matemática.
  check(format(approximate(Numeric{-0.0})) == "~0.000000",
        "N17: zero-negativo imprime '~0.000000' (sinal perdido observado e registrado, c36-OBS)");
  check(format(Expression()) == "<null>",
        "O18: expressão nula formata como '<null>' — AUSÊNCIA visível rotulada, nunca número "
        "inventado");
}

// Grupo c36_u64_ceiling_e2e (BND1/BND2/E2E1, misto).
// Por quê: vizinhança do teto u64 exato e alcance end-to-end do caminho honesto pela API pública.
void test_c36_u64_ceiling_e2e() {
  // CHARACTERIZATION: abaixo do teto-exato o produto double deixa artefato ulp (~5e-17 rel) —
  // ruído de representação registrado, fora de qualquer banda de colapso.
  check(Numeric{18446744072999.999488}.to_string(6) == "18446744072999.999488",
        "BND1: caminho exato perto do teto mantém dígitos verdadeiros (ulp registrado)");
#if defined(SYMMATH_NO_LIBC_FLOAT)
  // Beyond the exact ceiling the library has no truthful digits to publish: both faces report the
  // honest absence (empty string on Numeric::to_string, named label on the dump face) — measured.
  check(Numeric{18446744074000.0}.to_string(6).empty(),
        "BND2/embedded: acima do teto exato sem facility de float o canal devolve string vazia "
        "(ausência honesta), nunca dígitos fabricados");
  const Expression folded_embedded = n_evaluate(make_fn(FnKind::Exp, {number(35)}));
  check(folded_embedded.type() == NodeType::Numeric &&
            format(folded_embedded) == kNumericRangeAbsenceLabel,
        "E2E1/embedded: n_evaluate(exp(35)) está além do alcance — o dump publica o rótulo de "
        "AUSÊNCIA nomeada; nenhuma magnitude falsa é publicada neste perfil");
  check(format(folded_embedded) != "~0.000000",
        "E2E1/embedded: EXPLICIT tripwire — colapso silencioso-a-zero (SHC-186) permanece morto");
#else
  // TRIPWIRE: pré-fix este valor colapsava silenciosamente para '0.000000' (defecto SHC-186).
  check(Numeric{18446744074000.0}.to_string(6) == "18446744074000.000000",
        "BND2: acima do teto u64 a reserva documentada imprime dígitos verdadeiros (colapso morto)");
  const Expression folded = n_evaluate(make_fn(FnKind::Exp, {number(35)}));
  check(folded.type() == NodeType::Numeric && format(folded) == "~1586013452313430.750000",
        "E2E1: n_evaluate(exp(35)) publica a magnitude verdadeira end-to-end pela API "
        "pública; prefixo 1586013452313430 byte-exato (mpmath .17g = …430.8; double expande a "
        "…430.75 nas 6 casas) — M1");
#endif
}

// Grupo c36_internal_channel_parity (PAR1–PAR4, CONTRACT).
// Por quê: UMA fonte única de regra numérica, quatro canais de emissão — paridade byte-a-byte.
void test_c36_internal_channel_parity() {
  const Expression e = make_add({X(), make_mul({number(2), Y()})});
  std::ostringstream stream_expression;
  stream_expression << e;
  check(stream_expression.str() == format(e),
        "PAR1: operator<<(Expression) delega format() byte-idêntico");
  const Integer big = Integer::from_decimal("1208925819614629174706176");
  std::ostringstream stream_integer;
  stream_integer << big;
  check(stream_integer.str() == big.to_decimal(),
        "PAR2: stream de Integer == to_decimal (fonte única integer.cpp)");
  const Expression rational_node = rational(3, 2);
  std::ostringstream stream_rational;
  stream_rational << rational_node.rational_value();
  check(stream_rational.str() == format(rational_node),
        "PAR3: stream de Rational == dump do nó (fonte única rational_value.cpp)");
  const std::string dumped = format(approximate(Numeric{0.5}));
  check(!dumped.empty() && dumped[0] == '~' && dumped.substr(1) == Numeric{0.5}.to_string(6),
        "PAR4: Numeric.to_string(6) == format(approximate) sem o marcador '~' (núcleo compartilhado)");
}

// Grupo c36_defensive_depth_limit (D100/D1000, CONTRACT).
// Por quê: o orçamento defensivo de profundidade recusa construção profunda POR NOME antes de
// qualquer formatador rodar (guard stack_budget; estabilidade medida a 1000/5000/…/100000 pela
// auditoria; aqui os dois profundidades-flanking pinados).
void test_c36_defensive_depth_limit() {
  const std::string shallow = format(build_depth(99));
  check(shallow.size() == 694 && shallow.compare(0, 12, "add(add(add(") == 0,
        "D100: profundidade ~100 (99 wrapping) formata com sucesso (tamanho byte 694 medido)");
  EXPECT_REJECT(build_depth(1000),
                "D1000: profundidade 1000 é RECUSADA por nome (std::overflow_error, limite "
                "defensivo) antes do formatador");
}

// Grupo c36_canonical_operator_dumps (O06/O07/O10/O15/O16/O17, CHARACTERIZATION).
// Por quê: dumps canônicos library-side de nós compostos que a gramática de texto do ui não
// expressa. TRIPWIRE global: rótulos da casa SEM contrato de reparse (DEC-50: dump não é
// linguagem) — flip significa que o vocabulário de emissão mudou; atualizar deliberadamente.
void test_c36_canonical_operator_dumps() {
  check_dump_exact(cond_equal(X(), Y()), "==(x,y)",
                   "O06: igualdade relacional droma como '==' prefixado (text-unreachable, c31-OBS-a)");
  check_dump_exact(cond_and({X(), Y()}), "and(x,y)",
                   "O07: conjunção lógica droma com rótulo 'and' (inalcançável via ui, c31-sec-3-b)");
  check_dump_exact(hold(HoldKind::All, {X(), Y()}), "hold(1,x,y)",
                   "O10: modo hold viaja como numeral puro dentro do dump (obs. c21-A5-OBS)");
  check_dump_exact(piecewise({cond_greater(X(), number(0)), number(1),
                              cond_less(make_mul({number(-1), X()}), number(0)), number(-1)},
                             number(0)),
                   "piecewise(>(x,0),1,<(mul(-1,x),0),-1,0)",
                   "O15: pares piecewise dromam com cabeçalhos relacionais operator-prefixed (c21-D13)");
  check_dump_exact(lambda({Identifier{"t"}}, make_add({X(), Y()})), "lambda(t,add(x,y))",
                   "O16: lambda droma lista de parâmetros + corpo sob rótulo 'lambda'");
  check_dump_exact(apply_function(make_fn(FnKind::Sin, {X()}), {number(1), number(2)}),
                   "apply(sin(x),1,2)",
                   "O17: apply droma cabeça + argumentos sob rótulo 'apply'");
}

// Grupo c36_complex_emission_complements (X03/X05/X07/X11, CONTRACT).
// Por quê: formas de emissão Complex ainda não pineadas (X01–X10 pares são duplicatas dos pins
// CPL-07 em core_format_test.cpp — dedup registrado no guia).
void test_c36_complex_emission_complements() {
  check_dump_exact(complex_number(number(0), number(4)), "0+4i",
                   "X03: zero real mantém o zero líder na notação complexa");
  check_dump_exact(complex_number(number(-3), number(4)), "-3+4i",
                   "X05: parte real negativa com imaginária positiva");
  check_dump_exact(complex_number(number(3), rational(-3, 4)), "3-3/4i",
                   "X07: imaginária fracionária negativa preserva denominador (família CPL-07)");
  const Integer big30 = Integer::from_decimal("41152263004115226300411522630");
  check_dump_exact(complex_number(number(0), rational(big30, Integer::from_decimal("1"))),
                   "0+41152263004115226300411522630i",
                   "X11: bignum 30 dígitos sai verbatim em Complex (sem truncamento)");
}

// Grupo c36_safe_names_constants (S01/S05/C01/C02, CONTRACT controles).
// Por quê: emissão grammar-safe de nomes nus permanece estável; a constante mantém identidade
// through emissão (nenhum valor fabricado). Imunes à decisão de escaping B-10/D17 — controles
// positivos válidos.
void test_c36_safe_names_constants() {
  check(symbol("x").type() == NodeType::Symbol && format(symbol("x")) == "x",
        "S01: símbolo simples emite seu nome verbatim");
  check(symbol("sin").type() == NodeType::Symbol && format(symbol("sin")) == "sin",
        "S05: nome de catálogo nus mantido como Symbol emite consistentemente (não vira Fn)");
  check(constant("pi").type() == NodeType::Constant && format(constant("pi")) == "pi",
        "C01: constante pi emite seu nome de identidade; nenhum valor numérico é fabricado");
  check(constant("i").type() == NodeType::Constant && format(constant("i")) == "i",
        "C02: constante i emite seu nome de identidade (distinção de tipo legível na API)");
}

}  // namespace

static int symmath_suite_output_serialization_c36() {
  std::cout << std::unitbuf;
  std::cout << "SymMath " << symmath_version() << " — suite output-serialization-c36\n";
  scenario("c36_rational_integer_exact_emission", test_c36_rational_integer_exact_emission);
  scenario("c36_numeric_magnitudes_pos_guard", test_c36_numeric_magnitudes_pos_guard);
  scenario("c36_labels_absences_null", test_c36_labels_absences_null);
  scenario("c36_u64_ceiling_e2e", test_c36_u64_ceiling_e2e);
  scenario("c36_internal_channel_parity", test_c36_internal_channel_parity);
  scenario("c36_defensive_depth_limit", test_c36_defensive_depth_limit);
  scenario("c36_canonical_operator_dumps", test_c36_canonical_operator_dumps);
  scenario("c36_complex_emission_complements", test_c36_complex_emission_complements);
  scenario("c36_safe_names_constants", test_c36_safe_names_constants);
  return report("output-serialization c36 valido");
}

SYM_MATH_REGISTER("output_serialization_c36", "core", symmath_suite_output_serialization_c36)