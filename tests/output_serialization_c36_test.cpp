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
#include "symmath/core/serialization.hpp"
#include "symmath/engine/status.hpp"

#include <limits>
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
  // REVIEW(contract)[LIKELY]: 2147483647 is INT_MAX, not LONG_MAX (which is 9223372036854775807 on LP64); expected the label corrected or a true LONG_MAX value pinned.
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
// PROFILE POLICY (docs/size_ledger.md §13) — UNIFIED IN EVERY PROFILE: decimal-digit publication belongs
// to the frontend, and the library removed its libc float-formatting fallback entirely. Every magnitude
// beyond the reach of truthful integer arithmetic therefore answers through the honest absence channel
// already implemented in the library: format(approximate(Numeric{...})) publishes the named label
// "<numeric-fora-de-range>" (measured by an independent probe, M1). The pins that used to demand true
// digits above that reach are RE-PINNED to this behaviour (owner decision, breaking change accepted);
// pins inside the reach keep their byte-exact digits. Inviolable criterion: no channel may publish a
// false zero, so the original SHC-186 collapse ('~0.000000') stays dead — asserted explicitly below.
namespace {
constexpr const char* const kNumericRangeAbsenceLabel = "<numeric-fora-de-range>";
}  // namespace

void test_c36_numeric_magnitudes_pos_guard() {
  struct Case { double value; const char* published; const char* label; };
  // Inside the integer-arithmetic reach: byte-exact true digits, identical in every profile (measured).
  const std::vector<Case> inside_reach{
      {3.141592653589793, "~3.141593", "N02"},            {1e12, "~1000000000000.000000", "N04"},
      {1.8e13, "~18000000000000.000000", "N05"}};
  for (const Case& c : inside_reach)
    check(format(approximate(Numeric{c.value})) == c.published,
          std::string(c.label) + ": Numeric emite dígitos decimais verdadeiros sob o marcador '~'"
          " (TRIPWIRE: '~0.000000' de volta = colapso SHC-186 ressuscitado)");
  // Beyond the reach: the library refuses to invent digits and publishes the named absence label
  // (RE-PINNED from the former per-profile split; owner decision recorded in docs/size_ledger.md §13).
  // REVIEW(unhandled)[LIKELY]: the reach boundary is only bracketed by 1.8e13 (digits) and 1.9e13 (absence label); expected a pin at/near the exact threshold, otherwise a shifted boundary passes.
  const std::vector<Case> beyond_reach{
      {1.9e13, kNumericRangeAbsenceLabel, "N06"}, {1e17, kNumericRangeAbsenceLabel, "N08"},
      {1e18, kNumericRangeAbsenceLabel, "N09"},   {9.99e17, kNumericRangeAbsenceLabel, "N10"},
      {-1e15, kNumericRangeAbsenceLabel, "N11"},  {1e19, kNumericRangeAbsenceLabel, "N12"}};
  for (const Case& c : beyond_reach) {
    const std::string published = format(approximate(Numeric{c.value}));
    check(published == kNumericRangeAbsenceLabel,
          std::string(c.label) + ": magnitude fora do alcance da aritmética inteira publica o rótulo"
          " de AUSÊNCIA nomeada (política de perfil unificada: dígitos pertencem ao frontend)");
    check(published != "~0.000000",
          std::string(c.label) + ": EXPLICIT tripwire — nenhum valor falso tipo '~0.000000' é publicado"
          " (colapso SHC-186 permanece morto)");
  }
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
  // EB-03: o literal double 18446744072999.999488 arredonda para 18446744073000
  // (ulp 0.001953125 neste expoente); a aritmética inteira imprime o valor
  // VERDADEIRO do double, não o texto do literal.
  check(Numeric{18446744072999.999488}.to_string(6) == "18446744073000.000000",
        "BND1: caminho exato perto do teto imprime o double verdadeiro");
  // Above the exact ceiling the library has no truthful digits to publish in ANY profile: both faces
  // report the honest absence (empty string on Numeric::to_string, named label on the dump face).
  check(Numeric{18446744074000.0}.to_string(6).empty(),
        "BND2: acima do teto exato o canal devolve string vazia (ausência honesta), nunca dígitos "
        "fabricados — política de perfil unificada (docs/size_ledger.md §13)");
  const Expression folded = n_evaluate(make_fn(FnKind::Exp, {number(35)}));
  check(folded.type() == identity_of(NumericNodeType::Approximate) &&
            format(folded) == kNumericRangeAbsenceLabel,
        "E2E1: n_evaluate(exp(35)) está além do alcance — o dump publica o rótulo de AUSÊNCIA nomeada; "
        "nenhuma magnitude falsa é publicada neste caminho");
  check(format(folded) != "~0.000000",
        "E2E1: EXPLICIT tripwire — colapso silencioso-a-zero (SHC-186) permanece morto");
}

