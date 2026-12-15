// core_parse_test — parser público texto→Expression (DEC-49 fatia-α).
//
// ORÁCULO TRIPLO (M1/A1): os ASTs esperados são construídos À MÃO via fábricas públicas deste TU —
// nunca copiados da saída do parser sob teste. Cada linha da TABELA DE PRECEDÊNCIA PINADA (DEC-49)
// vira caso discriminante INDIVIDUAL: igualdade com a leitura pinada + desigualdade contra a
// leitura errada alternativa (perturbar a tabela deve fazer este arquivo falhar — quarta-instância
// da regra mecânica registrada na DEC-49). Recusas afirmam o CANAL (kind+offset+motivo, M3/A5) e
// os casos de produto usam EXPECT_REJECT (A2). O gate externo sympy vive como artefato read-only
// em tmp/exec-parser-alpha/net_gate (comando reprodutível no REPORT.md).
#include "harness.hpp"

#include "symmath/core/parse.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Verifica que `text` produziu exatamente o AST `want` E que a alternativa `wrong` ficou FORA —
// o par (want, wrong) é o discriminante da linha pinada da tabela de precedência.
void expect_pin(const char* text, const Expression& want, const Expression& wrong,
                const char* description) {
  const ParseOutcome outcome = try_parse(text);
  check(outcome.failure == FailureKind::None,
        std::string(description) + " [parsou: " + format(outcome.expression) + "]");
  if (outcome.failure != FailureKind::None) return;
  check(outcome.expression == want, description);
  check(outcome.expression != wrong,
        std::string(description) + " — discriminante: a leitura errada deve ficar fora");
}

// Afirmar recusa nomeada: kind + offset MEDIDO + motivo contendo a palavra-chave do canal.
void expect_named_refusal(const char* text, FailureKind kind, std::size_t offset,
                          const char* keyword, const char* description) {
  const ParseOutcome outcome = try_parse(text);
  const bool reason_ok = outcome.reason != nullptr &&
                         std::string(outcome.reason).find(keyword) != std::string::npos;
  check(outcome.failure == kind && outcome.offset == offset && reason_ok, description);
}

// ---- Tabela de precedência PINADA antes do código (DEC-49; rationale por linha) -------------
// L1 unário liga MAIS FRACO que potência:      -2^2  = -(2^2)     ≠ (-2)²
// L2 ^ DIREITA-associativa:                   2^3^2  = 2^(3^2)    ≠ (2³)²
// L3 */÷ ESQUERDA-associativas:               x/2/3  = (x/2)/3    ≠ x/(2/3)
// L4 * / mais forte que + -:                  2*3+4  = (2·3)+4    ≠ 2·(3+4)
// L5 espelho aditivo:                        2+3*4  = 2+(3·4)    ≠ (2+3)·4
// L6 potência dentro de termo:                2*3^2  = 2·(3²)     ≠ (2·3)²
// L7 parênteses EXPLÍCITOS vencem a convenção: (-2)² = (-2)²      ≠ -(2²)   [contraste com L1]
// L8 expoente recursivo com sinal:            2^-3^2 = 2^(-(3²))  ≠ (2⁻³)²
// L9 '-' esquerda-associativa:                10-2-3 = (10-2)-3   ≠ 10-(2-3)

void test_tabela_precedencia_l1_l3() {
  group("dec49_tabela_precedencia_pinada");
  // Esperados à mão pelas fábricas públicas (operadores canônicos constroem a mesma AST).
  expect_pin("-2^2", -pow(N(2), N(2)), pow(N(-2), N(2)),
             "L1: -2^2 = -(2^2) — unário liga mais fraco que potência");
  expect_pin("-2^2", -pow(N(2), N(2)), N(-4),
             "L1 controle numérico: -2^2 ≠ 4");
  expect_pin("2^3^2", pow(N(2), pow(N(3), N(2))), pow(pow(N(2), N(3)), N(2)),
             "L2: 2^3^2 = 2^(3^2) — ^ direita-associativa");
  expect_pin("2^3^2", pow(N(2), pow(N(3), N(2))), N(64),
             "L2 controle numérico: 2^3^2 ≠ 64");
  expect_pin("x/2/3", X() / N(2) / N(3), X() / (N(2) / N(3)),
             "L3: x/2/3 = (x/2)/3 — */÷ esquerda-associativas");
}

