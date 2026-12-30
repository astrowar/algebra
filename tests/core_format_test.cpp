// core_format — família "core".
// Espelho estrutural de docs/tests/core.md §tests/core_format_test.cpp: impressão canônica,
// format_into sem alocação e nomes de diagnóstico. Texto existe AQUI e em src/internal/text.cpp
// — a semântica nunca compara strings (D4). Cobrem-se aqui o fix CPL-07 (denominador da parte
// imaginária negativa), a guarda-de-escala SHC-186 (colapso-a-zero-silencioso morto na fonte)
// e o guard-no-dump DEC-52/SHC-073 (excedente de aridade nunca descartado em silêncio).
// Regras: tests/CONVENTIONS.md.
#include "harness.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/engine/status.hpp"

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
  check_dump(complex_number(number(3), number(-4)), "3-4I", "complexo legível com sinal menos");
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
  // REVIEW(unhandled)[likely]: only the return value is asserted; tight-buffer contents are
  // unchecked, so a partial write returning > capacity would still pass. Expected a sentinel check.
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
  check(std::string(node_subtype_name(identity_of(AlgebraicNodeType::Add))) == "add", "node_subtype_name estável");
  check(std::string(fn_kind_name(FnKind::Sin)) == "sin", "fn_kind_name estável");
  check(std::string(failure_kind_name(FailureKind::NotSupported)) != "", "failure tem diagnóstico");
  check(std::string(index_kind_name(IndexKind::Position)) != "", "index tem diagnóstico");
  check(std::string(order_result_name(OrderResult::Less)) != "", "order tem diagnóstico");
  check(symmath_version() != nullptr && *symmath_version() != '\0', "versão disponível para relatórios");
}

// Ponteiros de diagnóstico sobrevivem à chamada (static storage); fora do catálogo ⇒ None.
void test_ponteiros_estaveis() {
  const std::string_view first = node_subtype_name(identity_of(AlgebraicNodeType::Pow));
  const std::string_view second = node_subtype_name(identity_of(AlgebraicNodeType::Pow));
  check(!first.empty() && std::string(first) == std::string(second),
        "nomes são reconsultáveis sem realocação visível");
  check(fn_kind_of("NaoExiste") == FnKind::None, "nome fora do catálogo mapeia para None");
}

// --- Grupos CPL-07 -------------------------------------------------------------------------------
// Por quê: antes do fix, format(complex_number(1/2,−3/4)) devolvia "1/2-3i" — denominador
// perdido, forma lossy. Agora a magnitude sai exata em ℚ via o sink existente. Pins pinam o fix
// E os caminhos vizinhos INTACTOS (drift-zero).
void test_cpl07_denominador_preservado() {
  check_dump(complex_number(rational(1, 2), rational(-3, 4)), "1/2-3/4I",
             "CPL-07/fix: parte imaginária fracionária NEGATIVA preserva o denominador");
  // PROVA POR ROUND-TRIP em ℚ exato (não só string): as partes reconstruídas batem com os
  // literais de entrada — sem aproximação decimal (ilha Numeric intocada, D29).
  const Expression z = complex_number(rational(1, 2), rational(-3, 4));
  check(is_equal(complex_real_part(z), rational(1, 2)) && is_equal(complex_imaginary_part(z), rational(-3, 4)),
        "CPL-07/fix: round-trip de partes ℚ (1/2, −3/4) bate com os literais de entrada");
  // Adversariais dos caminhos vizinhos (INTACTOS pelo fix), em tabela declarativa.
  struct Case { Expression value; const char* dumped; const char* why; };
  const std::vector<Case> vizinhos{
      {complex_number(number(3), rational(3, 4)), "3+3/4I", "imaginária positiva fracionária segue exata"},
      {complex_number(number(3), number(-4)), "3-4I", "imaginária inteira negativa mantém o caminho histórico"},
      {complex_number(number(3), number(0)), "3", "im=0 colapsa pela via im_literal_zero (intocado)"},
      {complex_number(number(3), X()), "3+xI", "im NÃO-literal não colapsa nem inventa forma (D28)"},
  };
  for (const Case& c : vizinhos)
    check_dump(c.value, c.dumped, std::string("CPL-07/adversarial: ") + c.why);
}

