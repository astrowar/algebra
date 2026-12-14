// Módulo engine-matching — VALORES DOURADOS do casamento estrutural de padrões REAL.
// Casamento nó-a-nó, ligações consistentes (repetição exige expr_equal), curinga guloso ___
// em sequências posicionais, predicados, alternativas/opcionais e MatchResult/format determinístico.
// Origem dos casos: C:/dev/algebra_old (expression_match_tests #1-#30 adaptados à API tipada;
// expression_match_200_tests PM-001..PM-100 na subset estrutural). Partitionado de
// engine-rewriting: matching (patterns.*) vs reescrita (rules/definitions) são contratos distintos.
#include "../harness.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression cf(std::initializer_list<Expression> args, const char* name = "f") {
  return custom_function(Identifier{name}, std::vector<Expression>(args));
}

Pattern positional(std::initializer_list<Pattern> parts, NodeType target = NodeType::Fn) {
  Pattern pattern;
  pattern.kind = PatternKind::OfType;
  pattern.target = target;
  pattern.parts.assign(parts.begin(), parts.end());
  return pattern;
}

PatternTest always_true() { return [](const Expression&) { return true; }; }

PatternTest positive_rational() {
  return [](const Expression& e) {
    const auto rational = e.try_rational();
    return rational && !rational->is_negative() && !rational->is_zero();
  };
}

void test_padroes_e_kinds() {
  check(std::string(pattern_kind_name(PatternKind::Any)) == "any", "kind do padrão é diagnosticável");
  const Pattern named = satisfying(NamedPredicate{Identifier{"pos"}, always_true()});
  const Pattern anonymous = satisfying(NamedPredicate{Identifier{}, always_true()});
  check(pattern_equality(named, anonymous) == PatternEquality::Indeterminate,
        "fecho sem identidade devolve Indeterminate");
  check(pattern_equality(named, named) != PatternEquality::Different,
        "padrão nomeado igual a ele próprio não é 'diferente'");
  check(std::string(pattern_equality_name(PatternEquality::Equal)) == "equal", "nome estável");
}

void test_igualdade_de_padrao() {
  check(pattern_equal(any(), any()), "padrões estruturais iguais comparam iguais");
  check(!pattern_equal(of_type(NodeType::Add), of_type(NodeType::Mul)), "alvos distintos são diferentes");
  const Identifier x{Identifier{"x"}};
  check(pattern_equal(variable(x), variable(Identifier{"x"})), "variável por identidade, não por ponteiro");
  check(!pattern_equal(variable(x), variable(Identifier{"y"})), "nomes diferentes não se confundem");
}

// --- Casamento nuclear: Any/OfType/Variable -----------------------------------
// Espelho da suíte velha S1/S2 (PM-001..PM-040), adaptada ao Pattern tipado.
void test_casamento_nuclear() {
  check(match(X(), any()), "any casa qualquer subárvore (PM-001 análogo)");
  check(!match(Expression(), any()), "ausência nunca casa: honestidade antes de palpite");
  check(match(N(0), of_type(NodeType::Rational)), "literal inteiro é Rational (PM-003 análogo)");
  check(!match(N(1), of_type(NodeType::Symbol)), "tipo errado não casa (PM-002 análogo)");
  check(match(add({X(), Y()}), of_type(NodeType::Add)), "soma casa Add (PM-008 análogo)");
  check(match(sin(X()), of_type(NodeType::Fn)), "função elementar casa Fn (PM-016 análogo)");
  check(!match(sin(X()), of_type(NodeType::Symbol)), "Fn ≠ Symbol (PM-017 análogo)");
  check(match(X(), variable(Identifier{"a"})), "variável casa símbolo (PM-021)");
  check(match(number(0) - X(), variable(Identifier{"a"})),
        "variável também captura compostos: -x vira add(0,mul(-1,x)) (PM-061)");
  check(match(constant("pi"), variable(Identifier{"a"})),
        "CONSTANT casa variável (decisão documentada: pi/e/i são subárvores plenas)");
  check(match(sqrt(N(2)), variable(Identifier{"a"})),
        "irracional simbólico sqrt(2)=pow(2,1/2) é capturável");
}