// Grupo c36_internal_channel_parity (PAR1–PAR4, CONTRACT).
// Por quê: UMA fonte única de regra numérica, quatro canais de emissão — paridade byte-a-byte.
void test_c36_internal_channel_parity() {
  const Expression e = make_add({X(), make_mul({number(2), Y()})});
  check(format(e) == "add(x,mul(2,y))",
        "PAR1: format(Expression) — dump prefixado byte-estável (fonte única format.cpp)");
  const Integer big = Integer::from_decimal("1208925819614629174706176");
  check(big.to_decimal() == "1208925819614629174706176",
        "PAR2: to_decimal de Integer (fonte única integer.cpp)");
  const Expression rational_node = rational(3, 2);
  check(format(rational_node) == "3/2",
        "PAR3: format de Rational == dump do nó (fonte única rational_value.cpp)");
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
  // D1000: a construção de uma árvore com 1000 wraps é trap (reject_overflow),
  // não observável — a recusa de profundidade é exercida pelo canal de erro
  // deserialize_report sobre TEXTO aninhado 1000 vezes (sem construir a árvore):
  // deve recusar DepthBudget/BudgetExhausted, nunca publicar valor parcial.
  std::string deep_text = "numeric.rational r:1/1 ()";
  for (int i = 0; i < 1000; ++i)
    deep_text = "algebraic.add (" + deep_text + " numeric.rational r:1/1 ())";
  const auto deep = deserialize_report(deep_text);
  check(deep.refused() && !deep.value.has_value() &&
            deep.refusal == DeserializationRefusal::DepthBudget &&
            deep.failure == FailureKind::BudgetExhausted,
        "D1000: aninhamento 1000 recusado por DepthBudget/BudgetExhausted no canal de erro");
  // Flanking: aninhamento 99 (mesma forma textual) é aceito sob o teto auditado.
  std::string shallow_text = "numeric.rational r:1/1 ()";
  for (int i = 0; i < 99; ++i)
    shallow_text = "algebraic.add (" + shallow_text + " numeric.rational r:1/1 ())";
  check(deserialize_report(shallow_text).accepted(),
        "D100: aninhamento 99 aceito no canal de erro (flanking do teto)");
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
  check_dump_exact(complex_number(number(0), number(4)), "0+4I",
                   "X03: zero real mantém o zero líder na notação complexa");
  check_dump_exact(complex_number(number(-3), number(4)), "-3+4I",
                   "X05: parte real negativa com imaginária positiva");
  check_dump_exact(complex_number(number(3), rational(-3, 4)), "3-3/4I",
                   "X07: imaginária fracionária negativa preserva denominador (família CPL-07)");
  const Integer big30 = Integer::from_decimal("41152263004115226300411522630");
  check_dump_exact(complex_number(number(0), rational(big30, Integer::from_decimal("1"))),
                   "0+41152263004115226300411522630I",
                   "X11: bignum 30 dígitos sai verbatim em Complex (sem truncamento)");
}