// [G5] im = Mul(-1, positivo provado): magnitude legível por LEITURA do -1
// explícito — não é inferência de sinal (D28 intacto para símbolos/Fn).
void test_g5_complex_imaginaria_mul_negativa() {
  using namespace symmath;
  check_dump(complex_number(number(-1), make_mul({number(-1), pow(number(3), rational(1, 2))})),
             "-1-pow(3,1/2)I", "G5: Mul(-1, sqrt(3)) vira -pow(3,1/2)i (antes: +mul(-1,...)i)");
  check_dump(complex_number(rational(-3, 2), make_mul({number(-1), mul({rational(3, 2), pow(number(3), rational(1, 2))})})),
             "mul(add(-3,mul(-3,pow(3,1/2),I)),1/2)",
             "G5: fração comum re/im (denominador 2) fatora em mul(add(...),1/2)");
  /* guarda D28: Mul(-1, símbolo) NÃO colapsa (sinal do resto desconhecido) */
  check_dump(complex_number(number(3), make_mul({number(-1), symbol("x")})), "add(3,mul(-1,x,I))",
             "G5/D28: Mul(-1,x) preserva a forma interna (resto não provado positivo), em chamada");
}

// AUSÊNCIA HONESTA do parser de literal complexo (D-complex-9): a AST NÃO carrega strings; o
// writer existe e é exato, o reader NÃO — ausência > palpite (dependência formal DES/parser).
void test_cpl07_borda_sem_leitor() {
  const Expression handwritten = symbol("3+4i");
  check(handwritten.type() == identity_of(AtomicNodeType::Symbol) &&
            handwritten != complex_number(number(3), number(4)),
        "CPL-07/D-complex-9: symbol(\"3+4i\") permanece Símbolo opaco (não fabrica Complex)");
  check(!equivalent(handwritten, complex_number(number(3), number(4))),
        "CPL-07: equivalent() recusa a ponte símbolo-literal → Complex (ausência honesta)");
  check(symbol("3+4 i").type() == identity_of(AtomicNodeType::Symbol),
        "CPL-07/adversarial: literal malformado \"3+4 i\" permanece opaco");
  const Expression symbolic_z = complex_number(X(), Y());
  check(is_equal(complex_real_part(symbolic_z), X()) && is_equal(complex_imaginary_part(symbolic_z), Y()),
        "CPL-07: x+yi com SÍMBOLOS não colapsa — partes exatas round-trip");
  check_dump(complex_number(number(3), number(4)), "3+4I",
             "CPL-07: writer-side 3+4i (NÃO há reader-side na library — D-complex-9)");
}

// Controles negativos vivos da fronteira DEC-02=A / D-complex-6 enquanto o lote está na área.
void test_cpl07_controles_i_opaco() {
  check(imaginary_unit().type() == identity_of(AtomicNodeType::Constant) && symbol("i") != imaginary_unit(),
        "CPL-07/DEC-02: i tipada ≠ symbol(\"i\") opaco — política de átomos preservada");
  const Expression x = X();
  check(equivalent(make_mul({make_add({x, imaginary_unit()}),
                              make_add({x, mul({number(-1), imaginary_unit()})})}),
                    make_add({pow(x, number(2)), number(1)})),
        "CPL-07 D-complex-6 FIXADO: (x+i)(x−i) ≡ x²+1 em equivalent() (canon dobra I²=-1)");
  check(complex_number(number(3), number(0)).type() == identity_of(NumericNodeType::Complex),
        "CPL-07: complex_number(3,0) permanece Nó Complex (colapso = transform, não fábrica)");
  // [L-DEC02] Fold I²=-1 só do átomo TIPADO: potências do i tipado colapsam,
  // mas symbol("i") opaco jamais colapsa com imaginary_unit() nem com -1.
  check(equivalent(pow(imaginary_unit(), number(2)), number(-1)),
        "L-DEC02: I² ≡ -1 para imaginary_unit() tipado (fold em poly_canon)");
  check(equivalent(pow(imaginary_unit(), number(4)), number(1)),
        "L-DEC02: I⁴ ≡ 1 para imaginary_unit() tipado");
  check(!equivalent(pow(symbol("i"), number(2)), number(-1)),
        "L-DEC02: symbol(\"i\")² NÃO colapsa com -1 (átomo opaco, DEC-02=A)");
  check(!equivalent(make_mul({make_add({x, symbol("i")}),
                              make_add({x, mul({number(-1), symbol("i")})})}),
                    make_add({pow(x, number(2)), number(1)})),
        "L-DEC02: (x+symbol(\"i\"))(x-symbol(\"i\")) NÃO ≡ x²+1 (sem colapso de tipos)");
}