// --- Ligações: valor, ordem, repetição consistente vs divergente ---------------
void test_ligacoes_consistentes() {
  const Identifier a{Identifier{"a"}};
  const MatchResult result = match_with_bindings(add({X(), N(1)}), variable(a));
  check(result.matched() && result.has(a), "captura simples produce ligação (PM-023)");
  check(expr_equal(result.bound(a), add({X(), N(1)})), "ligação guarda a subárvore exata");
  check(format(result) == "{a->add(x,1)}", "format lista ligações na ordem de captura");
  check(!result.has(Identifier{"b"}) && result.bound(Identifier{"b"}).is_null(),
        "consulta ausente devolve ausência, não erro");

  // Repetição consistente: f(x,x) ~ f(a,a) vence (PM-027/MT-03).
  const Pattern repeat = positional({variable(a), variable(a)});
  check(match(cf({X(), X()}), repeat), "duas ocorrências iguais casam (PM-027)");
  check(!match(cf({X(), Y()}), repeat), "segunda ocorrência divergente derruba o casamento (PM-028)");

  // Semântica posicional estrita: aridade diferente não casa (PM-020/MT-07).
  check(!match(cf({X()}), positional({variable(a), variable(a)})), "aridade menor falha (MT-07)");
  check(!match(cf({X(), Y(), N(1)}), positional({variable(a), variable(a)})),
        "aridade maior falha sem curinga (MT-07 análogo)");

  // Ordem de captura preservada nas ligações.
  const Identifier b{Identifier{"b"}};
  const MatchResult ordered = match_with_bindings(cf({X(), Y()}), positional({variable(a), variable(b)}));
  check(ordered.bindings().size() == 2 && ordered.bindings()[0].first == a &&
            ordered.bindings()[1].first == b,
        "ordem das ligações segue a ordem posicional do padrão (MT-06)");
  check(expr_equal(ordered.bound(a), X()) && expr_equal(ordered.bound(b), Y()),
        "cada posição captura seu operando");
}

// --- Predicados: Conditional (guarda) e Satisfying -----------------------------
void test_predicados() {
  const Identifier a{Identifier{"a"}};
  const NamedPredicate pos{Identifier{"pos"}, positive_rational()};
  check(match(N(2), conditional(variable(a), pos)), "x_/;pred casa quando o guarda passa");
  check(!match(N(-3), conditional(variable(a), pos)), "guarda barrando => nenhuma correspondência");
  const MatchResult guarded = match_with_bindings(N(2), conditional(variable(a), pos));
  check(guarded.matched() && expr_equal(guarded.bound(a), N(2)),
        "guarda preserva a ligação da variável interna");
  check(match(N(5), satisfying(pos)), "?P evalua o predicado sobre o candidato");
  check(!match(X(), satisfying(pos)), "predicado falso recusa mesmo símbolo");
  Pattern silent;
  silent.kind = PatternKind::Satisfying;   // sem test: guarda ausente é recusa honesta
  check(!match(N(1), silent), "predicado ausente é guarda honesta: nunca casa");
  check(match_q(N(5), satisfying(pos)) == match(N(5), satisfying(pos)),
        "match_q compartilha a semântica de match (predicados incluídos)");
}

// --- Alternative e OptionalPart ------------------------------------------------
void test_alternativas_e_opcionais() {
  check(match(N(1), alternative({of_type(NodeType::Rational), of_type(NodeType::Symbol)})),
        "primeira branch casa (p1|p2)");
  check(match(X(), alternative({of_type(NodeType::Rational), of_type(NodeType::Symbol)})),
        "segunda branch casa quando a primeira falha");
  check(!match(add({X(), Y()}), alternative({of_type(NodeType::Rational), of_type(NodeType::Symbol)})),
        "nenhuma branch => unmatched honesto");

  // OptionalPart: inner que FALHA deixa o nome vincular ao fallback.
  const Identifier a{Identifier{"a"}};
  const Pattern guard_positive = conditional(variable(a), NamedPredicate{Identifier{"pos"}, positive_rational()});
  const MatchResult fell_back = match_with_bindings(N(-3), optional(guard_positive, N(9)));
  check(fell_back.matched() && expr_equal(fell_back.bound(a), N(9)),
        "p__:fallback vincula o fallback quando o inner falha");
  const MatchResult direct = match_with_bindings(N(2), optional(guard_positive, N(9)));
  check(direct.matched() && expr_equal(direct.bound(a), N(2)),
        "inner bem-sucedido mantém sua própria ligação, sem fallback");
  const MatchResult unnamed = match_with_bindings(X(), optional(of_type(NodeType::Rational), N(0)));
  check(unnamed.matched() && unnamed.bindings().empty(),
        "opcional sem nome casa sem fabricar vínculo espúrio");
}

// --- SequenceAny (___) guloso --------------------------------------------------
// Contrato: sozinho casa qualquer expressão; dentro de `parts` (padrão posicional)
// absorve o MÁXIMO de operandos remanescentes deixando o fixo posterior reservado.
void test_curinga_guloso() {
  check(match(X(), sequence_any()) && match(add({X(), Y()}), sequence_any()) &&
            match(Expression(), sequence_any()) == false,
        "___ sozinho: curinga pleno, mas ausência permanece fora");

  // f(a, ___, b) sobre os 4 elementos de uma lista: ___ come x,y... greedy pré-order.
  const Identifier a{Identifier{"a"}};
  const Identifier b{Identifier{"b"}};
  const Expression subject = list({X(), Y(), N(1), N(2)});
  const Pattern greedy = positional({variable(a), sequence_any(), variable(b)}, NodeType::List);
  const MatchResult result = match_with_bindings(subject, greedy);
  check(result.matched(), "curinga intermediário fecha a partição (lista de 4, fixos 2)");
  check(expr_equal(result.bound(a), X()), "fixo antes do ___ captura o primeiro operando");
  check(expr_equal(result.bound(b), N(2)), "fixo depois do ___ captura o ÚLTIMO: ___ foi guloso");

  // Guloso sob pressão: ___ deve devolver o suficiente para o fixo final casar.
  const Pattern tight = positional({variable(a), sequence_any(), variable(a)}, NodeType::List);
  check(match(list({X(), Y(), X()}), tight),
        "___ devolve o necessário: última posição reencontra a primeira ligação");
  check(!match(list({X(), Y(), N(1)}), tight),
        "sem forma de reconciliar a repetição => falha (disciplina PM-096)");

  // Aridade insuficiente para o fixo reservado depois do ___ => falha honesta.
  check(!match(list({X()}), greedy), "menos operands que o fixo exigido => unmatched");
}