void test_tabela_precedencia_l4_l9() {
  group("dec49_tabela_precedencia_pinada_mista");
  expect_pin("2*3+4", N(2) * N(3) + N(4), N(2) * (N(3) + N(4)),
             "L4: 2*3+4 = (2·3)+4 — termos antes de fatores");
  expect_pin("2+3*4", N(2) + N(3) * N(4), (N(2) + N(3)) * N(4),
             "L5: 2+3*4 = 2+(3·4)");
  expect_pin("2*3^2", N(2) * pow(N(3), N(2)), pow(N(2) * N(3), N(2)),
             "L6: 2*3^2 = 2·(3²)");
  expect_pin("(-2)^2", pow(N(-2), N(2)), -pow(N(2), N(2)),
             "L7: (-2)^2 explícito NÃO é -(2²) — contraste nominal com L1");
  expect_pin("2^-3^2", pow(N(2), -pow(N(3), N(2))), pow(pow(N(2), N(-3)), N(2)),
             "L8: 2^-3^2 = 2^(-(3²)) — expoente é sub-expressão unária/potência");
  expect_pin("10-2-3", N(10) - N(2) - N(3), N(10) - (N(2) - N(3)),
             "L9: 10-2-3 = (10-2)-3 — '-' esquerda-associativo");
  expect_pin("1 - 2 * 3", N(1) - N(2) * N(3), (N(1) - N(2)) * N(3),
             "L4'/L5' variante com espaços e subtração: 1-2·3 = 1-(2·3)");
}

// ---- Q1: decimal ⇒ RATIONAL EXATO (D29/Numeric vetado na α) -------------------------------

void test_decimais_racionais_exatos() {
  group("dec49_decimais_racionais_exatos");
  // Esperado à mão: 1.5 denota EXATAMENTE 3/2 (aritmética de frações decimais à mão).
  const Expression meio = try_parse("1.5").expression;
  check(meio == rational(3, 2), "Q1: 1.5 ≡ 3/2 estruturalmente (sem epsilon, sem double)");
  check(meio.type() == NodeType::Rational && !is_approximate(meio),
        "Q1/D29: decimal NUNCA vira nó Numeric — ilha aproximada vetada na α");
  check(try_parse("1.5").expression == try_parse("3/2").expression,
        "Q1: 1.5 e 3/2 são ESTROTURALMENTE o mesmo nó");
  check(try_parse("0.5").expression == rational(1, 2), "Q1: 0.5 ≡ 1/2");
  check(try_parse("2.50").expression == rational(5, 2), "Q1: zeros à direita normalizam (2.50≡5/2)");
  check(try_parse("-1.5").expression == rational(-3, 2), "Q1+sinal: -1.5 ≡ -3/2 literal negativo");
  // Estrutura esperada À MÃO: as fábricas constroem SEM dobrar constantes (medição: pin
  // X()+X()→add(x,x)), logo a forma canônica é add(1/2,1/2); a EXATIDADE está nos operandos.
  check(try_parse("1/2+0.5").expression == make_add({rational(1, 2), rational(1, 2)}),
        "Q1: fração+decimal misturados produzem add(1/2,1/2) com operandos Racionais exatos");
  {
    const Expression soma = try_parse("1/2+0.5").expression;
    const auto ops = soma.args();
    check(ops.size() == 2 && ops[0].type() == NodeType::Rational &&
              ops[1].type() == NodeType::Rational && !is_approximate(soma),
          "Q1/D29: ambos os parcelandos permanecem fora da ilha Numeric");
  }
}

// ---- Constantes e funções do catálogo ------------------------------------------------------

