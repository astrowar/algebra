// core_numbers — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_numbers_test.cpp: Integer arbitrário,
// Rational normalizado e Numeric aproximado. A torre inteira é EXATA até a fronteira opt-in
// de double (D7/D29) — inteiros/racionais comparam por igualdade estrutural SEM epsilon; toda
// tolerância numérica vem dos constexpr nomeados de tests/harness.hpp (M2). Regras:
// tests/CONVENTIONS.md.
#include "harness.hpp"

#include "symmath/core/numeric_core.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

using namespace symmath;
using namespace symmath::testing;

namespace {

// M2: tolerância MAIS estrita que tol_decimal exige constexpr nomeado + justificativa. Aqui o
// valor é ARGUMENTO da API (approximately_equal): pinamos que epsilon mínimo recusa a comparação.
constexpr double tol_recusada_apertada = 1e-20;   // abaixo do ulp de 0.1+0.2 vs 0.3 → deve recusar

// Aritmética inteira: −2^63 ainda cabe em long long; referências pequenas conferem à mão (M1).
void test_integer_aritmetica() {
  const Integer big{-9223372036854775807LL - 1};          // -2^63
  check(big.fits_long_long(), "-2^63 ainda cabe em long long");
  check((Integer{3} * Integer{4}) == Integer{12}, "multiplicação pequena exata");
  check(Integer{2}.pow(10) == Integer{1024}, "2^10 = 1024 confere com a referência");
  check(gcd(Integer{12}, Integer{18}) == Integer{6}, "MDC bate com aritmética local");
  check(gcd(Integer{0}, Integer{0}) == Integer{0}, "gcd(0,0)=0 declarado no contrato");
  check(Integer{-7}.abs() == Integer{7} && Integer{7}.sign() == 1, "abs/sign coerentes");
}

// Divisão: divmod trunc-zero; divisor zero e conversão estourada são RECUSAS por nome (A2/M3).
void test_integer_divisao() {
  const IntegerDivision result = Integer{17}.divmod(Integer{5});
  check(result.quotient == Integer{3} && result.remainder == Integer{2}, "divmod(17,5) → q=3, r=2");
  EXPECT_REJECT(Integer{1}.divmod(Integer{0}), "divisor zero é entrada inválida na fábrica");
  EXPECT_REJECT((Integer{9223372036854775807LL} * Integer{9223372036854775807LL}).to_long_long(),
                "conversão estourada LANÇA em vez de truncar");
  check(Integer::from_decimal("1208925819614629174706176").bit_length() > 64,
        "magnitude além de 64 bits (2^80) é representável");
}

// Ordem exata ALÉM da precisão de double; hash determinístico é contrato de mapa.
void test_integer_ordem() {
  const Integer minimum{-9223372036854775807LL - 1};
  check(minimum < Integer{9223372036854775807LL}, "ordem exata além da precisão de double (−2^63 < 2^63−1)");
  check(Integer{0}.is_zero() && !Integer{-1}.is_zero(), "zero reconhecível sem sinal falso");
  check((-Integer{5}) == Integer{-5}, "inversão de sinal é involutiva nos casos simples");
  check(hash_integer(Integer{42}) == hash_integer(Integer{42}), "hash determinístico (contrato de mapa)");
}

// Rational: gcd na construção (ponto único de normalização); ordem por multiplicação cruzada
// EXATA — frações vizinhas de 2^63±1 distinguíveis onde double colapsaria ambas em 1.0.
void test_racional_normalizacao() {
  const Rational half{2, 4};
  check(half.numerator() == Integer{1} && half.denominator() == Integer{2},
        "fração normalizada na construção (gcd aplicado)");
  check(Rational{1, 2} < Rational{2, 3}, "ordem por multiplicação cruzada EXATA");
  const Rational near_a{9223372036854775807LL, 9223372036854775807LL - 1};
  const Rational near_b{9223372036854775807LL - 1, 9223372036854775807LL};
  check(near_a > near_b, "frações próximas (2^63±1) distinguíveis — double colapsaria ambas em 1.0");
  check(Rational{}.is_zero() && Rational{3}.is_integer(), "zero padrão e teste de integralidade");
  check(igcd(Integer{12}, Integer{18}) == Integer{6}, "igcd disponível na borda de racionais");
}

// Numeric: honestidade binária mantida (0.1+0.2 ≠ 0.3); comparação exige tolerância EXPLÍCITA.
void test_numeric_aproximado() {
  const Numeric sum = Numeric{0.1} + Numeric{0.2};
  check(sum.value() != Numeric{0.3}.value(), "soma binária NÃO iguala 0.3 — honestidade mantida");
  check(sum.approximately_equal(Numeric{0.3}), "comparação exige tolerância explícita e funciona");
  check(!sum.approximately_equal(Numeric{0.3}, tol_recusada_apertada),
        "tolerância apertada recusa comparação frouxa");
  check(Numeric{}.is_zero() && !Numeric{std::numeric_limits<double>::infinity()}.is_finite(),
        "zero padrão e finitude são consultas do próprio tipo");
  check(Numeric{1.0 / 3.0}.to_string(4) == "0.3333", "to_string com precisão declarada");
}

// Ponte número→AST: literais exatos entram como Rational; payload recuperável por acessor.
void test_ponte_com_ast() {
  check_dump(number(3), "3", "inteiro como literal na árvore");
  check_dump(rational(1, 2), "1/2", "fração literal preservada na impressão");
  const Expression huge = number(Integer::from_decimal("1208925819614629174706176"));
  check(huge.type() == identity_of(NumericNodeType::Rational), "literal arbitrário entra como Rational exato");
  check(!format(huge).empty(), "formatação lida com magnitude fora de long long");
  check(estimate_footprint(huge) > estimate_footprint(number(7)),
        "literais grandes cobram o excedente no orçamento de memória");
  const Expression tree_number = rational(9223372036854775807LL, 3);
  check(tree_number.rational_value().denominator() == Integer{3},
        "payload racional recuperável sem pattern matching manual");
}

// [NUMERIC-CORE/F1] Facade da especificação do dono (docs/numeric_architecture_adaptation.md):
// domínios NATIVOS (long long/double — SEM BigInt nesta camada) + promoção explícita. Cada pin
// abaixo é uma linha da tabela de promoção da spec §10 ou uma arbitragem registrada.
void test_numeric_core_facade() {
  // kind segue o VALOR normalizado, não a fábrica: rational(4,2) chega como Integer.
  check(NumericValue::integer(5).kind() == NumericKind::Integer,
        "[F1] integer(5) → domain Integer");
  check(NumericValue::rational(Rational(4, 2)).kind() == NumericKind::Integer,
        "[F1] rational(4,2) normaliza para Integer");
  check(NumericValue::rational(Rational(1, 3)).kind() == NumericKind::Rational,
        "[F1] rational(1,3) → domain Rational");
  check(NumericValue::machine(1.5).kind() == NumericKind::MachineReal,
        "[F1] machine(1.5) → domain MachineReal");

  // Tabela §10: exato+exato PERMANECE exato (pin literal da spec). Todas as operações
  // devolvem optional (audit P0 #1/#2): exato+exato NUNCA é nullopt.
  const auto third_plus_third_opt =
      numeric_add(NumericValue::rational(Rational(1, 3)), NumericValue::rational(Rational(1, 3)));
  check(third_plus_third_opt.has_value() && third_plus_third_opt->kind() == NumericKind::Rational &&
            *third_plus_third_opt->to_rational() == Rational(2, 3),
        "[F1] 1/3 + 1/3 = 2/3 EXATO — sem conversão para float");
  const auto int_sum_opt = numeric_add(NumericValue::integer(2), NumericValue::integer(3));
  check(int_sum_opt.has_value() && int_sum_opt->kind() == NumericKind::Integer &&
            *int_sum_opt->to_rational() == Rational(5),
        "[F1] Integer + Integer → Integer");
  const auto sub_opt = numeric_sub(NumericValue::integer(5), NumericValue::integer(2));
  check(sub_opt.has_value() && *sub_opt->to_rational() == Rational(3), "[F1] 5 - 2 = 3 EXATO");
  const auto mul_opt = numeric_mul(NumericValue::integer(4), NumericValue::integer(3));
  check(mul_opt.has_value() && *mul_opt->to_rational() == Rational(12), "[F1] 4 * 3 = 12 EXATO");
  const auto neg_opt = numeric_neg(NumericValue::integer(7));
  check(neg_opt.has_value() && *neg_opt->to_rational() == Rational(-7), "[F1] -7 inverte sinal");

  // Arbitragem do dono: Rational + MachineReal → MachineReal (com kind que rotula o resultado).
  const auto mixed_opt =
      numeric_add(NumericValue::rational(Rational(1, 3)), NumericValue::machine(0.5));
  check(mixed_opt.has_value() && mixed_opt->kind() == NumericKind::MachineReal &&
            mixed_opt->is_machine(),
        "[F1] Rational + MachineReal → MachineReal (promoção autorizada pelo dono)");
  check(mixed_opt.has_value() && !mixed_opt->to_rational().has_value(),
        "[F1] volta approx→exact NÃO existe: to_rational() em MachineReal é ausência nomeada");

  // Divisão por zero é AUSÊNCIA nomeada — nunca inf/NaN disfarcado de número (§6 da spec).
  check(!numeric_div(NumericValue::integer(1), NumericValue::integer(0)).has_value(),
        "[F1] divisão por zero devolve ausência, não inf");
  check(!numeric_div(NumericValue::integer(1), NumericValue::machine(0.0)).has_value(),
        "[F1] divisão por zero aproximado também é ausência");
  const auto quotient = numeric_div(NumericValue::integer(1), NumericValue::integer(3));
  check(quotient.has_value() && quotient->kind() == NumericKind::Rational &&
            *quotient->to_rational() == Rational(1, 3),
        "[F1] 1 / 3 permanece Rational exato");

  // [AUDIT-P0-#1] numeric_div com operando ESQUERDO MachineReal: o guard anterior olhava só
  // `right` e dereferenciava nullopt via *left.to_rational() (UB — observado como
  // std::domain_error espúrio de Rational no probe RED). Agora promove nos dois sentidos.
  const auto machine_quotient = numeric_div(NumericValue::machine(1.5), NumericValue::integer(2));
  check(machine_quotient.has_value() && machine_quotient->is_machine() &&
            *machine_quotient->to_double() == 0.75,
        "[AUDIT-P0-#1] machine(1.5) / integer(2) = 0.75 MachineReal (sem UB)");
  check(!numeric_div(NumericValue::machine(1.5), NumericValue::integer(0)).has_value(),
        "[AUDIT-P0-#1] machine / zero exato é ausência, não inf");
  const auto exact_by_machine = numeric_div(NumericValue::integer(1), NumericValue::machine(4.0));
  check(exact_by_machine.has_value() && *exact_by_machine->to_double() == 0.25,
        "[AUDIT-P0-#1] integer(1) / machine(4.0) = 0.25 MachineReal");
  const auto neg_machine = numeric_neg(NumericValue::machine(2.5));
  check(neg_machine.has_value() && *neg_machine->to_double() == -2.5,
        "[AUDIT-P0-#1] numeric_neg(machine(2.5)) = -2.5");

  // [AUDIT-P0-#2] Promoção mista fora do alcance de double: AUSÊNCIA (nullopt), nunca zero
  // exato silencioso. Probe RED: add(machine(1.0), huge) devolvia NumericValue{} (kind
  // Integer, to_rational()=0). Operando exato com 401 dígitos: to_double() é nullopt.
  const NumericValue huge = NumericValue::rational(
      Rational(Integer::from_decimal(std::string(401, '1'))));
  check(!huge.to_double().has_value(),
        "[AUDIT-P0-#2] pré-condição: operando exato de 401 dígitos fora de double");
  check(!numeric_add(NumericValue::machine(1.0), huge).has_value(),
        "[AUDIT-P0-#2] machine + huge fora de double é ausência, não zero silencioso");
  check(!numeric_sub(huge, NumericValue::machine(1.0)).has_value(),
        "[AUDIT-P0-#2] huge - machine fora de double é ausência");
  check(!numeric_mul(NumericValue::machine(2.0), huge).has_value(),
        "[AUDIT-P0-#2] machine * huge fora de double é ausência");
  check(!numeric_div(NumericValue::machine(1.5), huge).has_value(),
        "[AUDIT-P0-#2] machine / huge fora de double é ausência, não zero silencioso");
  check(!numeric_div(huge, NumericValue::machine(2.0)).has_value(),
        "[AUDIT-P0-#2] huge / machine fora de double é ausência, não zero silencioso");

  // Borda facade↔API exata-grande: fora de long long é RECUSA NOMEADA, jamais truncamento.
  const Rational huge_rational(Integer::from_decimal("1208925819614629174706176"));
  const auto boundary = numeric_accepts(huge_rational);
  check(!boundary.accepted && boundary.refusal != nullptr,
        "[F1] racional com componentes fora de long long é recusado com motivo nomeado");

  // Conversão explícita p/ double funciona nos dois sentidos e preserva magnitude.
  const auto from_exact = NumericValue::rational(Rational(1, 4)).to_double();
  check(from_exact.has_value() && *from_exact == 0.25,
        "[F1] to_double() converterá mundo exato explicitamente");

  // [C++23] CONVERSÕES IMPLÍCITAS (arbitragem do dono): as três entradas naturales constroem o
  // domínio certo sem fábrica explicitada, e a aritmética mistura valores implícitos seguindo a
  // tabela §10 — com o kind carregando sempre o rótulo honesto do destino.
  const NumericValue implicit_int = 5;                 // long long → mundo exato
  const NumericValue implicit_rat = Rational(1, 3);   // Rational → mundo exato
  const NumericValue implicit_machine = 0.25;         // double → mundo aproximado
  check(implicit_int.kind() == NumericKind::Integer && implicit_rat.kind() == NumericKind::Rational &&
            implicit_machine.kind() == NumericKind::MachineReal,
        "[C++23] construtores implícitos roteiam cada entrada ao domínio certo");
  const auto implicit_sum_opt = numeric_add(implicit_int, implicit_rat);
  check(implicit_sum_opt.has_value() && implicit_sum_opt->kind() == NumericKind::Rational &&
            *implicit_sum_opt->to_rational() == Rational(16, 3),
        "[C++23] 5 + 1/3 permanece EXATO com operandos implícitos (5=15/3; 15/3+1/3=16/3)");
  const auto implicit_mixed_opt = numeric_add(implicit_rat, implicit_machine);
  check(implicit_mixed_opt.has_value() && implicit_mixed_opt->kind() == NumericKind::MachineReal,
        "[C++23] promoção mista com operandos implícitos → MachineReal rotulado");
}

// [F1/ROLLOUT] Bordas AST↔facade: entrada só de literais (com recusa NOMEADA nas ausências) e
// saída round-trip preservando o rótulo ~ do mundo aproximado.
void test_numeric_core_ast_borders() {
  // Expressão → facade: literais entram; símbolo/constante/forma composta são recusados por nome.
  const auto third = numeric_from_expression(rational(1, 3));
  check(third.refusal == NumericRefusal::Accepted && third.value.has_value() &&
            third.value->kind() == NumericKind::Rational,
        "[F1/rollout] rational(1,3) entra na facade como Rational");
  const auto machine_in = numeric_from_expression(approximate(Numeric{0.5}));
  check(machine_in.refusal == NumericRefusal::Accepted &&
            machine_in.value.has_value() && machine_in.value->is_machine(),
        "[F1/rollout] nó Numeric da ilha D29 entra direto no mundo aproximado");
  check(numeric_from_expression(symbol("x")).refusal == NumericRefusal::NaoNumerico,
        "[F1/rollout] símbolo é recusa nomeada 'nao_numerico'");
  check(numeric_from_expression(pi()).refusal == NumericRefusal::NaoNumerico,
        "[F1/rollout] pi() NÃO dobra em número sem prova — coerente com numv(pi) recusante");
  check(numeric_from_expression(make_add({number(1), number(2)})).refusal ==
            NumericRefusal::NaoNumerico,
        "[F1/rollout] forma composta (Add) é recusa nomeada, não avaliação silenciosa");
  const Rational huge(Integer::from_decimal("1208925819614629174706176"));
  (void)huge;
  const auto huge_in = numeric_from_expression(number(Integer::from_decimal("1208925819614629174706176")));
  check(huge_in.refusal == NumericRefusal::ForaDeLongLong && !huge_in.value.has_value(),
        "[F1/rollout] literal 2^80 é recusa nomeada 'fora_de_long_long', nunca truncamento");
  // Nulo e ±∞: recusas nomeadas (nulo é ausência; estendido nunca vira double).
  check(numeric_from_expression(Expression()).refusal == NumericRefusal::NaoNumerico,
        "[F1/rollout] expressão nula é recusa nomeada, nunca trap");
  check(numeric_from_expression(positive_infinity()).refusal == NumericRefusal::Estendido,
        "[F1/rollout] +∞ é recusa nomeada 'estendido', nunca double infinito");
  check(numeric_from_expression(make_mul({number(-1), positive_infinity()})).refusal ==
            NumericRefusal::NaoNumerico,
        "[F1/rollout] mul(-1,+∞) é forma composta: recusa 'nao_numerico' (só Extended direto é 'estendido')");
  // Tabelas de nomes: todo valor tem literal.
  check(std::string(numeric_kind_name(NumericKind::Integer)) == "integer", "[NOME] integer");
  check(std::string(numeric_kind_name(NumericKind::Rational)) == "rational", "[NOME] rational");
  check(std::string(numeric_kind_name(NumericKind::MachineReal)) == "machine-real", "[NOME] machine-real");
  check(std::string(numeric_origin_name(NumericOrigin::Exact)) == "exact", "[NOME] exact");
  check(std::string(numeric_origin_name(NumericOrigin::MachineApproximation)) == "machine-approximation", "[NOME] machine-approximation");
  check(std::string(numeric_origin_name(NumericOrigin::ArbitraryApproximation)) == "arbitrary-approximation", "[NOME] arbitrary-approximation");
  check(std::string(numeric_refusal_name(NumericRefusal::Accepted)) == "aceito", "[NOME] aceito");
  check(std::string(numeric_refusal_name(NumericRefusal::NaoNumerico)) == "nao_numerico", "[NOME] nao_numerico");
  check(std::string(numeric_refusal_name(NumericRefusal::ForaDeLongLong)) == "fora_de_long_long", "[NOME] fora_de_long_long");
  check(std::string(numeric_refusal_name(NumericRefusal::Estendido)) == "estendido", "[NOME] estendido");

  // Facade → Expressão: exato volta EXATO; aproximado volta ROTULADO ~ (D29).
  const auto back_third = expression_from_numeric(NumericValue::rational(Rational(1, 3)));
  check(back_third.has_value() && back_third->try_rational() == Rational(1, 3) &&
            back_third->type() == identity_of(NumericNodeType::Rational),
        "[F1/rollout] Rational 1/3 volta à AST como literal exato");
  const auto back_machine = expression_from_numeric(NumericValue::machine(2.5));
  check(back_machine.has_value() && is_approximate(*back_machine) &&
            *back_machine->try_numeric_payload() == 2.5,
        "[F1/rollout] MachineReal volta rotulado ~ via approximate() — D29 intacto");
  const Integer huge_integer(Integer::from_decimal("1208925819614629174706176"));
  check(!expression_from_numeric(NumericValue::rational(Rational(huge_integer))).has_value(),
        "[F1/rollout] saída além de long long é AUSÊNCIA, jamais truncamento");
}

// [reconhecer-racional] Pins do reconhecimento por frações contínuas: melhor racional normalizado
// dentro da tolerância nomeada; fora dela é AUSÊNCIA — jamais palpite. Veredicto é ESTIMADO por
// construção (compara em floating point): o representante não se promote a [exato].
void test_recognize_rational() {
  // 1/3 reconhecido de seu double: convergente canônica, erro mínimo.
  const auto third = recognize_rational(0.3333333333333333, 1e-12, 1000);
  check(third.representative.has_value() && *third.representative == Rational(1, 3) &&
            third.achieved_error <= 1e-12,
        "[reconhecer] 0.333… → 1/3 normalizado com erro dentro da tolerância");

  // φ ≈ 1.618: sob den≤100 a melhor convergente é 144/89 (89 É fibonacci ≤ 100 — erro ~5.6e-5).
  const double phi = (1.0 + std::sqrt(5.0)) / 2.0;
  const auto golden = recognize_rational(phi, 2e-3, 100);
  check(golden.representative.has_value() && *golden.representative == Rational(144, 89),
        "[reconhecer] φ → 144/89 sob den≤100 (otimalidade das convergentes — teorema, não heurística)");
  const auto golden_tight = recognize_rational(phi, 1e-6, 100);
  check(!golden_tight.representative.has_value(),
        "[reconhecer] φ sob tol apertada é AUSÊNCIA — nenhum racional de den≤100 chega perto");

  // π → 22/7 sob tol larga; sob 1e-15 nada em den≤100 se presta.
  const auto pi_seven = recognize_rational(3.141592653589793, 2e-3, 100);
  check(pi_seven.representative.has_value() && *pi_seven.representative == Rational(22, 7) &&
            pi_seven.achieved_error <= 2e-3,
        "[reconhecer] π → 22/7 com erro declarado alimentável ao witness [c±err] (F5)");
  const auto pi_exact = recognize_rational(3.141592653589793, 1e-15, 100);
  check(!pi_exact.representative.has_value(),
        "[reconhecer] π não tem representante exato em den≤100 — recusa nomeada");

  // Sinal e zero: normalização canônica (sinal no numerador) e caso-limite do zero.
  const auto negative_third = recognize_rational(-0.3333333333333333, 1e-12, 1000);
  check(negative_third.representative.has_value() &&
            *negative_third.representative == Rational(-1, 3),
        "[reconhecer] negativo normaliza com sinal no numerador");
  const auto zero_case = recognize_rational(0.0, 1e-12, 10);
  check(zero_case.representative.has_value() && zero_case.representative->is_zero(),
        "[reconhecer] zero é representado exatamente, sem convergente");
}

}  // namespace