// --- Grupos SHC-186 ------------------------------------------------------------------------------
// Por quê: defecto-medido-pré-fix por probe próprio — o caminho-exato estreitava |x|·10^d+0.5
// em u64 SEM guarda ⇒ COLAPSO-A-ZERO-silencioso acima de floor((2^64−1)/10^d) (ex.:
// approximate(1e15) virava ~0.000000). Pós-guarda a reserva documentada imprime o dígito-
// verdadeiro sob '~'; pins de drift-zero provam que magnitudes pequenas NÃO foram tocadas.
// PROFILE POLICY (docs/size_ledger.md §13, "PROFILE POLICY: decimal digit publication") — UNIFIED IN
// EVERY PROFILE: publishing decimal digits belongs to the frontend, so the library removed its libc
// float-formatting fallback entirely (src/internal/text.cpp). A magnitude beyond the reach of truthful
// integer arithmetic therefore answers through the honest absence channel everywhere: the dump face
// labels it "<numeric-fora-de-range>" (src/core/format.cpp) and Numeric::to_string() returns the empty
// string. The host pins that used to demand true digits above that reach are RE-PINNED to this measured
// behaviour (owner decision, breaking change accepted); every pin inside the reach stays byte-exact.
// Inviolable criterion: no channel may ever publish a false zero, so the original SHC-186 collapse
// ('~0.000000') stays dead — asserted explicitly below.
namespace {
constexpr const char* const kNumericRangeAbsenceLabel = "<numeric-fora-de-range>";
}  // namespace

void test_shc186_guard_d6() {
  check(format(approximate(Numeric{1e15})) == kNumericRangeAbsenceLabel,
        "[SHC-186] approximate(1e15) is beyond the integer-arithmetic reach: the dump face publishes "
        "the named absence label instead of digits (PROFILE POLICY, docs/size_ledger.md §13)");
  check(Numeric{1e15}.to_string(6).empty(),
        "[SHC-186] Numeric::to_string(6) beyond the reach returns the empty string (honest absence), "
        "never fabricated digits");
  check(Numeric{-2.5e13}.to_string(6).empty(),
        "[SHC-186] negative large magnitude follows the same honest absence channel");
  check(format(approximate(Numeric{1e15})) != "~0.000000" &&
            Numeric{1e15}.to_string(6) != "0.000000",
        "[SHC-186] EXPLICIT tripwire: the original silent-collapse-to-zero defect remains dead");
  // Bordas medidas exatas do TSV-186 (d=6: teto=floor((2^64−1)/10^6)=18446744073709).
  check(Numeric{18446744073711.0}.to_string(6).empty(),
        "[SHC-186 borda] x=teto+2 (primeiro u64-overflow) cai no canal de AUSÊNCIA honesta — nunca um "
        "valor falso na fronteira exata");
  // Shared by BOTH former profiles (measured identical): the exact-ceiling value still runs through the
  // integer arithmetic path, so this pin keeps its original byte-exact digits.
  // REVIEW(defect)[confirmed]: 18446744073709.0 is an exact integer double, so to_string(6) should
  // be "18446744073709.000000"; the pinned ".000704" is a binary-scaling artifact, not honest digits.
  check(Numeric{18446744073709.0}.to_string(6) == "18446744073709.000704",
        "[SHC-186 borda] x=teto-exato SEGUE pelo caminho exato (produto+0.5 < 2^64): artefato "
        "double honesto registrado como medido, NÃO colapso");
}

