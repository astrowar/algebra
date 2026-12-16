// core_format — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_format_test.cpp: impressão canônica,
// format_into sem alocação e nomes de diagnóstico. Texto existe AQUI e em src/internal/text.cpp
// — a semântica nunca compara strings (D4). Cobrem-se aqui o fix CPL-07 (denominador da parte
// imaginária negativa), a guarda-de-escala SHC-186 (colapso-a-zero-silencioso morto na fonte)
// e o guard-no-dump DEC-52/SHC-073 (excedente de aridade nunca descartado em silêncio).
// Regras: tests/CONVENTIONS.md.
#include "harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// --- Cenários base ------------------------------------------------------------------------------
// Dumps canônicos [exact]: o dump É o contrato de forma (D4/M4) — comparação textuallegítima.
void test_formas_canonicas() {
  check_dump(add({X(), N(1)}), "add(x,1)", "soma impressa com cabeçalho tipado");
  check_dump(mul({X(), Y()}), "mul(x,y)", "produto impresso por identidade");
  check_dump(pow(X(), 3), "pow(x,3)", "potencia impressa com expoente");
  check_dump(rational(-1, 2), "-1/2", "fração negativa normalizada na impressão");
  check_dump(complex_number(number(3), number(-4)), "3-4i", "complexo legível com sinal menos");
}

// format_into: o alvo embarçado chama EXATAMENTE esta forma — buffer de pilha, sem alocação.
// Capacidade zero sonda; capacidade menor devolve o exigido (nunca output parcial silencioso).
void test_format_into_sem_alocacao() {
  const Expression expression = add({X(), mul({number(2), Y()})});
  const std::string reference = format(expression);
  char buffer[64];                                            // NOLINT(cppcoreguidelines-pro-bounds-*)
  const std::size_t required = format_into(expression, buffer, sizeof(buffer));
  check(required == reference.size(), "tamanho devolvido bate com o formatador padrão");
  check(std::string(buffer) == reference && buffer[required] == '\0',
        "conteúdo idêntico ao dump canônico e terminado em NUL");
  check(format_into(expression, nullptr, 0) == required, "capacidade zero serve para sondar");
  char tight[4];                                              // NOLINT(cppcoreguidelines-pro-bounds-*)
  check(format_into(expression, tight, sizeof(tight)) > sizeof(tight),
        "capacity menor não produz output parcial silencioso");
}

// Utilidades de texto: join por delimitador declarado; aproximado marcado com '~'.
void test_join_e_hipoteses() {
  check(join({X(), Y()}, ", ") == "x, y", "join separa dumps por delimitador declarado");
  check(!format(assumptions({positive(X())})).empty(), "impressão de hipóteses existe");
  check(format(approximate(Numeric{0.5})) == "~0.500000", "aproximado é marcado com '~'");
}

// Nomes de diagnóstico: disponíveis e estáveis para relatórios (R4: saída observável).
void test_nomes_de_diagnostico() {
  check(std::string(node_type_name(NodeType::Add)) == "add", "node_type_name estável");
  check(std::string(fn_kind_name(FnKind::Sin)) == "sin", "fn_kind_name estável");
  check(std::string(failure_kind_name(FailureKind::NotSupported)) != "", "failure tem diagnóstico");
  check(std::string(index_kind_name(IndexKind::Position)) != "", "index tem diagnóstico");
  check(std::string(order_result_name(OrderResult::Less)) != "", "order tem diagnóstico");
  check(symmath_version() != nullptr && *symmath_version() != '\0', "versão disponível para relatórios");
}

// Ponteiros de diagnóstico sobrevivem à chamada (static storage); fora do catálogo ⇒ None.
void test_ponteiros_estaveis() {
  const char* first = node_type_name(NodeType::Pow);
  const char* second = node_type_name(NodeType::Pow);
  check(first != nullptr && std::string(first) == std::string(second),
        "nomes são reconsultáveis sem realocação visível");
  check(fn_kind_of("NaoExiste") == FnKind::None, "nome fora do catálogo mapeia para None");
}