void test_constantes_e_funcoes() {
  group("dec49_constantes_e_funcoes");
  check(try_parse("pi").expression == pi(), "pi reconhecido pela identidade tipada (constants.hpp)");
  check(try_parse("e").expression == euler(), "e reconhecido pela identidade tipada");
  check(try_parse("i").expression == imaginary_unit(), "i reconhecido pela identidade tipada");
  check(try_parse("3+2*i").expression == N(3) + N(2) * imaginary_unit(),
        "Q4: 3+2*i parseia (i é constante; açúcar 3+2i fica para CPL-12/β)");
  check(try_parse("|-3|").expression == make_fn(FnKind::Abs, {N(-3)}),
        "|·| mapeia para o nó Abs do catálogo, com literal interno exato");
  check(try_parse("sin(cos(x))").expression ==
            make_fn(FnKind::Sin, {make_fn(FnKind::Cos, {X()})}),
        "composição de funções do catálogo aninha na ordem textual");
  check(try_parse("foo").expression == symbol("foo"), "nome fora do catálogo isolado vira símbolo");
  check(try_parse("Pi").expression == symbol("Pi"), "case-sensitive estrito: Pi ≠ pi");
  check(try_parse("and").expression == symbol("and"),
        "nome de catálogo não-escalar isolado segue sendo símbolo apliqueável só via forma nativa");
}

void test_funcoes_unarias_do_catalogo() {
  group("dec49_funcoes_unarias_catalogo");
  // pares à mão: cada nome do conjunto unário escalar da α → nó Fn do MESMO kind (fn_kind_name
  // é fonte única; nada aqui deriva do parser).
  static const struct { const char* nome; FnKind kind; } pares[] = {
      {"sin", FnKind::Sin},     {"cos", FnKind::Cos},     {"tan", FnKind::Tan},
      {"exp", FnKind::Exp},     {"log", FnKind::Log},     {"gamma", FnKind::Gamma},
      {"abs", FnKind::Abs},     {"arcsin", FnKind::ArcSin}, {"arccos", FnKind::ArcCos},
      {"arctan", FnKind::ArcTan}, {"sinh", FnKind::Sinh}, {"cosh", FnKind::Cosh},
      {"tanh", FnKind::Tanh},   {"erf", FnKind::Erf},     {"floor", FnKind::Floor},
      {"sign", FnKind::Sign},
  };
  for (const auto& par : pares) {
    const std::string texto = std::string(par.nome) + "(x)";
    check(try_parse(texto.c_str()).expression == make_fn(par.kind, {X()}),
          std::string("função unária do catálogo: ") + par.nome + "(x)");
  }
}

// ---- Corpus adversarial: recusas NOMEADAS com offset MEDIDO -------------------------------

void test_recusas_lexicas_q2_q5_q6() {
  group("dec49_recusas_lexicas_q2_q5_q6");
  expect_named_refusal("", FailureKind::InvalidArgument, 1, "vazia",
                       "degenerada: entrada vazia recusa nomeada");
  expect_named_refusal("   ", FailureKind::InvalidArgument, 4, "vazia",
                       "degenerada: só-whitespace recusa nomeada (offset=size+1)");
  expect_named_refusal("2x", FailureKind::InvalidArgument, 2, "implicita",
                       "Q2: 2x recusa nomeada até β (dígito colado a letra)");
  expect_named_refusal("2(x+1)", FailureKind::InvalidArgument, 2, "implicita",
                       "Q2: dígito colado a '(' recusa nomeada");
  expect_named_refusal("(x)(y)", FailureKind::InvalidArgument, 4, "implicita",
                       "Q2: ')(' é adência de β — recusa nomeada");
  expect_named_refusal("x y", FailureKind::InvalidArgument, 3, "implicita",
                       "Q2: símbolos colados por espaço seguem recusados");
  expect_named_refusal("2e", FailureKind::InvalidArgument, 2, "cientifica",
                       "Q5: 2e recusa nomeada (léxico ambíguo com identificadores)");
  expect_named_refusal("1e3", FailureKind::InvalidArgument, 2, "cientifica",
                       "Q5: notação científica recusa nomeada");
  expect_named_refusal("\xcf\x80", FailureKind::InvalidArgument, 1, "nao-ASCII",
                       "Q6: byte ≥0x80 (π UTF-8) recusa nomeado com posição");
  expect_named_refusal("x\xc3\xa9", FailureKind::InvalidArgument, 2, "nao-ASCII",
                       "Q6 também no caminho de resíduo: é após expressão completa recusa");
}