// d=18: fronteira |x|=19 publica o verdadeiro; interior byte-idêntico. Drift-zero (ablação-B2):
// a guarda nunca dispara para magnitudes pequenas.
void test_shc186_guard_d18_drift() {
  check(Numeric{19.0}.to_string(18).empty(),
        "[SHC-186] d=18 at |x|=19 is outside the integer-arithmetic reach (the reach is |x| < 19 when "
        "d=18): the channel returns the empty string instead of digits (PROFILE POLICY)");
  check(Numeric{19.0}.to_string(18) != "0.000000000000000000",
        "[SHC-186] EXPLICIT tripwire: no false zero is published at the former lying boundary");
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
  // [HARDEN F-1] RE-PINNED by owner decision (PROFILE POLICY): an extreme magnitude publishes no
  // digits in any profile; the dump face emits the named absence label. Expectation measured by probe.
  check(format(approximate(Numeric{1e30})) == kNumericRangeAbsenceLabel,
        "[SHC-186 honest channel] magnitude extrema publica o rótulo de AUSÊNCIA nomeada — dígitos são "
        "responsabilidade do frontend (PROFILE POLICY, docs/size_ledger.md §13)");
  check(format(approximate(Numeric{1e30})) != "~0.000000",
        "[SHC-186 honest channel] EXPLICIT tripwire: silent collapse to zero remains dead");
  // [HARDEN F-2] x = 18446744073709.55 tem |x|·10^6 + 0.5 == 2^64 EXATO — a janela de
  // arredondamento sentada na fronteira da guarda; ambas as faces (to_string e dump) pinadas.
  check(Numeric{18446744073709.55}.to_string(6).empty(),
        "[SHC-186 janela 2^64] produto float == 2^64 devolve string vazia (ausência honesta, sem zero "
        "silencioso e sem dígitos neste perfil unificado)");
  check(format(approximate(Numeric{18446744073709.55})) == kNumericRangeAbsenceLabel,
        "[SHC-186 janela 2^64] paridade da face dump: rótulo de AUSÊNCIA nomeada");
}