// --- Grupos CPL-07 -------------------------------------------------------------------------------
// Por quê: antes do fix, format(complex_number(1/2,−3/4)) devolvia "1/2-3i" — denominador
// perdido, forma lossy. Agora a magnitude sai exata em ℚ via o sink existente. Pins pinam o fix
// E os caminhos vizinhos INTACTOS (drift-zero).
void test_cpl07_denominador_preservado() {
  check_dump(complex_number(rational(1, 2), rational(-3, 4)), "1/2-3/4i",
             "CPL-07/fix: parte imaginária fracionária NEGATIVA preserva o denominador");
  // PROVA POR ROUND-TRIP em ℚ exato (não só string): as partes reconstruídas batem com os
  // literais de entrada — sem aproximação decimal (ilha Numeric intocada, D29).
  const Expression z = complex_number(rational(1, 2), rational(-3, 4));
  check(complex_real_part(z) == rational(1, 2) && complex_imaginary_part(z) == rational(-3, 4),
        "CPL-07/fix: round-trip de partes ℚ (1/2, −3/4) bate com os literais de entrada");
  // Adversariais dos caminhos vizinhos (INTACTOS pelo fix), em tabela declarativa.
  struct Case { Expression value; const char* dumped; const char* why; };
  const std::vector<Case> vizinhos{
      {complex_number(number(3), rational(3, 4)), "3+3/4i", "imaginária positiva fracionária segue exata"},
      {complex_number(number(3), number(-4)), "3-4i", "imaginária inteira negativa mantém o caminho histórico"},
      {complex_number(number(3), number(0)), "3", "im=0 colapsa pela via im_literal_zero (intocado)"},
      {complex_number(number(3), X()), "3+xi", "im NÃO-literal não colapsa nem inventa forma (D28)"},
  };
  for (const Case& c : vizinhos)
    check_dump(c.value, c.dumped, std::string("CPL-07/adversarial: ") + c.why);
}

// AUSÊNCIA HONESTA do parser de literal complexo (D-complex-9): a AST NÃO carrega strings; o
// writer existe e é exato, o reader NÃO — ausência > palpite (dependência formal DES/parser).
void test_cpl07_borda_sem_leitor() {
  const Expression handwritten = symbol("3+4i");
  check(handwritten.type() == NodeType::Symbol &&
            handwritten != complex_number(number(3), number(4)),
        "CPL-07/D-complex-9: symbol(\"3+4i\") permanece Símbolo opaco (não fabrica Complex)");
  check(!equivalent(handwritten, complex_number(number(3), number(4))),
        "CPL-07: equivalent() recusa a ponte símbolo-literal → Complex (ausência honesta)");
  check(symbol("3+4 i").type() == NodeType::Symbol,
        "CPL-07/adversarial: literal malformado \"3+4 i\" permanece opaco");
  const Expression symbolic_z = complex_number(X(), Y());
  check(complex_real_part(symbolic_z) == X() && complex_imaginary_part(symbolic_z) == Y(),
        "CPL-07: x+yi com SÍMBOLOS não colapsa — partes exatas round-trip");
  check_dump(complex_number(number(3), number(4)), "3+4i",
             "CPL-07: writer-side 3+4i (NÃO há reader-side na library — D-complex-9)");
}

// Controles negativos vivos da fronteira DEC-02=A / D-complex-6 enquanto o lote está na área.
void test_cpl07_controles_i_opaco() {
  check(imaginary_unit().type() == NodeType::Constant && symbol("i") != imaginary_unit(),
        "CPL-07/DEC-02: i tipada ≠ symbol(\"i\") opaco — política de átomos preservada");
  const Expression x = X();
  check(!equivalent(make_mul({make_add({x, imaginary_unit()}),
                              make_add({x, mul({number(-1), imaginary_unit()})})}),
                    make_add({pow(x, number(2)), number(1)})),
        "CPL-07/controle-negativo D-complex-6: (x+i)(x−i)≢x²+1 em equivalent() (registrado)");
  check(complex_number(number(3), number(0)).type() == NodeType::Complex,
        "CPL-07: complex_number(3,0) permanece Nó Complex (colapso = transform, não fábrica)");
}