void test_recusas_q7_e_sintaxe() {
  group("dec49_recusas_q7_e_sintaxe");
  expect_named_refusal("foo(", FailureKind::InvalidArgument, 4, "desconhecido",
                       "Q7/COR-01b: nome desconhecido + '(' recusa nomeada");
  expect_named_refusal("sqrt(", FailureKind::InvalidArgument, 5, "desconhecido",
                       "Q7: sqrt NÃO está no catálogo da casa — recusa protege contra fabricação");
  expect_named_refusal("sin", FailureKind::InvalidArgument, 4, "parenteses",
                       "nome reservado do catálogo sem '(' não vira símbolo (duas-verdades proibidas)");
  expect_named_refusal("pi(", FailureKind::InvalidArgument, 3, "constante",
                       "constante pi/e/i seguida de '(' não é aplicação na α");
  expect_named_refusal("sin x", FailureKind::InvalidArgument, 5, "parenteses",
                       "função do catálogo exige parênteses (forma de chamada da α)");
  expect_named_refusal("sin()", FailureKind::InvalidArgument, 5, "inesperado",
                       "degenerada: chamada arity-zero recusa");
  expect_named_refusal("sin(x,y)", FailureKind::InvalidArgument, 6, "unico argumento",
                       "multi-argumento fora da α — recusa nomeada");
  expect_named_refusal("x+", FailureKind::InvalidArgument, 3, "truncada",
                       "operador órfão no fim: primeiro erro vence, offset=size+1");
  expect_named_refusal("*2", FailureKind::InvalidArgument, 1, "inesperado",
                       "operador órfão no início");
  expect_named_refusal("(x", FailureKind::InvalidArgument, 3, "truncada",
                       "parêntese aberto não fecha");
  expect_named_refusal("x)", FailureKind::InvalidArgument, 2, "inesperado",
                       "fecha-parêntese órfão");
  expect_named_refusal("((x)", FailureKind::InvalidArgument, 5, "truncada",
                       "desbalanceamento aninhado aponta o fim faltante");
  expect_named_refusal("x^^2", FailureKind::InvalidArgument, 3, "inesperado",
                       "expoente duplo: segundo '^' não inicia sub-expressão");
  expect_named_refusal("1//2", FailureKind::InvalidArgument, 3, "inesperado",
                       "barra dupla recusa no sítio do segundo caractere");
}

void test_recusas_numericas_malformadas() {
  group("dec49_recusas_numericas_malformadas");
  expect_named_refusal("1.", FailureKind::InvalidArgument, 3, "truncada",
                       "decimal malformado no fim: espera-se dígito após '.'");
  expect_named_refusal(".5", FailureKind::InvalidArgument, 1, "inesperado",
                       "'.' não inicia átomo na α");
  expect_named_refusal("1..2", FailureKind::InvalidArgument, 3, "decimal malformado",
                       "segundo '.' logo após o primeiro é malformado");
  expect_named_refusal("1/", FailureKind::InvalidArgument, 3, "truncada",
                       "fração com denominador ausente");
  expect_named_refusal("1/0", FailureKind::InvalidArgument, 2, "denominador zero",
                       "fração literal com denominador zero: recusa PRÉVIA local (sem trap)");
}

// ---- Degeneradas vinculantes: recusa-JAMAIS-crash ------------------------------------------