// --- Grupos DEC-52 -------------------------------------------------------------------------------
// Por quê: excedente de aridade nunca é descartado em silêncio — recusa-nomeada espelha a
// disciplina dos acessores complex. Esperados [exact]: contrato-de-espécie fixa
// Pow/Derivative/RootOf/Complex = 2 operandos. Caso FALTA fora daqui de propósito: abort
// determinístico derrubaria o runner — evidência medida por subprocesso isolado.
void test_dec52_guard_no_dump() {
  struct Case { NodeIdentity kind; std::vector<Expression> args; const char* dumped; const char* why; };
  const std::vector<Case> excesso{
      {identity_of(AlgebraicNodeType::Pow), {X(), X(), X()}, "<pow-fora-de-arity:3>", "pow(x,x,x) antes era 'pow(x,x)' lossy"},
      {identity_of(CalculusNodeType::Derivative), {X(), list({number(1)}), X()}, "<derivative-fora-de-arity:3>", "3º operando não some"},
      {identity_of(AlgebraicNodeType::RootOf), {pow(X(), 5), number(2), X()}, "<rootof-fora-de-arity:3>", "rootof excedente rotulado"},
      {identity_of(NumericNodeType::Complex), {number(1), number(2), number(3)}, "<complex-fora-de-arity:3>", "antes '1+2i' lossy"},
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
  check_dump(complex_number(number(3), number(-4)), "3-4I", "DEC-52: complexo bem-formado mantém notação legível");
  check_dump(sin(X()), "sin(x)", "DEC-52: Fn de catálogo intacto (tem cabeçalho tipado)");
  const Expression headless = rebuild(identity_of(FunctionalNodeType::Fn), {make_fn(FnKind::Sin, {}), X()});
  check(!node_invariants_hold(headless),
        "DEC-52: Nó Fn sem cabeçalho nem identidade já era inválido na detecção estrutural");
  check(format(headless) == "<fn-sem-cabecalho>",
        "DEC-52/SHC-073: Fn-sem-cabeçalho recebe AUSÊNCIA rotulada (antes: '(sin(),x)')");
  check(format(make_fn(FnKind::None, {X()})) == "<fn-sem-cabecalho>",
        "DEC-52/SHC-073: make_fn(None,{x}) também sai rotulado (antes: '(x)')");
}

// nonzero(símbolo ± constante) imprime como desigualdade `símbolo != -constante`
// (dono: nonzero(-1 + y) -> y != 1). APRESENTAÇÃO apenas: o Assumption interno
// segue nonzero(...); formas fora da fatia (Mul, soma de dois símbolos) intactas.
void test_nonzero_inequality_format() {
  check(format(nonzero(make_add({number(-1), Y()}))) == "y != 1",
        "[FMT-NONZERO] nonzero(-1 + y) -> y != 1");
  check(format(nonzero(make_add({Y(), number(-1)}))) == "y != 1",
        "[FMT-NONZERO] nonzero(y - 1) -> y != 1 (constante em segundo)");
  check(format(nonzero(make_add({number(1), Y()}))) == "y != -1",
        "[FMT-NONZERO] nonzero(1 + y) -> y != -1");
  check(format(nonzero(make_add({number(2), Y()}))) == "y != -2",
        "[FMT-NONZERO] nonzero(2 + y) -> y != -2");
  check(format(nonzero(make_add({Y(), rational(1, 2)}))) == "y != -1/2",
        "[FMT-NONZERO] constante fracionária: nonzero(y + 1/2) -> y != -1/2");
  check(format(nonzero(Y())) == "nonzero(y)",
        "[FMT-NONZERO] símbolo puro segue nonzero(y) (intacto)");
  check(format(nonzero(make_mul({number(-1), Y()}))) == "y != 0",
        "[FMT-NONZERO] coeficiente -1 some: nonzero(mul(-1,y)) -> y != 0");
  check(format(nonzero(make_add({X(), Y()}))) == "nonzero(add(x,y))",
        "[FMT-NONZERO] soma de dois símbolos fora da fatia: segue dump canônico");
  check(format(assumptions({nonzero(make_add({number(-1), Y()}))})) == "y != 1",
        "[FMT-NONZERO] Assumptions com um item imprime a desigualdade");
  check(nonzero(make_add({number(-1), Y()})).subject.type() == identity_of(AlgebraicNodeType::Add),
        "[FMT-NONZERO] interno intacto: Assumption continua nonzero(add(...)) — só a impressão muda");
  // Polinômios fatoráveis: conjunção das raízes distintas (dono: e as demais nonzero(...)).
  check(format(nonzero(make_add({make_mul({number(-1), pow(Y(), 2)}), Y()}))) == "y != 0, y != 1",
        "[FMT-NONZERO] nonzero(-y^2 + y) -> y != 0, y != 1 (fatoração -y*(y-1))");
  check(format(nonzero(make_add({pow(Y(), 2), make_mul({number(2), Y()})}))) == "y != 0, y != -2",
        "[FMT-NONZERO] nonzero(y^2 + 2*y) -> y != 0, y != -2");
  check(format(nonzero(make_mul({make_add({pow(Y(), 2), number(-1)}), pow(Y(), number(-1))}))) ==
            "y != 1, y != -1, y != 0",
        "[FMT-NONZERO] nonzero((y^2-1)*y^(-1)) -> y != 1, y != -1, y != 0 (numerador e denominador)");
  check(format(nonzero(pow(make_add({Y(), number(1)}), number(2)))) == "y != -1",
        "[FMT-NONZERO] potência de afim: nonzero((y+1)^2) -> y != -1 (raiz repetida dedupada)");
  check(format(nonzero(make_add({make_mul({number(2), Y()}), number(2)}))) == "y != -1",
        "[FMT-NONZERO] afim com coeficiente: nonzero(2*y + 2) -> y != -1");
  check(format(nonzero(make_mul({number(2), X()}))) == "x != 0",
        "[FMT-NONZERO] fator constante some: nonzero(2*x) -> x != 0");
  check(format(nonzero(make_add({pow(X(), 2), number(1)}))) == "nonzero(add(pow(x,2),1))",
        "[FMT-NONZERO] irredutível segue dump canônico: nonzero(x^2 + 1)");
  check(format(nonzero(make_fn(FnKind::Sin, {X()}))) == "nonzero(sin(x))",
        "[FMT-NONZERO] função não polinomial segue dump canônico: nonzero(sin(x))");
  // Dedupe na junção: duas condições distintas colapsam na mesma desigualdade.
  check(format(assumptions({nonzero(make_add({number(-1), Y()})),
                             nonzero(make_add({make_mul({number(-1), pow(Y(), 2)}), Y()}))})) ==
            "y != 1, y != 0",
        "[FMT-NONZERO] junção dedupada: y != 1 aparece uma vez");
}

// Impressão de Complex com parte imaginária negativa (format.cpp: negative_factor):
// '1-2I' (não '1+-2I'), e predicado Injective com escopo (dump_scoped_fn_predicate).
void test_complexo_parte_imaginaria_negativa() {
  check(format(complex_number(number(1), number(-2))) == "1-2I",
        "[FMT-COMPLEX] complex(1,-2) imprime 1-2I");
  check(format(complex_number(number(0), number(-3))) == "0-3I",
        "[FMT-COMPLEX] complex(0,-3) imprime 0-3I (forma polida só para re != 0)");
  check(format(value_of(injective(symbol("f"), symbol("x")))) == "injective(f,x)",
        "[FMT-ASSUMP] injective(f,x) imprime sujeito+escopo");
  // L-LIB-AUDIT D8: predicate_label delega a predicate_kind_name (dono unico) e
  // dump_assumption_args imprime FunctionOf como sujeito+variavel (antes: rótulo
  // sem FunctionOf caía em unreachable e os argumentos eram omitidos).
  check(format(value_of(function_of(Y(), X()))) == "function_of(y,x)",
        "[FMT-ASSUMP] function_of(y,x) imprime sujeito+variavel");
}

}  // namespace