// --- Grupos SHC-186 ------------------------------------------------------------------------------
// Por quê: defecto-medido-pré-fix por probe próprio — o caminho-exato estreitava |x|·10^d+0.5
// em u64 SEM guarda ⇒ COLAPSO-A-ZERO-silencioso acima de floor((2^64−1)/10^d) (ex.:
// approximate(1e15) virava ~0.000000). Pós-guarda a reserva documentada imprime o dígito-
// verdadeiro sob '~'; pins de drift-zero provam que magnitudes pequenas NÃO foram tocadas.
void test_shc186_guard_d6() {
  check(format(approximate(Numeric{1e15})) == "~1000000000000000.000000",
        "[SHC-186] approximate(1e15) publica os dígitos VERDADEIROS sob '~' — colapso '\n"
        "~0.000000' morto");
  check(Numeric{1e15}.to_string(6) == "1000000000000000.000000",
        "[SHC-186] mesma fronteira honesta na face Numeric::to_string(d)");
  check(Numeric{-2.5e13}.to_string(6) == "-25000000000000.000000",
        "[SHC-186] negativo-grande idem, sinal preservado (pré-fix medido colapsado)");
  // Bordas medidas exatas do TSV-186 (d=6: teto=floor((2^64−1)/10^6)=18446744073709).
  check(Numeric{18446744073709.0}.to_string(6) == "18446744073709.000704",
        "[SHC-186 borda] x=teto-exato SEGUE pelo caminho exato (produto+0.5 < 2^64): artefato "
        "double honesto registrado como medido, NÃO colapso");
  check(Numeric{18446744073711.0}.to_string(6) == "18446744073711.000000",
        "[SHC-186 borda] x=teto+2 (primeiro u64-overflow) cai na reserva documentada com dígito-"
        "verdadeiro — zero-silencioso morto na fronteira exata");
}

// d=18: fronteira |x|=19 publica o verdadeiro; interior byte-idêntico. Drift-zero (ablação-B2):
// a guarda nunca dispara para magnitudes pequenas.
void test_shc186_guard_d18_drift() {
  check(Numeric{19.0}.to_string(18) == "19.000000000000000000",
        "[SHC-186] d=18: fronteira |x|=19 (onde a mentira começava medida '0.000...0') publica o verdadeiro");
  check(Numeric{18.0}.to_string(18) == "18.000000000000000000",
        "[SHC-186 d=18] interior do teto segue byte-idêntico pré/pós-guarda");
  check(format(approximate(Numeric{0.5})) == "~0.500000",
        "[SHC-186 drift-zero] ablação-B2 pin intacto: '~0.500000' byte-idêntico (guard-nunca-dispara-aqui)");
  check(Numeric{1.0 / 3.0}.to_string(4) == "0.3333",
        "[SHC-186 drift-zero] to_string normal 4 casas segue intacto");
  check(format(approximate(Numeric{-2.5})) == "~-2.500000",
        "[SHC-186 drift-zero] negativo normal segue byte-idêntico pré/pós-guarda (face ~ intacta)");
}

// HARDEN-s186 findings F-1/F-2: expectativa EXATA medida (probe) — disjunção anterior era
// infalsificável; e a janela de arredondamento exatamente em 2^64 (sabotagem da comparação da
// guarda regrediria só ali). Qualquer dígito/truncamento/zero-silencioso falha estes pins.
void test_shc186_canal_honesto_janela_arredondamento() {
  // [HARDEN F-1] cadeia de expectativa medida por probe externo (oráculo independente, M1).
  check(format(approximate(Numeric{1e30})) == "~1000000000000000019884624838656.000000",
        "[SHC-186 honest channel] magnitude extrema publica os dígitos verdadeiros (string exata medida)");
  // [HARDEN F-2] x = 18446744073709.55 tem |x|·10^6 + 0.5 == 2^64 EXATO — a janela de
  // arredondamento sentada na fronteira da guarda; ambas as faces (to_string e dump) pinadas.
  check(Numeric{18446744073709.55}.to_string(6) == "18446744073709.550781",
        "[SHC-186 janela 2^64] produto float == 2^64 mantém dígitos verdadeiros (sem zero silencioso)");
  check(format(approximate(Numeric{18446744073709.55})) == "~18446744073709.550781",
        "[SHC-186 janela 2^64] marcador de aproximação + dígitos verdadeiros (paridade da face dump)");
}