void test_degeneradas_profundidade_e_digitos() {
  group("dec49_degeneradas_orcamentos");
  const std::string profundo(600, '(');
  const std::string fundo(profundo);
  const std::string enc = std::string(600, ')');
  expect_named_refusal((profundo + "x" + enc).c_str(), FailureKind::ResourceLimit, 1,
                       "profundidade", "aninhamento além do orçamento D4 recusa, nunca crash");
  const std::string mil_digitos(1025, '7');
  expect_named_refusal(mil_digitos.c_str(), FailureKind::ResourceLimit, 1, "digitos",
                       "corrente de dígitos acima do teto declarado: reject_overflow-class");
  const std::string nomes(32, 'q');
  expect_named_refusal(nomes.c_str(), FailureKind::InvalidArgument, 1, "max_length",
                       "identificador acima de Identifier::max_length recusa nomeada");
  // Fronteiras INTERNAS do orçamento devem ACEITAR (a guarda não mata carga legítima):
  check(try_parse(std::string(200, '(') + "x" + std::string(200, ')')).failure ==
            FailureKind::None,
        "aninhamento de 200 níveis (dentro do orçamento) parseia");
  check(try_parse(std::string(1024, '7')).failure == FailureKind::None,
        "literal de 1024 dígitos (no teto) parseia — sem truncamento silencioso");
}

// ---- Canal parse(): roteamento pelo ponto único (A2/EXPECT_REJECT) -------------------------

void test_canal_parse_via_reject() {
  group("dec49_canal_parse_reject");
  EXPECT_REJECT(parse("x+"), "parse() roteia sintaxe por reject (primeiro erro vence)");
  EXPECT_REJECT(parse("2x"), "parse() roteia Q2 por reject");
  EXPECT_REJECT(parse(std::string(600, '(') + "x" + std::string(600, ')')),
                "parse() roteia estouro de profundidade por reject_overflow");
  EXPECT_REJECT(parse(std::string(1025, '1')),
                "parse() roteia overflow de dígitos por reject_overflow");
}

// ---- Whitespace extremo e formas básicas ---------------------------------------------------

void test_whitespace_e_formas_basicas() {
  group("dec49_whitespace_e_atomos");
  check(try_parse("\t 42 \t").expression == N(42), "whitespace (tabs/espaços) ignorado nas bordas");
  check(try_parse(" 1 / 2 ").expression == N(1) / N(2),
        "'/' com espaços é operação (recíproco-potência), não fração-literal colada");
  check(try_parse("0").expression == N(0), "zero parseia como racional 0");
  check(try_parse("-7").expression == N(-7), "inteiro negativo direto (sinal colado a literal)");
  check(try_parse("007").expression == N(7), "zeros à esquerda normalizam via Integer");
  check(try_parse("x^-2").expression == pow(X(), N(-2)), "expoente negativo sinalizado parseia");
  check(try_parse("+5").expression == N(5), "sinal unário '+' passa-through");
  check(try_parse("((x))").expression == X(), "parênteses redundantes preservam o átomo");
  check(try_parse("-(x+1)").expression == -(X() + N(1)), "unário sobre parêntese agrupa inteiro");
}

}  // namespace

static int symmath_suite_core_parse() {
  std::cout << "SymMath " << symmath_version() << " — parser público (DEC-49 fatia-α)\n";
  scenario("dec49_tabela_precedencia_pinada", test_tabela_precedencia_l1_l3);
  scenario("dec49_tabela_precedencia_mista", test_tabela_precedencia_l4_l9);
  scenario("dec49_decimais_racionais_exatos", test_decimais_racionais_exatos);
  scenario("dec49_constantes_e_funcoes", test_constantes_e_funcoes);
  scenario("dec49_funcoes_unarias_catalogo", test_funcoes_unarias_do_catalogo);
  scenario("dec49_recusas_lexicas_q2_q5_q6", test_recusas_lexicas_q2_q5_q6);
  scenario("dec49_recusas_q7_e_sintaxe", test_recusas_q7_e_sintaxe);
  scenario("dec49_recusas_numericas_malformadas", test_recusas_numericas_malformadas);
  scenario("dec49_degeneradas_orcamentos", test_degeneradas_profundidade_e_digitos);
  scenario("dec49_canal_parse_reject", test_canal_parse_via_reject);
  scenario("dec49_whitespace_e_atomos", test_whitespace_e_formas_basicas);
  return report("core-parse valida");
}

SYM_MATH_REGISTER("core_parse", "core", symmath_suite_core_parse)