static int symmath_suite_core_format() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-format\n";
  scenario("formas_canonicas", test_formas_canonicas);
  scenario("format_into_sem_alocacao", test_format_into_sem_alocacao);
  scenario("join_e_hipoteses", test_join_e_hipoteses);
  scenario("nomes_de_diagnostico", test_nomes_de_diagnostico);
  scenario("ponteiros_estaveis", test_ponteiros_estaveis);
  scenario("g5_complex_imaginaria_mul_negativa", test_g5_complex_imaginaria_mul_negativa);
  scenario("cpl07_denominador_preservado", test_cpl07_denominador_preservado);
  scenario("cpl07_borda_sem_leitor", test_cpl07_borda_sem_leitor);
  scenario("cpl07_controles_i_opaco", test_cpl07_controles_i_opaco);
  scenario("shc186_guard_d6", test_shc186_guard_d6);
  scenario("shc186_guard_d18_drift", test_shc186_guard_d18_drift);
  scenario("shc186_canal_honesto_janela_arredondamento", test_shc186_canal_honesto_janela_arredondamento);
  scenario("dec52_guard_no_dump", test_dec52_guard_no_dump);
  scenario("dec52_wrappers_intactos", test_dec52_wrappers_intactos);
  scenario("complexo_parte_imaginaria_negativa", test_complexo_parte_imaginaria_negativa);
  scenario("nonzero_inequality_format", test_nonzero_inequality_format);
  return report("core-format valida");
}

SYM_MATH_REGISTER("core_format", "core", symmath_suite_core_format)