// [INLINE-DISPACHO-POR-PROPIEDAD] RED do bug de cópia que travava o load dos binários de teste:
// estado legítimo size≤2 COM dados no heap (cresceu p/ 3+ words e trim devolveu a ≤2). Copiar por
// size() lia o inline {0,0} e descartava o valor em silêncio — 4294967296+1 virava 0 e gcd entrava
// em loop (kPiLo de integ_detail.cpp era o gatilho pré-main). O dispatch é pela PROPRIEDADE:
// heap_words_ != nullptr. Fuzz de ~50 mil pares validou a correção com __int128 como oráculo.
void test_inline_limbs_dispatch_por_propriedade() {
  const Integer grown = Integer::from_decimal("4294967297");   // 2^32+1: viveu no heap, trim não remove
  const Integer copied(grown);                                  // copy-ctor tem de manter os limbs heap
  check(copied == grown && copied.to_decimal() == "4294967297",
        "[CONTRACT-INTEGER-INLINE-COPY] cópia preserva valor que cresceu no heap e foi_trimado");
  Integer assigned;
  assigned = grown;                                             // copy-assign idem
  check(assigned == grown, "[CONTRACT-INTEGER-INLINE-COPY] atribuição preserva heap-trimado");
  check((grown + Integer::from_decimal("1")) == Integer::from_decimal("4294967298"),
        "[CONTRACT-INTEGER-INLINE-COPY] aritmética pós-trim sem corrupção silenciosa");
  check(gcd(Integer(3141592653589793LL), Integer(1000000000000000LL)) == Integer(1LL),
        "[CONTRACT-INTEGER-INLINE-COPY] gcd do gatilho real (kPiLo) fecha em 1 — sem laço infinito");
}

static int symmath_suite_core_numbers() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-numbers\n";
  scenario("integer_aritmetica", test_integer_aritmetica);
  scenario("integer_divisao", test_integer_divisao);
  scenario("integer_ordem", test_integer_ordem);
  scenario("inline_limbs_dispatch_por_propriedade", test_inline_limbs_dispatch_por_propriedade);
  scenario("racional_normalizacao", test_racional_normalizacao);
  scenario("numeric_aproximado", test_numeric_aproximado);
  scenario("ponte_com_ast", test_ponte_com_ast);
  scenario("numeric_core_facade", test_numeric_core_facade);
  scenario("numeric_core_ast_borders", test_numeric_core_ast_borders);
  scenario("recognize_rational", test_recognize_rational);
  return report("core-numbers valida");
}

SYM_MATH_REGISTER("core_numbers", "core", symmath_suite_core_numbers)
