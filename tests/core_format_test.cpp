// Módulo core-format: impressão canônica, format_into sem alocação e nomes de diagnóstico.
// Texto existe AQUI e em src/internal/text.cpp — a semântica nunca compara strings (D4).
#include "harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_formas_canonicas() {
  check_dump(add({X(), N(1)}), "add(x,1)", "soma impressa com cabeçalho tipado");
  check_dump(mul({X(), Y()}), "mul(x,y)", "produto impresso por identidade");
  check_dump(pow(X(), 3), "pow(x,3)", "potencia impressa com expoente");
  check_dump(rational(-1, 2), "-1/2", "fração negativa normalizada na impressão");
  check_dump(complex_number(number(3), number(-4)), "3-4i", "complexo legível com sinal menos");
}

// --- CPL-07 · fix de sonoridade do formatador Complex + AUSÊNCIA do parser de literal ---------
// [CPL-07] Antes só o NUMERADOR da parte imaginária negativa racional era impresso:
// format(complex_number(1/2, −3/4)) devolvia "1/2-3i" — denominador perdido, forma lossy.
// Agora a magnitude sai exata em ℚ via o sink existente (src/core/format.cpp,
// dump_negative_imaginary): inteiros pelo caminho histórico, frações com denominador real.
void cpl07_case_denominador_preservado() {
  check_dump(complex_number(rational(1, 2), rational(-3, 4)), "1/2-3/4i",
             "CPL-07/fix: parte imaginária fracionária NEGATIVA preserva o denominador");
  // PROVA POR ROUND-TRIP em ℚ exato (não só string): as partes reconstruídas batem com os
  // literais de entrada — sem aproximação decimal (ilha Numeric intocada, D29).
  const Expression z = complex_number(rational(1, 2), rational(-3, 4));
  check(complex_real_part(z) == rational(1, 2) && complex_imaginary_part(z) == rational(-3, 4),
        "CPL-07/fix: round-trip de partes ℚ (1/2, −3/4) bate com os literais de entrada");
  // Adversariais dos caminhos vizinhos (INTACTOS pelo fix):
  check_dump(complex_number(number(3), rational(3, 4)), "3+3/4i",
             "CPL-07/adversarial: imaginária positiva fracionária segue exata");
  check_dump(complex_number(number(3), number(-4)), "3-4i",
             "CPL-07/adversarial: imaginária inteira negativa mantém o caminho histórico");
  check_dump(complex_number(number(3), number(0)), "3",
             "CPL-07/adversarial: im=0 colapsa pela via im_literal_zero (intocado)");
  check_dump(complex_number(number(3), X()), "3+xi",
             "CPL-07/adversarial: im NÃO-literal não colapsa nem inventa forma (D28)");
}

// AUSÊNCIA HONESTA do parser de literal complexo (D-complex-9, docs/TODO.md §CPL:230):
// a AST NÃO carrega strings (contrato expression.hpp:7-9); a borda externa é somente
// programática (fábricas complex_number/imaginary_unit + este formatador). NÃO existe leitor
// textual string→AST na biblioteca — o único parser do repo vive FORA do build
// (tools/gr_probe.cpp, dev-tool da amostra G&R). Pins: onde "3+4i" cairia hoje (Símbolo opaco,
// nunca colapsado em Complex — ausência > palpite; dependência formal DES/parser).
void cpl07_case_borda_sem_leitor() {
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
  // O ESCRITOR existe e é exato; o leitor NÃO (assimetria registrada p/ CPL-03/parser futuro).
  check_dump(complex_number(number(3), number(4)), "3+4i",
             "CPL-07: writer-side 3+4i (NÃO há reader-side na library — D-complex-9)");
}