// Grupo c36_safe_names_constants (S01/S05/C01/C02, CONTRACT controles).
// Por quê: emissão grammar-safe de nomes nus permanece estável; a constante mantém identidade
// through emissão (nenhum valor fabricado). Imunes à decisão de escaping B-10/D17 — controles
// positivos válidos.
// Grupo c36_escaped_names (L-CORE-DEC/B-10, CONTRACT). Por quê: a decisão adotada
// 2026-12-27 (Decisoes.md §9) fixa que só nomes grammar-safe saem nus em format();
// qualquer outro texto é citado/escapado. Grammar-safe = token do REPL
// ([A-Za-z_][A-Za-z0-9_]*), com exceção do sufixo GERADO base#contador (C#1, x#0).
// Formas citadas são apresentação do dump (DEC-50), não linguagem reparseável.
void test_c36_escaped_names() {
  check(format(symbol("x")) == "x" && format(symbol("_x1")) == "_x1" &&
            format(symbol("theta2")) == "theta2",
        "ESC1: nomes grammar-safe saem verbatim (inalterados pela decisão)");
  check(format(symbol(Identifier{"C#1", Identifier::Origin::Generated})) == "C#1" &&
            format(symbol(Identifier{"x#0", Identifier::Origin::Generated})) == "x#0",
        "ESC2: sufixo gerado base#contador sai verbatim (exceção D18 documentada)");
  check_dump_exact(symbol("x y"), "\"x y\"",
                   "ESC3: espaço torna o nome não-seguro: citado, nunca cru");
  check_dump_exact(symbol("2x"), "\"2x\"",
                   "ESC4: dígito inicial é não-seguro (gramática exige letra/_ primeiro)");
  check_dump_exact(symbol("x-y"), "\"x-y\"",
                   "ESC5: hífen é não-seguro: citado (não confundível com subtração)");
  check_dump_exact(symbol("a\"b"), "\"a\\\"b\"",
                   "ESC6: aspas internas escapam como \\\"");
  check_dump_exact(symbol("a\\b"), "\"a\\\\b\"",
                   "ESC7: barra invertida escapa como \\\"");
  check_dump_exact(symbol("a\nb"), "\"a\\nb\"",
                   "ESC8: controle LF escapa como \\n (texto de uma linha, sem quebra real)");
  check_dump_exact(symbol(std::string("a") + static_cast<char>(1) + "b"), "\"a\\x01b\"",
                   "ESC9: byte de controle vira \\xNN em hex minúsculo");
  check_dump_exact(symbol(""), "\"\"",
                   "ESC10: nome vazio não sai como texto invisível: citado vazio");
  check_dump_exact(custom_function(Identifier{"f g"}, {symbol("x")}), "\"f g\"(x)",
                   "ESC11: cabeça de função de usuário não-segura também é citada");
  check_dump_exact(constant("my const"), "\"my const\"",
                   "ESC12: Constant não-segura segue a mesma regra de Symbol");
}

void test_c36_safe_names_constants() {
  check(symbol("x").type() == identity_of(AtomicNodeType::Symbol) && format(symbol("x")) == "x",
        "S01: símbolo simples emite seu nome verbatim");
  check(symbol("sin").type() == identity_of(AtomicNodeType::Symbol) && format(symbol("sin")) == "sin",
        "S05: nome de catálogo nus mantido como Symbol emite consistentemente (não vira Fn)");
  check(constant("pi").type() == identity_of(AtomicNodeType::Constant) && format(constant("pi")) == "pi",
        "C01: constante pi emite seu nome de identidade; nenhum valor numérico é fabricado");
  check(constant("I").type() == identity_of(AtomicNodeType::Constant) && format(constant("I")) == "I",
        "C02: constante I emite seu nome de identidade (distinção de tipo legível na API)");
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
  scenario("c36_escaped_names", test_c36_escaped_names);
  return report("output-serialization c36 valido");
}

SYM_MATH_REGISTER("output_serialization_c36", "core", symmath_suite_output_serialization_c36)