// --- Grupos DEC-52 -------------------------------------------------------------------------------
// Por quê: excedente de aridade nunca é descartado em silêncio — recusa-nomeada espelha a
// disciplina dos acessores complex. Esperados [exact]: contrato-de-espécie fixa
// Pow/Derivative/RootOf/Complex = 2 operandos. Caso FALTA fora daqui de propósito: abort
// determinístico derrubaria o runner — evidência medida por subprocesso isolado.
void test_dec52_guard_no_dump() {
  struct Case { NodeType kind; std::vector<Expression> args; const char* dumped; const char* why; };
  const std::vector<Case> excesso{
      {NodeType::Pow, {X(), X(), X()}, "<pow-fora-de-arity:3>", "pow(x,x,x) antes era 'pow(x,x)' lossy"},
      {NodeType::Derivative, {X(), list({number(1)}), X()}, "<derivative-fora-de-arity:3>", "3º operando não some"},
      {NodeType::RootOf, {pow(X(), 5), number(2), X()}, "<rootof-fora-de-arity:3>", "rootof excedente rotulado"},
      {NodeType::Complex, {number(1), number(2), number(3)}, "<complex-fora-de-arity:3>", "antes '1+2i' lossy"},
  };
  for (const Case& c : excesso)
    check_dump(rebuild(c.kind, c.args), c.dumped,
               std::string("DEC-52/SHC-073: excedente de aridade vira recusa-nomeada — ") + c.why);
}

// Wrappers bem-formados NÃO podem regredir — a guarda só toca o malformado (drift-zero).
void test_dec52_wrappers_intactos() {
  check_dump(pow(X(), 3), "pow(x,3)", "DEC-52: wrapper bem-formado pow intacto");
  check_dump(root_of(pow(X(), 5), 2), "rootof(pow(x,5),2)", "DEC-52: wrapper bem-formado rootof intacto");
  check_dump(derivative_term(X(), {1}), "derivative(x,list(1))", "DEC-52: wrapper bem-formado derivative intacto");
  check_dump(complex_number(number(3), number(-4)), "3-4i", "DEC-52: complexo bem-formado mantém notação legível");
  check_dump(sin(X()), "sin(x)", "DEC-52: Fn de catálogo intacto (tem cabeçalho tipado)");
  const Expression headless = rebuild(NodeType::Fn, {make_fn(FnKind::Sin, {}), X()});
  check(!node_invariants_hold(headless),
        "DEC-52: Nó Fn sem cabeçalho nem identidade já era inválido na detecção estrutural");
  check(format(headless) == "<fn-sem-cabecalho>",
        "DEC-52/SHC-073: Fn-sem-cabeçalho recebe AUSÊNCIA rotulada (antes: '(sin(),x)')");
  check(format(make_fn(FnKind::None, {X()})) == "<fn-sem-cabecalho>",
        "DEC-52/SHC-073: make_fn(None,{x}) também sai rotulado (antes: '(x)')");
}

}  // namespace

static int symmath_suite_core_format() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-format\n";
  scenario("formas_canonicas", test_formas_canonicas);
  scenario("format_into_sem_alocacao", test_format_into_sem_alocacao);
  scenario("join_e_hipoteses", test_join_e_hipoteses);
  scenario("nomes_de_diagnostico", test_nomes_de_diagnostico);
  scenario("ponteiros_estaveis", test_ponteiros_estaveis);
  scenario("cpl07_denominador_preservado", test_cpl07_denominador_preservado);
  scenario("cpl07_borda_sem_leitor", test_cpl07_borda_sem_leitor);
  scenario("cpl07_controles_i_opaco", test_cpl07_controles_i_opaco);
  scenario("shc186_guard_d6", test_shc186_guard_d6);
  scenario("shc186_guard_d18_drift", test_shc186_guard_d18_drift);
  scenario("shc186_canal_honesto_janela_arredondamento", test_shc186_canal_honesto_janela_arredondamento);
  scenario("dec52_guard_no_dump", test_dec52_guard_no_dump);
  scenario("dec52_wrappers_intactos", test_dec52_wrappers_intactos);
  return report("core-format valida");
}

SYM_MATH_REGISTER("core_format", "core", symmath_suite_core_format)