// Controles negativos vivos da fronteira DEC-02=A / D-complex-6 enquanto o lote está na área.
void cpl07_case_controles_i_opaco() {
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

void test_format_into_sem_alocacao() {
  const Expression expression = add({X(), mul({number(2), Y()})});
  const std::string reference = format(expression);
  // Buffer de pilha deliberado: o alvo embarcado chama exatamente esta forma.
  char buffer[64];                                            // NOLINT(cppcoreguidelines-pro-bounds-*)
  const std::size_t required = format_into(expression, buffer, sizeof(buffer));
  check(required == reference.size(), "tamanho devolvido bate com o formatador padrão");
  check(std::string(buffer) == reference && buffer[required] == '\0',
        "conteúdo idêntico ao dump canônico e terminado em NUL");
  check(format_into(expression, nullptr, 0) == required, "capacidade zero serve para sondar");
  char tight[4];                                              // NOLINT(cppcoreguidelines-pro-bounds-*)
  const std::size_t demanded = format_into(expression, tight, sizeof(tight));
  check(demanded > sizeof(tight), "capacity menor não produz output parcial silencioso");
}

void test_join_e_hipoteses() {
  check(join({X(), Y()}, ", ") == "x, y", "join separa dumps por delimitador declarado");
  check(!format(assumptions({positive(X())})).empty(), "impressão de hipóteses existe");
  check(format(approximate(Numeric{0.5})) == "~0.500000", "aproximado é marcado com '~'");
}

// --- [SHC-186] guarda-de-escala: saída-honesta-acima-do-teto-REAL-de-format_fixed -----------------------
// DEFECTO-medido-pré-fix-por-probe-próprio (tmp/probe_s186.*, extração-live-b42555b..HEAD zona-limpa):
// o caminho-exato estreitava |x|·10^d+0.5 em u64 SEM guarda ⇒ COLAPSO-A-ZERO-silencioso acima de
// floor((2^64−1)/10^d): approximate(1e15)→'~0.000000'; borda-d6 teto OK/+2ulp '0.000000'; d18 mente-em-|x|≥19.
// Pós-guarda: reserva-documentada-imprime-o-dígito-verdadeiro ('~' sobrevive-por-cima-no-chamador). Os 3-pins-"
// da-ablação-B2 ('~0.500000') NÃO-são-tocados: guard-nunca-dispara-para-magnitudes-pequenas (medido-intacto).
void shc186_guard_d6_magnitudes_colapsadas() {
  group("shc186_guard_d6");
  check(format(approximate(Numeric{1e15})) == "~1000000000000000.000000",
        "[SHC-186] approximate(1e15) publica-os-dígitos-VERDADEIROS sob-marcador-'~' — nunca mais o "
        "colapso-silencioso-medido-'~0.000000' (defecto-c36-morto-na-guarda-de-escala)");
  check(Numeric{1e15}.to_string(6) == "1000000000000000.000000",
        "[SHC-186] parâmetro-to_string GENERALIZADO: mesma-fronteira-honesta-na-face-Numeric::to_string(d)");
  check(Numeric{-2.5e13}.to_string(6) == "-25000000000000.000000",
        "[SHC-186] negativo-grande-idem-sinal-preservado (pré-fix medido '~-0.000000' colapsado)");
  // Bordas-measured-exatas do TSV-186 (d=6: teto=floor((2^64−1)/10^6)=18446744073709):
  check(Numeric{18446744073709.0}.to_string(6) == "18446744073709.000704",
        "[SHC-186 borda] x=teto-exato SEGUE-pelo-caminho-exato (produto+0.5 < 2^64): artefato-de-representação-"
        "double honesto-registrado-como-medido, NÃO-colapso");
  check(Numeric{18446744073711.0}.to_string(6) == "18446744073711.000000",
        "[SHC-186 borda] x=teto+2 (primeiro-u64-overflow-do-produto-medido) cai-na-reserva-documentada com "
        "dígito-verdadeiro — zero-silencioso-morto-na-fronteira-exata");
}

void shc186_guard_d18_e_drift_zero() {
  group("shc186_guard_d18_drift");
  check(Numeric{19.0}.to_string(18) == "19.000000000000000000",
        "[SHC-186] d=18: fronteira-|x|=19 (a-onde-a-mentira-começava-medida-'0.000...0') publica-o-verdadeiro");
  check(Numeric{18.0}.to_string(18) == "18.000000000000000000",
        "[SHC-186 d=18] interior-do-teto-segue-byte-idêntico-pré/pós-guarda");
  // NEGATIVO-drift-zero-no-que-NÃO-colapsa: magnitude-normal/marcadores/ablação-B2-intactos.
  check(format(approximate(Numeric{0.5})) == "~0.500000",
        "[SHC-186 drift-zero] ablação-B2-pin-intacto: '~0.500000' byte-idêntico (guard-nunca-dispara-aqui)");
  check(Numeric{1.0 / 3.0}.to_string(4) == "0.3333",
        "[SHC-186 drift-zero] to_string-normal-4-casas-segue-intocado");
  check(format(approximate(Numeric{-2.5})) == "~-2.500000",
        "[SHC-186 drift-zero] negativo-normal-segue-byte-idêntico-pré/pós-guarda (face-~-intacta)");
}

// HARDEN-s186 findings F-1 and F-2, kept in their own function so that every body of this file stays
// within the thirty-line hard cap; the asserted semantics are exactly those introduced by the pin
// commit (same checks, same expected strings, same execution order as before the split).
void shc186_canal_honesto_e_janela_2_pow_64() {
  group("shc186_canal_honesto_janela_arredondamento");
  // The '?'-visible reservation channel is already covered by the range-gate pin above; what is
  // pinned here is the magnitude route just below the exact-arithmetic ceiling, where a silent-zero
  // collapse would be a soundness defect. Finding F-1: the previous disjunction (`find("?") ||
  // size() > 4`) cannot fail for any output longer than four characters — including a hypothetical
  // "~0.000000" — so it was unfalsifiable. The expectation below is the exact measured string (probe
  // tmp/exec-batch-small1/out_probe_s186_batch.txt), hence any digit change, any truncation and any
  // silent zero fail this check.
  const Expression enorme = approximate(Numeric{1e30});   // beyond the u64 scale ceiling at d=6
  check(format(enorme) == "~1000000000000000019884624838656.000000",
        "[SHC-186 honest channel] extreme magnitude publishes its true digits (exact expected string)");
  // Pin added per finding F-2 (qa-s186 verdict): x = 18446744073709.55078125 is the double whose
  // scaled product |x| * 10^6 + 0.5 equals exactly 2^64, i.e. the rounding window that sits precisely
  // on the guard boundary. Measured under boundary sabotage variant A (the guard comparison
  // `>= kU64UpperExclusive` weakened to `>`): this input alone regresses to "0.000000"
  // (tmp/orch-integration/qa-s186/out_saba.txt) while the repository suite stayed green, which is the
  // gap this pin closes. Both faces of the same measurement are pinned (to_string and dump parity).
  check(Numeric{18446744073709.55}.to_string(6) == "18446744073709.550781",
        "[SHC-186 boundary rounding window] float product == 2^64 keeps its true digits (no silent zero)");
  check(format(approximate(Numeric{18446744073709.55})) == "~18446744073709.550781",
        "[SHC-186 boundary rounding window] approximation marker plus true digits (dump face parity)");
}

void test_nomes_de_diagnostico() {
  check(std::string(node_type_name(NodeType::Add)) == "add", "node_type_name estável");
  check(std::string(fn_kind_name(FnKind::Sin)) == "sin", "fn_kind_name estável");
  check(std::string(failure_kind_name(FailureKind::NotSupported)) != "", "failure tem diagnóstico");
  check(std::string(index_kind_name(IndexKind::Position)) != "", "index tem diagnóstico");
  check(std::string(order_result_name(OrderResult::Less)) != "", "order tem diagnóstico");
  check(symmath_version() != nullptr && *symmath_version() != '\0', "versão disponível para relatórios");
}

void test_ponteiros_estaveis() {
  // const char* de diagnóstico precisa ser válido além da chamada (static storage).
  const char* first = node_type_name(NodeType::Pow);
  const char* second = node_type_name(NodeType::Pow);
  check(first != nullptr && std::string(first) == std::string(second),
        "nomes são reconsultáveis sem realocação visível");
  check(fn_kind_of("NaoExiste") == FnKind::None, "nome fora do catálogo mapeia para None");
}

// --- DEC-52/SHC-073 · guard-no-dump: excedente de aridade nunca é descartado em silêncio ------
// Recusa-nomeada espelha a disciplina dos acessores complex_real_part/imaginary_part do mesmo
// módulo (não lê além do que o nó carrega). Esperados à mão [exact]: contrato-de-espécie fixa
// Pow/Derivative/RootOf/Complex == 2 operandos; bem-formado permanece byte-idêntico (drift-zero).
// O caso FALTA fora daqui de propósito: abort determinístico contratual derrubaria o runner —
// evidência medida por subprocesso isolado (tmp/exec-dec52/, PRE e POST).
void dec52_case_excedente_recusado() {
  group("dec52_guard_no_dump");
  check_dump(rebuild(NodeType::Pow, {X(), X(), X()}), "<pow-fora-de-arity:3>",
             "DEC-52/SHC-073: pow(x,x,x) excedente vira recusa-nomeada (antes: 'pow(x,x)' lossy)");
  check_dump(rebuild(NodeType::Derivative, {X(), list({number(1)}), X()}),
             "<derivative-fora-de-arity:3>",
             "DEC-52/SHC-073: derivative excedente vira recusa-nomeada (3º operando não some)");
  check_dump(rebuild(NodeType::RootOf, {pow(X(), 5), number(2), X()}),
             "<rootof-fora-de-arity:3>",
             "DEC-52/SHC-073: rootof excedente vira recusa-nomeada");
  check_dump(rebuild(NodeType::Complex, {number(1), number(2), number(3)}),
             "<complex-fora-de-arity:3>",
             "DEC-52/SHC-073: complex com 3 partes vira recusa-nomeada (antes: '1+2i' lossy)");
}

// Wrappers triviais BEM-FORMADOS: NÃO podem regredir — a guarda só toca o malformado.
void dec52_case_bem_formados_intactos() {
  group("dec52_wrappers_intactos");
  check_dump(pow(X(), 3), "pow(x,3)", "DEC-52: wrapper bem-formado pow intacto");
  check_dump(root_of(pow(X(), 5), 2), "rootof(pow(x,5),2)",
             "DEC-52: wrapper bem-formado rootof intacto");
  check_dump(derivative_term(X(), {1}), "derivative(x,list(1))",
             "DEC-52: wrapper bem-formado derivative intacto");
  check_dump(complex_number(number(3), number(-4)), "3-4i",
             "DEC-52: complexo bem-formado mantém notação legível");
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
  shc186_guard_d6_magnitudes_colapsadas();   // [SHC-186] guarda-de-escala d=6 + bordas-measured
  shc186_guard_d18_e_drift_zero();             // [SHC-186] d=18 fronteira + drift-zero(ablação-B2-intacta)
  shc186_canal_honesto_e_janela_2_pow_64();    // [HARDEN-s186 F-1/F-2] expectativa-exata + janela-2^64
  scenario("nomes_de_diagnostico", test_nomes_de_diagnostico);
  scenario("ponteiros_estaveis", test_ponteiros_estaveis);
  scenario("cpl07_denominador_preservado", cpl07_case_denominador_preservado);
  scenario("cpl07_borda_sem_leitor", cpl07_case_borda_sem_leitor);
  scenario("cpl07_controles_i_opaco", cpl07_case_controles_i_opaco);
  scenario("dec52_guard_no_dump", dec52_case_excedente_recusado);
  scenario("dec52_wrappers_intactos", dec52_case_bem_formados_intactos);
  return report("core-format valida");
}

SYM_MATH_REGISTER("core_format", "core", symmath_suite_core_format)