// --- Determinismo do casamento (contrato C1) ----------------------------------
void test_determinismo_matching() {
  const MatchResult once = match_with_bindings(cf({X(), X()}), positional({variable(Identifier{"a"}), variable(Identifier{"a"})}));
  const MatchResult twice = match_with_bindings(cf({X(), X()}), positional({variable(Identifier{"a"}), variable(Identifier{"a"})}));
  check(once.matched() == twice.matched() && format(once) == format(twice),
        "casamento é determinístico e as ligações saem na mesma ordem");
}

// ---------------------------------------------------------------------------
// [COR-01/F2b] Distinguibilidade dos canais no casamento — contenido, não só bool.
// Dupla verificação: o canal que carrega a distinção é inspecionado E o contraste com
// rota alternativa prova reconhecimento correto da origem divergente.
// ---------------------------------------------------------------------------
namespace {

Expression sym_generated(const char* text) {
  return symbol(Identifier{text, Identifier::Origin::Generated});
}

Pattern repeated_user_x() {
  Pattern pattern;
  pattern.kind = PatternKind::Any;
  pattern.parts = {variable(Identifier{"x"}), variable(Identifier{"x"})};
  return pattern;
}

// (F) Bindings distinguem por ORIGEN: x(User) e x#-style(Generated) NÃO unificam sob o
// mesmo nome de padrão; a consistência de repetição exige expr_equal e os nós diferem.
void check_cor01_origin_bindings() {
  const Expression user_x = X();
  const Expression gen_x = sym_generated("x");
  check(match(add({user_x, user_x}), repeated_user_x()),
        "COR-01(F): repetição User+User casa (consistência estrutural)");
  check(!match(add({user_x, gen_x}), repeated_user_x()),
        "COR-01(F) adversarial: User+Generated NÃO unificam — recusa honesta, sem match silencioso");
  const MatchResult bindings =
      match_with_bindings(user_x, variable(Identifier{"x"}));
  check(bindings.matched() && bindings.bindings().size() == 1 &&
            !bindings.bindings()[0].first.generated(),
        "COR-01(F) conteúdo: a ligação carrega o Identifier com origin=User reconhecível");
}

// (A) Função custom vs fn nativa: canais existentes distinguem por conteúdo —
// fn_identity vazio⇔não-vacío, is_custom_function, custom_function_name.
void check_cor01_builtin_vs_custom_channels() {
  const Expression builtin = sin(X());
  const Expression defined = cf({X()}, "f");
  check(!is_custom_function(builtin) && is_custom_function(defined),
        "COR-01(A): is_custom_function distingue nativa de definida pelo usuário");
  check(custom_function_name(builtin).empty() &&
            std::string(custom_function_name(defined).text()) == "f",
        "COR-01(A) conteúdo: fn_identity vazio na nativa, 'f' na definida pelo usuário — canal explícito");
  const auto builtin_kind = builtin.try_fn_kind();
  const auto defined_kind = defined.try_fn_kind();
  check(builtin_kind && *builtin_kind == FnKind::Sin && defined_kind && *defined_kind == FnKind::None,
        "COR-01(A) conteúdo: try_fn_kind revela Sin vs None — kinds distintos, não ambíguos");
  EXPECT_REJECT(custom_function(Identifier{"sin"}, std::vector<Expression>{X()}),
                "COR-01(A): nome do catálogo recusado na fábrica — colisão nem nasce");
}

}  // namespace

void test_cor01_canais_distinguiveis() {
  check_cor01_origin_bindings();
  check_cor01_builtin_vs_custom_channels();
}

}  // namespace

static int symmath_suite_engine_matching() {
  std::cout << "SymMath " << symmath_version() << " — modulo engine-matching\n";
  scenario("padroes_e_kinds", test_padroes_e_kinds);
  scenario("igualdade_de_padrao", test_igualdade_de_padrao);
  scenario("casamento_nuclear", test_casamento_nuclear);
  scenario("ligacoes_consistentes", test_ligacoes_consistentes);
  scenario("predicados", test_predicados);
  scenario("alternativas_e_opcionais", test_alternativas_e_opcionais);
  scenario("curinga_guloso", test_curinga_guloso);
  scenario("determinismo_matching", test_determinismo_matching);
  scenario("cor01_canais_distinguiveis", test_cor01_canais_distinguiveis);
  return report("engine-matching valida");
}

SYM_MATH_REGISTER("engine_matching", "engine", symmath_suite_engine_matching)
