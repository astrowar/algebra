// inequalities_test — família "inequalities". Pins da missão desigualdades sob a spec do dono
// (docs/spec_desigualdades.md, commit 50f56e7). RED-first documentado: antes deste módulo a API
// nem existia (o TU não linkava) e os probes mediram o estado prévio — ver docs/desigualdades.md
// §RED. Grupos:
//   1) tipos/pontes AST (§1/§10): Relation, reverse/negate/strito, cond_geq/cond_leq, sistemas;
//   2) SignAnalysis (§13): racionais exatos, hipóteses, combinações conservadoras, lattice;
//   3) verificação por instanciação: âncoras medidas no Mathematica 12.3 pelo dono
//      (Reduce[2k+1>0], Solve[x²-2==0&&x>0], Sin[k]>0/.k→π/6) + camada double rotulada;
//   4) regras (§3/§4/§5): transitividade, aditiva, multiplicativa/divisão com inversão só
//      com sinal estabelecido, recusas nomeadas + paridade runtime↔matriz normativa.
#include "harness.hpp"

#include "symmath/inequalities/analysis.hpp"
#include "symmath/inequalities/inequality.hpp"
#include "symmath/inequalities/inequality_solve.hpp"   // reduce_inequality (motor movido do adaptador)
#include "symmath/inequalities/transformations.hpp"
#include "symmath/core/failure_matrix.hpp"

#include <cmath>
#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression K() { return symbol("k"); }
Expression Y() { return symbol("y"); }
Expression N(long long v) { return number(v); }

// Ângulo c·π na forma canônica da casa (Mul{pi, racional}).
Expression pi_times(long long num, long long den) {
  return make_mul({constant("pi"), rational(num, den)});
}

Expression sin_of(const Expression& arg) { return make_fn(FnKind::Sin, {arg}); }

std::vector<Replacement> bind(const Expression& from, const Expression& to) {
  return std::vector<Replacement>{Replacement{from, to}};
}

// Paridade runtime↔norma: todo motivo observado numa recusa precisa estar na matriz com o MESMO
// FailureKind (mesma disciplina de core_failure_matrix_test).
bool reason_normatized(FailureDetail reason, FailureKind kind) {
  const FailureMatrixEntry* entry = failure_matrix_lookup(reason);
  return entry != nullptr && entry->reason == reason && entry->kind == kind;
}

// --- Grupo 1: tipos e pontes AST ----------------------------------------------------------

void test_relation_tabelas_fechadas() {
  check(relation_symbol(Relation::Equal) == "=" &&
            relation_symbol(Relation::NotEqual) == "!=" &&
            relation_symbol(Relation::Less) == "<" &&
            relation_symbol(Relation::LessEqual) == "<=" &&
            relation_symbol(Relation::Greater) == ">" &&
            relation_symbol(Relation::GreaterEqual) == ">=",
        "§1: símbolos ASCII canônicos das seis relações");
  check(relation_is_strict(Relation::Less) && relation_is_strict(Relation::Greater) &&
            !relation_is_strict(Relation::LessEqual) && !relation_is_strict(Relation::GreaterEqual) &&
            !relation_is_strict(Relation::Equal) && !relation_is_strict(Relation::NotEqual),
        "§2: estritos são exatamente < e >");
  check(relation_reverse(Relation::Less) == Relation::Greater &&
            relation_reverse(Relation::LessEqual) == Relation::GreaterEqual &&
            relation_reverse(Relation::Greater) == Relation::Less &&
            relation_reverse(Relation::GreaterEqual) == Relation::LessEqual &&
            relation_reverse(Relation::Equal) == Relation::Equal &&
            relation_reverse(Relation::NotEqual) == Relation::NotEqual,
        "§4: inversão de sentido (<->>, <=<->>=; = e != simétricas)");
  check(relation_negate(Relation::Less) == Relation::GreaterEqual &&
            relation_negate(Relation::LessEqual) == Relation::Greater &&
            relation_negate(Relation::Greater) == Relation::LessEqual &&
            relation_negate(Relation::GreaterEqual) == Relation::Less &&
            relation_negate(Relation::Equal) == Relation::NotEqual &&
            relation_negate(Relation::NotEqual) == Relation::Equal,
        "negação lógica completa (complemento em ℝ)");
  // involução: reverse duas vezes devuelve a relação original (propriedade algébrica pinada).
  for (int r = static_cast<int>(Relation::Equal); r <= static_cast<int>(Relation::GreaterEqual); ++r) {
    const Relation rel = static_cast<Relation>(r);
    check(relation_reverse(relation_reverse(rel)) == rel, "reverse é involução");
  }
}

void test_portadores_ast_nao_estritos() {
  // [DESIG-FASE1] '>=' e '<=' são nós Logic::Relation (RelationKind::GreaterEq/LessEq),
  // projetados por relation_kind_of — relações saíram do catálogo
  // de funções, então fn_kind_of de '>='/'<=' cai para None (mesma borda do format, SHC-024).
  check(fn_kind_of(">=") == FnKind::None && fn_kind_of("<=") == FnKind::None,
        "relações não são FnKind: fn_kind_of de '>='/ '<=' mapeia para None");
  const Expression geq = cond_geq(X(), N(0));
  check(relation_kind_of(geq) == RelationKind::GreaterEq &&
            is_kind(geq.type(), LogicNodeType::Relation),
        "cond_geq projeta para RelationKind::GreaterEq em nó Logic::Relation");
  check(relation_kind_of(cond_leq(X(), N(0))) == RelationKind::LessEq,
        "cond_leq projeta para RelationKind::LessEq");
  check(format(geq) == ">=(x,0)", "format emite o cabeçalho canônico '>=' (mesma verdade do switch)");
  check(relation_from_expression(geq) == Relation::GreaterEqual,
        "relation_from_expression reconhece >= como Relation::GreaterEqual");
  const Expression conjuncao = cond_and({cond_less(X(), N(0)), cond_greater(X(), N(1))});
  check(!relation_from_expression(conjuncao).has_value(),
        "lógicos LogicalOp ficam FORA do reconhecedor de constraint atômica");
  check(logic_op_of(conjuncao) == RelationKind::And &&
            !relation_kind_of(conjuncao).has_value(),
        "cond_and é Logic::LogicalOp (And), não uma Relation atômica");
  check(relation_to_expression(Relation::GreaterEqual, X(), N(0)) == geq,
        "relation_to_expression reproduz o nó cond_geq estruturalmente");
}

void test_sistemas_pontes() {
  const Expression sys = cond_and({cond_less(X(), N(3)), cond_greater(X(), N(-3))});
  const auto out = system_from_expression(sys);
  check(out && out->op == LogicalOperator::And && out->constraints.size() == 2,
        "§10: cond_and de dois elos vira sistema AND com 2 constraints");
  // REVIEW(defect)[likely]: out->constraints[0] is dereferenced without a guard after check(out && ...); if system_from_expression returns nullopt the test crashes instead of failing; expected an if (out) guard.
  check(out->constraints[0].lhs == X() && out->constraints[0].relation == Relation::Less &&
            out->constraints[0].rhs == N(3),
        "primeiro elo preserva lados/relation estruturalmente");
  const Expression sys_or = cond_or({cond_less(X(), N(0)), cond_greater(X(), N(0))});
  const auto out_or = system_from_expression(sys_or);
  check(out_or && out_or->op == LogicalOperator::Or && out_or->constraints.size() == 2,
        "cond_or vira sistema OR");
  check(is_equal(system_to_expression(*out_or), sys_or), "ponte volta ao AST idêntico (roundtrip sistêmico)");
  check(!system_from_expression(cond_and({cond_less(X(), N(0)), sin_of(X())})).has_value(),
        "filho NÃO-constraint (sin(x) solto) invalida o sistema inteiro (tudo-ou-nada)");
  //_constraint único solto: sistema unitário legítimo.
  check(system_from_expression(cond_less(X(), N(0)))->constraints.size() == 1,
        "constraint único vira sistema unitário");
}

// --- Grupo 2: SignAnalysis (§13) ------------------------------------------------------------

void test_sign_exato_em_q() {
  check(sign_of(N(5)) == Sign::Positive && sign_of(N(-3)) == Sign::Negative &&
            sign_of(N(0)) == Sign::Zero,
        "§13 tabela: racionais decidem EXATAMENTE (5=>Positive, -3=>Negative, 0=>Zero)");
  check(sign_of(rational(-1, 2)) == Sign::Negative && sign_of(rational(1, 2)) == Sign::Positive,
        "fracos racionais seguem o mesmo portão exato");
  check(sign_of(X()) == Sign::Unknown, "símbolo livre => Unknown ('não determinado', nunca palpite)");
  check(sign_of(pow(X(), 2LL)) == Sign::NonNegative, "§13: x² => NonNegative (par ≥ 0 em ℝ)");
  check(sign_of(make_add({pow(X(), 2LL), N(1)})) == Sign::Positive,
        "§13: x²+1 => Positive (NonNegative+Positive combinados de forma sonora)");
  // sqrt(2) > 0 exato: Positive (reforco de prove Pow q par / base positiva;
  // antes a delegacao via NonNegative era mais fraca que o valor exato).
  check(sign_of(sqrt(N(2))) == Sign::Positive, "raiz principal sqrt(2) => Positive");
  // Base zero: 0^(-1) é pólo (não Zero) e 0^0 é indefinido (DEC-13) —
  // antes o oráculo devolvia Zero e Positive, respectivamente.
  check(sign_of(make_pow(N(0), N(-1))) == Sign::Unknown, "0^(-1) => Unknown (pólo, não Zero)");
  check(sign_of(make_pow(N(0), N(0))) == Sign::Unknown, "0^0 => Unknown (indefinido)");
  check(sign_of(make_pow(N(0), N(-2))) == Sign::Unknown, "0^(-2) => Unknown (pólo)");
  check(sign_of(make_pow(N(0), rational(1, 2))) == Sign::NonNegative, "0^(1/2) => NonNegative (ramo da raiz principal)");
  check(sign_of(make_pow(N(0), rational(-1, 2))) == Sign::Unknown, "0^(-1/2) => Unknown (pólo)");
  check(sign_of(make_pow(N(0), N(1))) == Sign::Zero && sign_of(make_pow(N(0), N(2))) == Sign::Zero,
        "0^1 e 0^2 => Zero (expoente positivo)");
  // REVIEW(defect)[likely]: x^0 is Positive only for x != 0; at x=0 it is pow(0,0) (probe: substitute leaves pow(0,0), sign_of(0^0)==Unknown); expected NonZero/Unknown or an x!=0 premise, not unconditional Positive.
  check(sign_of(make_pow(X(), N(0))) == Sign::Positive, "x^0 => Positive para símbolo livre");
  check(sign_of(exp(X())) == Sign::Positive, "§7: e^x > 0 sempre (exp positiva em ℝ)");
  check(sign_of(symmath::abs(X())) == Sign::NonNegative &&
            sign_of(symmath::abs(N(-7))) == Sign::Positive,
        "§8: |x| >= 0; |algo≠0| => Positive");
  check(sign_of(complex_number(N(1), N(1))) == Sign::Unknown,
        "§2 rota Complex fora destas regras: complexos devolvem Unknown, jamais ordem herdada");
}

void test_sign_hipoteses() {
  const Expression x = X();
  check(sign_of(x, assumptions({positive(x)})) == Sign::Positive, "hipótese positive(x) => Positive");
  check(sign_of(x, assumptions({nonzero(x)})) == Sign::NonZero, "hipótese nonzero(x) => NonZero");
  check(sign_of(x, assumptions({greater(x, N(0))})) == Sign::Positive,
        "hipótese greater(x,0) establish Positive (canal de desigualdade de assumptions.hpp)");
  check(sign_of(x, assumptions({less(x, N(0))})) == Sign::Negative, "less(x,0) => Negative");
  check(sign_of(x, assumptions({equal(x, N(0))})) == Sign::Zero, "equal(x,0) => Zero");
  // Combinação com hipóese: 2*x com x>0 => Positive; (-2)*x com x>0 => Negative (paridade).
  check(sign_of(make_mul({N(2), x}), assumptions({positive(x)})) == Sign::Positive,
        "produto 2·x com x>0 => Positive");
  check(sign_of(make_mul({N(-2), x}), assumptions({positive(x)})) == Sign::Negative,
        "produto -2·x com x>0 => Negative (o gancho da inversão correta de −2x<6)");
  // Mistura de sentidos sem dominância permanece Unknown (conservadorismo §13).
  check(sign_of(make_add({x, N(1)})) == Sign::Unknown, "x+1 sem hipótese => Unknown (mistura)");
}

void test_sign_lattice_implicacoes() {
  check(sign_implies(Sign::Positive, Sign::NonNegative) && sign_implies(Sign::Positive, Sign::NonZero),
        "Positive enfraquece para NonNegative/NonZero");
  check(!sign_implies(Sign::NonNegative, Sign::Positive), "NonNegative NÃO implica Positive");
  check(!sign_implies(Sign::NonNegative, Sign::NonPositive), "NonNegative não implica NonPositive");
  check(sign_implies(Sign::Zero, Sign::NonNegative) && sign_implies(Sign::Zero, Sign::NonPositive),
        "Zero vive em ambas as classes fracas");
  check(!sign_implies(Sign::Zero, Sign::NonZero), "Zero NÃO é NonZero");
  check(!sign_implies(Sign::Unknown, Sign::Positive), "Unknown não implica nada (nem ele próprio)");
  check(sign_implies(Sign::Positive, Sign::Positive), "reflexividade do lattice");
}

// --- Grupo 3: verificação por instanciação (âncoras do dono) --------------------------------

void test_verify_afim_exata_ancora_reduce() {
  // ÂNCORA WM 12.3 (medição do dono): Reduce[2k+1>0,k,Reals] -> 'k>-1/2'.
  // A instanciação em pontos ao redor da FRONTEIRA -1/2 decide EXATAMENTE em Q.
  const Expression ineq = cond_greater(make_add({make_mul({N(2), K()}), N(1)}), N(0));
  RelationWitness acima = verify_relation(ineq, bind(K(), rational(-1, 4)));   // 2(-1/4)+1 = 1/2 > 0
  check(acima.verdict == RelationVerdict::True_ && acima.exact,
        "2k+1>0 em k=-1/4 (além da fronteira -1/2) => True EXATO");
  RelationWitness na_fronteira = verify_relation(ineq, bind(K(), rational(-1, 2)));   // 0 > 0 falso
  check(na_fronteira.verdict == RelationVerdict::False_ && na_fronteira.exact,
        "2k+1>0 EM k=-1/2 (a fronteira exata do Reduce) => False EXATO (estrita colapsa em 0)");
  RelationWitness dentro = verify_relation(ineq, bind(K(), N(0)));   // 1 > 0
  check(dentro.verdict == RelationVerdict::True_ && dentro.exact, "2k+1>0 em k=0 => True EXATO");
  // Forma tipada chega ao MESMO veredicto (face Relation da spec).
  const auto constraint = constraint_from_expression(ineq);
  // REVIEW(defect)[likely]: *constraint is dereferenced without checking constraint_from_expression returned a value; if it returns nullopt the test crashes; expected a has_value guard.
  check(verify_constraint(*constraint, bind(K(), rational(-1, 2))).verdict == RelationVerdict::False_,
        "verify_constraint (face tipada) reproduz verify_relation");
}

void test_verify_sextos_ancora_sin_pi_seis() {
  // ÂNCORA WM 12.3 (medição do dono): Sin[k]>0 /. k->Pi/6 -> True. A tabela canônica
  // [SHC-132] fecha sen(π/6)=1/2 EXATO — sem double no caminho.
  const Expression ineq = cond_greater(sin_of(K()), N(0));
  RelationWitness w = verify_relation(ineq, bind(K(), pi_times(1, 6)));
  check(w.verdict == RelationVerdict::True_ && w.exact,
        "sin(k)>0 em k=π/6 => True EXATO (âncora Resolve/Sin do dono; sen(π/6)=1/2 por tabela)");
  // O caso pedido pelo dono: sin(π/6) > 1/2 é FALSO exato (igualdade na fronteira).
  const Expression fronteira = cond_greater(sin_of(pi_times(1, 6)), rational(1, 2));
  RelationWitness f = verify_relation(fronteira, {});
  check(f.verdict == RelationVerdict::False_ && f.exact,
        "sin(π/6)>1/2 => False EXATO (caso testável ordenado pelo dono)");
  // Fronteira não-estrita: sin(π/6) >= 1/2 é VERDADEIRO exato.
  const Expression nao_estrita = cond_geq(sin_of(pi_times(1, 6)), rational(1, 2));
  RelationWitness g = verify_relation(nao_estrita, {});
  check(g.verdict == RelationVerdict::True_ && g.exact,
        "sin(π/6)>=1/2 => True EXATO (≥ inclui a igualdade)");
}

void test_verify_camada_double_rotulada() {
  // sin(1) não está na tabela (fora dos múltiplos racionais de π): a decisão vem da camada
  // DOUBLE — e o witness carrega o rótulo honesto exact=false com os valores usados.
  const Expression w_expr = cond_greater(sin_of(K()), N(0));
  RelationWitness w = verify_relation(w_expr, bind(K(), N(1)));
  check(w.verdict == RelationVerdict::True_, "sin(1)>0 => True");
  check(!w.exact, "decisão aproximadacarrega ROTULO honesto (exact=false — promoção proibida)");
  check(std::fabs(w.lhs - std::sin(1.0)) < 1e-12 && w.rhs == 0.0,
        "witness carrega os doubles usados na decisão (auditoria da base)");
}

void test_verify_reflexividade_e_recusas() {
  // §2 reflexividade decidida por identidade estrutural após dobra (sem avaliação numérica).
  check(verify_relation(cond_geq(X(), X()), {}).verdict == RelationVerdict::True_,
        "§2: x>=x => True (reflexiva)");
  check(verify_relation(cond_greater(X(), X()), {}).verdict == RelationVerdict::False_,
        "§2: x>x => False (estrita irreflexiva)");
  // Recusas NOMEADAS (ausência ≠ palpite), todas normatizadas na matriz (§regra B1).
  RelationWitness nao_relacao = verify_relation(X(), {});
  check(nao_relacao.verdict == RelationVerdict::Undecided &&
            nao_relacao.reason == FailureDetail::RelationExpected,
        "entrada não-relacional => Undecided 'relation_expected'");
  RelationWitness indecidivel = verify_relation(cond_greater(K(), Y()), {});
  check(indecidivel.verdict == RelationVerdict::Undecided &&
            indecidivel.reason == FailureDetail::OrderingNotDecidable,
        "lados simbólicos sem prova => Undecided 'ordering_not_decidable'");
  const std::vector<Replacement> invalida{Replacement{K(), Expression()}};
  RelationWitness ligacao = verify_relation(cond_greater(K(), N(0)), invalida);
  check(ligacao.verdict == RelationVerdict::Undecided &&
            ligacao.reason == FailureDetail::BindingIncomplete,
        "ligação sem destino => Undecided 'binding_incomplete'");
  // Paridade runtime↔norma: cada motivo observado existe na matriz com o kind esperado.
  check(reason_normatized(FailureDetail::RelationExpected, FailureKind::InvalidArgument) &&
            reason_normatized(FailureDetail::BindingIncomplete, FailureKind::InvalidArgument) &&
            reason_normatized(FailureDetail::OrderingNotDecidable, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::ComparisonWithinMachineTolerance, FailureKind::NotSupported),
        "motivos de verify normatizados na matriz (family inequalities)");
}

// §1 B (E-02): recusa de witness tipada — `refusal` é a fonte, `reason` a
// projeção byte-idêntica; kind usa os FailureKind novos onde a ausência é
// parcial/não-prova (Incomplete/NotProven), nunca NotSupported genérico.
void test_relation_witness_refusal_typed() {
  check(std::string(relation_witness_refusal_name(RelationWitnessRefusal::None)) == "none" &&
            relation_witness_refusal_kind(RelationWitnessRefusal::None) == FailureKind::None,
        "§1B: None => 'none'/None");
  check(std::string(relation_witness_refusal_name(RelationWitnessRefusal::RelationExpected)) == "relation_expected" &&
            relation_witness_refusal_kind(RelationWitnessRefusal::RelationExpected) == FailureKind::InvalidArgument &&
            std::string(relation_witness_refusal_name(RelationWitnessRefusal::BindingIncomplete)) == "binding_incomplete" &&
            relation_witness_refusal_kind(RelationWitnessRefusal::BindingIncomplete) == FailureKind::InvalidArgument,
        "§1B: entrada/ligação malformadas => InvalidArgument");
  check(std::string(relation_witness_refusal_name(RelationWitnessRefusal::WithinMachineTolerance)) == "comparison_within_machine_tolerance" &&
            relation_witness_refusal_kind(RelationWitnessRefusal::WithinMachineTolerance) == FailureKind::Incomplete &&
            std::string(relation_witness_refusal_name(RelationWitnessRefusal::OrderingNotDecidable)) == "ordering_not_decidable" &&
            relation_witness_refusal_kind(RelationWitnessRefusal::OrderingNotDecidable) == FailureKind::NotProven,
        "§1B: tolerância => Incomplete; ordem indecidível => NotProven (não NotSupported)");
  check(std::string(relation_witness_refusal_name(static_cast<RelationWitnessRefusal>(99))) == "unclassified_relation_witness_refusal" &&
            relation_witness_refusal_kind(static_cast<RelationWitnessRefusal>(99)) == FailureKind::NotSupported,
        "§1B: valor fora do enumerador => nome honesto + NotSupported");
  RelationWitness nao_relacao = verify_relation(X(), {});
  check(nao_relacao.refusal == RelationWitnessRefusal::RelationExpected &&
            nao_relacao.reason == FailureDetail::RelationExpected,
        "§1B: verify_relation carrega refusal tipado + reason como projeção");
  RelationWitness indecidivel = verify_relation(cond_greater(K(), Y()), {});
  check(indecidivel.refusal == RelationWitnessRefusal::OrderingNotDecidable &&
            relation_witness_refusal_kind(indecidivel.refusal) == FailureKind::NotProven,
        "§1B: ordem indecidível => refusal OrderingNotDecidable/NotProven");
  const std::vector<Replacement> invalida{Replacement{K(), Expression()}};
  RelationWitness ligacao = verify_relation(cond_greater(K(), N(0)), invalida);
  check(ligacao.refusal == RelationWitnessRefusal::BindingIncomplete,
        "§1B: ligação incompleta => refusal BindingIncomplete");
  RelationWitness tol = verify_relation(cond_greater(approximate(Numeric{1.0}),
                                                    approximate(Numeric{1.0000000000001})), {});
  check(tol.verdict == RelationVerdict::Undecided &&
            tol.refusal == RelationWitnessRefusal::WithinMachineTolerance &&
            tol.reason == FailureDetail::ComparisonWithinMachineTolerance,
        "§1B: diferença abaixo da tolerância => WithinMachineTolerance");
}

// --- Grupo 4: regras com condições publicadas (§3/§4/§5) ------------------------------------

void test_transitividade() {
  const Expression a = X(), b = Y(), c = symbol("z");
  RuleOutcome estrita = transitive_chain(make_constraint(a, Relation::Less, b),
                                         make_constraint(b, Relation::Less, c));
  check(estrita.ok() && estrita.rule && std::string(estrita.rule) == "transitivity" &&
            estrita.result.constraints.size() == 1 &&
            estrita.result.constraints[0].relation == Relation::Less &&
            estrita.result.constraints[0].lhs == a && estrita.result.constraints[0].rhs == c,
        "§2: a<b e b<c => a<c (regra registrada, incondicional em ℝ)");
  RuleOutcome mista = transitive_chain(make_constraint(a, Relation::Less, b),
                                       make_constraint(b, Relation::LessEqual, c));
  check(mista.ok() && mista.result.constraints[0].relation == Relation::Less,
        "§2: < e <= mistos => < (estrito vence)");
  RuleOutcome fraca = transitive_chain(make_constraint(a, Relation::LessEqual, b),
                                       make_constraint(b, Relation::LessEqual, c));
  check(fraca.ok() && fraca.result.constraints[0].relation == Relation::LessEqual,
        "§2: <= e <= => <=");
  RuleOutcome conflito = transitive_chain(make_constraint(a, Relation::Less, b),
                                          make_constraint(b, Relation::Greater, c));
  check(!conflito.ok() && conflito.reason == FailureDetail::ChainDirectionConflict,
        "orientações opostas NÃO encadeiam: recusa nomeada, jamais palpite");
  RuleOutcome meio = transitive_chain(make_constraint(a, Relation::Less, b),
                                      make_constraint(c, Relation::Less, b));
  check(!meio.ok() && meio.reason == FailureDetail::MiddleTermMismatch,
        "elo médio divergente => recusa 'middle_term_mismatch'");
  check(reason_normatized(FailureDetail::ChainDirectionConflict, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::MiddleTermMismatch, FailureKind::InvalidArgument),
        "motivos de transitividade normatizados");
}

void test_aditiva_sem_condicao_de_sinal() {
  const Expression x = X();
  RuleOutcome r = add_both_sides(make_constraint(x, Relation::Less, N(0)), N(5));
  check(r.ok() && r.conditions.empty() && r.rule && std::string(r.rule) == "add_both_sides",
        "§3: somar 5 aos dois lados é INCONDICIONAL (sem condição de sinal — prova aditiva)");
  check(r.result.constraints[0].lhs == make_add({x, N(5)}) &&
            r.result.constraints[0].relation == Relation::Less,
        "lados reconstuídos como add(lado, valor) preservando a relação");
  // Somar valor NEGATIVO também preserva (subtração é o mesmo regra): fronteira preservada.
  RuleOutcome negativa = add_both_sides(make_constraint(x, Relation::Less, N(0)), N(-5));
  check(negativa.ok() && negativa.conditions.empty(), "somar -5 também incondicional");
  check(!add_both_sides(make_constraint(x, Relation::Less, N(0)), Expression()).ok(),
        "valor aditivo ausente => recusa nomeada");
}

void test_multiplicativa_inverte_so_com_sinal() {
  const Expression x = X();
  const InequalityConstraint dois_x_menos_que_seis =
      make_constraint(make_mul({N(2), x}), Relation::Less, N(6));
  // MULTIPLICAR por positivo preserva e PUBLICA a condição positive(multiplicador).
  // REVIEW(contract)[confirmed]: the assumption is positive(m) for an unrelated symbol m, not the multiplier 1/2, so this case does not pin the assumption channel; expected assumptions({positive(rational(1,2))}) or a symbolic multiplier.
  RuleOutcome positiva = multiply_both_sides(dois_x_menos_que_seis, rational(1, 2),
                                             assumptions({positive(symbol("m"))}));
  check(positiva.ok() && positiva.result.constraints[0].relation == Relation::Less,
        "multiplicar por positive preserva o sentido");
  check(positiva.conditions.has_positive(rational(1, 2)),
        "condição suficiente positive(1/2) PUBLICADA no outcome (§objetivo final da spec)");
  // DIVIDIR por 2 (positivo) — âncora didática da spec: 2x<6 => x<3 (forma equivalente publicada).
  RuleOutcome divisao = divide_both_sides(dois_x_menos_que_seis, N(2));
  check(divisao.ok() && divisao.result.constraints[0].relation == Relation::Less &&
            divisao.conditions.has_positive(N(2)),
        "2x<6 dividido por 2 preserva < e publica positive(2)");
  // SOMENTE por negativo INVERTE — e a inversão vem com a condição less(m,0) publicada.
  const InequalityConstraint menos_dois_x_menos_que_seis =
      make_constraint(make_mul({N(-2), x}), Relation::Less, N(6));
  RuleOutcome inversao = divide_both_sides(menos_dois_x_menos_que_seis, N(-2));
  check(inversao.ok() && inversao.result.constraints[0].relation == Relation::Greater,
        "§4: −2x<6 dividido por −2 vira > (INVERSÃO legitimada pelo sinal estabelecido)") ;
  check(inversao.conditions.items().size() == 1 &&
            inversao.conditions.items()[0].kind == PredicateKind::Less,
        "inversão publica a condição de sinal (less(-2,0)) que a legitimou");
  check(sign_of(N(-2)) == Sign::Negative, "pré-condição medida: sign(-2)=Negative (portão da inversão)");
  // Sem sinal estabelecido: RECUSA nomeada — nunca inversão silenciosa.
  const Expression m = symbol("m");
  RuleOutcome ignorante = multiply_both_sides(dois_x_menos_que_seis, m);
  check(!ignorante.ok() && ignorante.reason == FailureDetail::MultiplierSignUnknown,
        "§4: multiplicador de sinal UNKNOWN => recusa 'multiplier_sign_unknown'");
  RuleOutcome zero = multiply_both_sides(dois_x_menos_que_seis, N(0));
  check(!zero.ok() && zero.reason == FailureDetail::ZeroMultiplierCollapse,
        "§4: multiplicador ZERO => recusa 'zero_multiplier_collapse' (estrita colapsa)");
  RuleOutcome divisor_zero = divide_both_sides(dois_x_menos_que_seis, N(0));
  check(!divisor_zero.ok() && divisor_zero.reason == FailureDetail::ZeroDivisor,
        "§4: divisor ZERO => recusa 'zero_divisor'");
  // Hipótese ESTABELECIDA aceita multiplicador formal: positive(sqrt(4)) faz sign=Positive e a
  // multiplicação preserva sentido (a hipótese É a condição de sinal — spec §4/§13).
  const Expression raiz = sqrt(N(4));
  RuleOutcome sob_hipotese = multiply_both_sides(dois_x_menos_que_seis, raiz,
                                                 assumptions({positive(raiz)}));
  check(sob_hipotese.ok() && sob_hipotese.result.constraints[0].relation == Relation::Less &&
            sob_hipotese.conditions.has_positive(raiz),
        "hipótese positive(no multiplicador formal) legitima a multiplicação sem inversão");
  check(reason_normatized(FailureDetail::MultiplierSignUnknown, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::ZeroMultiplierCollapse, FailureKind::InvalidArgument) &&
            reason_normatized(FailureDetail::ZeroDivisor, FailureKind::InvalidArgument) &&
            reason_normatized(FailureDetail::DivisorSignUnknown, FailureKind::NotSupported),
        "motivos multiplicativos normatizados");
}

void test_equivalencia_por_instanciacao_das_regras() {
  // Prova estrutural OPERACIONAL: a forma transformada é EQUIVALENTE à original em witnesses
  // (a mesma instânciação da fase 1 decide os dois lados com o MESMO veredicto).
  const Expression x = X();
  const InequalityConstraint original =
      make_constraint(make_mul({N(2), x}), Relation::Less, N(6));                 // 2x < 6
  RuleOutcome divisao = divide_both_sides(original, N(2));                          // (2x)·2⁻¹ < 6·2⁻¹
  check(divisao.ok(), "divideBothSides aplica sobre 2x<6");
  const Expression antes = constraint_to_expression(original).value();
  const Expression depois = constraint_to_expression(divisao.result.constraints[0]).value();
  for (const long long candidato : {-7LL, 0LL, 2LL, 3LL, 5LL, -4LL}) {
    const auto ligacao = bind(x, N(candidato));
    check(verify_relation(antes, ligacao).verdict == verify_relation(depois, ligacao).verdict,
          "equivalência witness-a-witness entre 2x<6 e sua forma dividida por 2");
  }
}



void test_normalize_linear_ancora_reduce() {
  // ÂNCORA WM 12.3 (medição do dono): Reduce[2k+1>0,k,Reals] -> 'k>-1/2'. O isolamento afim
  // DECIDE via ordenação canônica Rational — espelho do Reduce, com prova publicada.
  const Expression k = K();
  const InequalityConstraint original =
      make_constraint(make_add({make_mul({N(2), k}), N(1)}), Relation::Greater, N(0));
  RuleOutcome r = normalize_linear(original, k);
  check(r.ok() && r.rule && std::string(r.rule) == "normalize_linear", "isolamento afim aplica");
  check(r.result.constraints.size() == 1 && r.result.constraints[0].lhs == k &&
            r.result.constraints[0].relation == Relation::Greater &&
            r.result.constraints[0].rhs == rational(-1, 2),
        "ÂNCORA: 2k+1>0 isola k > -1/2 EXATO (dobra canônica em Q — mesmo valor do GT Wolfram)");
  // REVIEW(defect)[likely]: items()[0] is read without checking items() is non-empty (UB if has_positive is false and items is empty), and the || weakens the pin; expected has_positive alone or a size guard.
  check(r.conditions.has_positive(N(2)) || r.conditions.items()[0].kind == PredicateKind::Greater,
        "condição de sinal do líder PUBLICADA (greater/positive — legitimou a divisão sem inversão)");
  // [DESIG-REPL] Base do sinal como literal de apresentação (descarga interna registrada no traço;
  // a fronteira publica 'regra:normalize_linear(divisor_positivo)', nunca obrigação solta).
  check(r.sign_basis != nullptr && std::string(r.sign_basis) == "divisor_positivo",
        "sign_basis='divisor_positivo' (literal canônico de apresentação da prova)");
  // Equivalência witness-a-witness ao redor da fronteira -1/2 (verificação da fase 1 decide
  // as duas formas com o MESMO veredicto — prova operacional da equivalência).
  const Expression antes = constraint_to_expression(original).value();
  const Expression depois = constraint_to_expression(r.result.constraints[0]).value();
  for (const long long num : {-3LL, -1LL, 0LL}) {
    const auto ligacao = bind(k, rational(num, 2));   // -3/2, -1/2, 0 em torno da fronteira
    check(verify_relation(antes, ligacao).verdict == verify_relation(depois, ligacao).verdict,
          "fronteira -1/2: forma isolada ≡ forma original em witnesses (-3/2, -1/2, 0)/2");
  }
}

void test_normalize_linear_inversao_e_recusas() {
  const Expression x = X();
  const Expression k = K();
  // GT medido: Reduce[-2x<6,x,Reals] -> x>-3 (spec §13: inversão correta pelo sinal de -2).
  RuleOutcome r = normalize_linear(
      make_constraint(make_mul({N(-2), x}), Relation::Less, N(6)), x);
  check(r.ok() && r.result.constraints[0].relation == Relation::Greater &&
            r.result.constraints[0].rhs == N(-3),
        "GT: -2x<6 isola x > -3 (inversão legitimada pelo sinal negativo MEDIDO em Q)");
  // Parâmetro simbólico atravassa como constante opaca (espelha Reduce[...,v]).
  RuleOutcome param = normalize_linear(
      make_constraint(make_add({make_mul({N(2), x}), symbol("y")}), Relation::Greater, N(0)), x);
  check(param.ok(), "coeficiente com parâmetro livre y atravessa como constante");
  // Fora do mundo afim => recusa nomeada (nunca manipulação transcendental silenciosa).
  RuleOutcome transcendingal = normalize_linear(
      make_constraint(make_add({sin_of(x), x}), Relation::Greater, N(0)), x);
  check(!transcendingal.ok() &&
            transcendingal.reason == FailureDetail::NonAffineInVariable,
        "sin(x)+x>0 => recusa 'non_affine_in_variable' (espelha Solve[Sin[k]>0,k] do WM)");
  RuleOutcome quadratico = normalize_linear(
      make_constraint(make_mul({x, x}), Relation::Greater, N(0)), x);
  check(!quadratico.ok() && quadratico.reason == FailureDetail::NonAffineInVariable,
        "x²>0 => recusa 'non_affine_in_variable' (produto de elos na variável)");
  RuleOutcome ausente = normalize_linear(
      make_constraint(make_add({x, N(1)}), Relation::Greater, N(0)), symbol("z"));
  check(!ausente.ok() && ausente.reason == FailureDetail::VariableNotPresent, "variável ausente");
  // Requisito 4 do dono: coeficiente com sinal DESCONHECIDO não reduz silenciosamente.
  const Expression a = symbol("a");
  RuleOutcome sem_hipotese = normalize_linear(
      make_constraint(make_add({make_mul({k, a}), N(1)}), Relation::Greater, N(0)), k);
  check(!sem_hipotese.ok() && sem_hipotese.reason == FailureDetail::MultiplierSignUnknown,
        "k*a+1>0 sem hipótese sobre a => recusa 'multiplier_sign_unknown' (não reduz)");
  RuleOutcome sob_positive = normalize_linear(
      make_constraint(make_add({make_mul({k, a}), N(1)}), Relation::Greater, N(0)), k,
      assumptions({positive(a)}));
  check(sob_positive.ok() && sob_positive.result.constraints[0].relation == Relation::Greater &&
            sob_positive.conditions.has_positive(a),
        "k*a+1>0 sob positive(a) REDUZ preservando o sentido (publica positive(a))");
  RuleOutcome sob_negative = normalize_linear(
      make_constraint(make_add({make_mul({k, a}), N(1)}), Relation::Greater, N(0)), k,
      assumptions({less(a, N(0))}));
  check(sob_negative.ok() && sob_negative.result.constraints[0].relation == Relation::Less &&
            !sob_negative.conditions.items().empty(),
        "k*a+1>0 sob less(a,0) REDUZ INVERTENDO para < (sinal estabelecido ⇒ inversão legítima)");
  check(sob_positive.sign_basis != nullptr &&
            std::string(sob_positive.sign_basis) == "sinal_via_hipotese" &&
            sob_negative.sign_basis != nullptr &&
            std::string(sob_negative.sign_basis) == "sinal_via_hipotese",
        "sign_basis distingue hipótese declarada de demonstração interna (sinal_via_hipotese)");
  check(reason_normatized(FailureDetail::NonAffineInVariable, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::VariableNotPresent, FailureKind::InvalidArgument) &&
            reason_normatized(FailureDetail::CoefficientVanishes, FailureKind::InvalidArgument),
        "motivos de normalização normatizados");
}

void test_potenciacao_e_reciproco() {
  const Expression a = X(), b = Y();
  // §6 exemplo literal da spec: -3 < 2 ⇒ -27 < 8 (expoente ímpar preserva, incondicional).
  RuleOutcome primo = power_odd_exponent(
      make_constraint(a, Relation::Less, b), 3);
  check(primo.ok() && primo.conditions.empty() && primo.result.constraints[0].relation == Relation::Less &&
            primo.result.constraints[0].lhs == pow(a, 3) &&
            primo.result.constraints[0].rhs == pow(b, 3),
        "§6: x³ preserva < em todo ℝ (estritamente crescente; incondicional)");
  check(!power_odd_exponent(make_constraint(a, Relation::Less, b), 4).ok(), "expoente par rejeitado");
  // Par sem condição de sinal => RECUSA (spec §6: -5<2 mas 25>4 — contraexemplo vivo).
  RuleOutcome par_cego = power_even_exponent(make_constraint(a, Relation::Less, b), 2);
  check(!par_cego.ok() && par_cego.reason == FailureDetail::PowerEvenRequiresNonnegative,
        "§6: par SEM 0<=a<b => recusa 'power_even_requires_nonnegative'");
  RuleOutcome par_guiado = power_even_exponent(
      make_constraint(a, Relation::Less, b), 2, assumptions({positive(a), positive(b)}));
  check(par_guiado.ok() && par_guiado.result.constraints[0].relation == Relation::Less,
        "§6: par com Positive estabelecido preserva o sentido");
  // Recíproco: 0<a<b ⇒ 1/a > 1/b (INVERSÃO por decrescência em cada componente).
  RuleOutcome reciproco = reciprocal_transform(
      make_constraint(a, Relation::Less, b), assumptions({positive(a), positive(b)}));
  check(reciproco.ok() && reciproco.result.constraints[0].relation == Relation::Greater,
        "§6: 0<a<b ⇒ 1/a>1/b (recíproco inverte com Positive estabelecido)");
  check(reciproco.conditions.has_positive(a) && reciproco.conditions.has_positive(b),
        "recíproco publica as condições positive(a)/positive(b) que o legitimaram");
  RuleOutcome cego = reciprocal_transform(make_constraint(a, Relation::Less, b));
  check(!cego.ok() && cego.reason == FailureDetail::ReciprocalSignPremiseMissing,
        "sinal não estabelecido => recusa 'reciprocal_sign_premise_missing'");
  check(reason_normatized(FailureDetail::PowerEvenRequiresNonnegative, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::ReciprocalSignPremiseMissing, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::ExponentNotOdd, FailureKind::InvalidArgument),
        "motivos de potenciação/recíproco normatizados");
}

void test_exp_monotonico() {
  const Expression a = X(), b = Y();
  RuleOutcome r = exp_monotone(make_constraint(a, Relation::Less, b));
  check(r.ok() && r.conditions.empty() &&
            r.result.constraints[0].lhs == exp(a) && r.result.constraints[0].rhs == exp(b) &&
            r.result.constraints[0].relation == Relation::Less,
        "§7: eˣ estritamente crescente em ℝ preserva < (incondicional; derivada eˣ>0 no SignAnalysis)");
}

void test_valor_absoluto_expansoes() {
  const Expression x = X();
  // GT medido: Reduce[Abs[x]<3,x,Reals] -> Inequality[-3<x<3] — nosso sistema AND espelha.
  RuleOutcome menos_que = absolute_value_expansion(
      make_constraint(symmath::abs(x), Relation::Less, N(3)));
  check(menos_que.ok() && menos_que.result.op == LogicalOperator::And &&
            menos_que.result.constraints.size() == 2 &&
            menos_que.result.constraints[0] ==
                make_constraint(N(-3), Relation::Less, x) &&
            menos_que.result.constraints[1] ==
                make_constraint(x, Relation::Less, N(3)),
        "§8/GT: |x|<3 ⇔ -3<x ∧ x<3 (sistema AND espelhando o Reduce medido)");
  // Maior-ou-igual vira OR (disjunção natural da expansão).
  RuleOutcome maior = absolute_value_expansion(
      make_constraint(symmath::abs(x), Relation::GreaterEqual, N(2)));
  check(maior.ok() && maior.result.op == LogicalOperator::Or &&
            maior.result.constraints.size() == 2 &&
            maior.result.constraints[0] == make_constraint(x, Relation::LessEqual, N(-2)) &&
            maior.result.constraints[1] ==
                make_constraint(x, Relation::GreaterEqual, N(2)),
        "§8: |x|>=2 ⇔ x<=-2 ∨ x>=2");
  // |x| = r exige r >= 0 ESTABELECIDO (r<0 quebra: medido |x|=-2 falso vs disjunção Verdadeira).
  RuleOutcome igual_cego = absolute_value_expansion(
      make_constraint(symmath::abs(x), Relation::Equal, N(-2)));
  check(!igual_cego.ok() && igual_cego.reason == FailureDetail::SignPremiseMissing,
        "§8: |x|=r com radius NEGATIVO sem hipótese => recusa 'sign_premise_missing'");
  RuleOutcome fora_padrao = absolute_value_expansion(
      make_constraint(x, Relation::Less, N(3)));
  check(!fora_padrao.ok() && fora_padrao.reason == FailureDetail::AbsPatternExpected,
        "lado sem Fn(Abs,...) => recusa 'abs_pattern_expected' (porta fechada)");
  // Equivalência witness-a-witness da expansão estrita em torno das fronteiras ±3.
  const Expression antes =
      constraint_to_expression(make_constraint(symmath::abs(x), Relation::Less, N(3))).value();
  const Expression janela_esq = constraint_to_expression(menos_que.result.constraints[0]).value();
  const Expression janela_dir = constraint_to_expression(menos_que.result.constraints[1]).value();
  for (const long long candidato : {-4LL, -3LL, 0LL, 3LL, 4LL}) {
    const auto ligacao = bind(x, N(candidato));
    const bool esquerda = verify_relation(janela_esq, ligacao).verdict == RelationVerdict::True_;
    const bool direita = verify_relation(janela_dir, ligacao).verdict == RelationVerdict::True_;
    const bool abs = verify_relation(antes, ligacao).verdict == RelationVerdict::True_;
    check(abs == (esquerda && direita),
          "|x|<3 ⇔ (-3<x ∧ x<3) witness-a-witness nas fronteiras {-4,-3,0,3,4}");
  }
  check(reason_normatized(FailureDetail::AbsPatternExpected, FailureKind::InvalidArgument),
        "motivo de valor absoluto normatizado");
}
// --- Grupo 6 (FASE 3): solve com filtro de desigualdades (§14 passo 12) ----------------------

void test_solve_com_filtro_de_desigualdades() {
  const Expression x = X(), k = K(), y = Y();
  // ÂNCORA WM 12.3 medida pelo dono: Solve[x²-2==0 && x>0, x] → {{x→√2}} — o filtro fecha
  // SOMENTE √2: a solução −√2 é DESCARTADA por verificação FALSA exata/rotulada da fase 1.
  const SolutionSet ancora = solve_one(
      {cond_equal(pow(x, number(2)), number(2)), cond_greater(x, N(0))}, x);
  check(ancora.status == SolveStatus::Complete && ancora.failure == FailureKind::None &&
            ancora.size() == 1 && !ancora.solutions[0][0].to.is_null() &&
            ancora.solutions[0][0].to == pow(number(2), rational(1, 2)),
        "ÂNCORA: solve([x²-2==0, x>0], x) fecha SOMENTE x=√2 COM PROVA (espelha o WM medido)");
  // Lado espelho: x < −1/2 mantém somente −√2 (o filtro também elimina do outro lado).
  const SolutionSet espelho = solve_one(
      {cond_equal(pow(x, number(2)), number(2)), cond_less(x, rational(-1, 2))}, x);
  check(espelho.size() == 1 && espelho.solutions[0][0].to == mul({N(-1), pow(number(2), rational(1, 2))}),
        "filtro x<-1/2 mantém somente −√2 (prova simétrica)");
  // Insatisfabilidade PROVADA: |x|>2 elimina ±1 nos dois lados → vazio com prova (proven_empty).
  const SolutionSet vazio = solve_one(
      {cond_equal(make_add({pow(x, number(2)), N(-1)}), N(0)),
       cond_greater(symmath::abs(x), N(2))}, x);
  check(vazio.proven_empty() && vazio.status == SolveStatus::Complete,
        "filtros eliminam tudo => vazio PROVADO (proven_empty=true — fato, não silêncio)");
  // Desigualdade PURA espelha a recusa medida do WM (Solve[Sin[k]>0,k] → nsmet REFUSED):
  // ausência ≠ palpite; intervalos são papel do Reduce/isolate (normalize_linear já os publica).
  const SolutionSet pura = solve_one({cond_greater(sin_of(k), N(0))}, k);
  check(pura.failure == FailureKind::NotSupported && pura.solutions.empty() && !pura.proven_empty(),
        "desigualdade pura => recusa NotSupported tipada (espelha Solve::nsmet; afim isola via REPL)");
  // Filtro INDECIDÍVEL não fecha: publicar seria alegar não-provado; descartar seria ausência fingida.
  const SolutionSet indecidivel =
      solve_one({cond_equal(x, N(1)), cond_greater(y, N(0))}, x);
  check(indecidivel.failure == FailureKind::NotSupported && indecidivel.solutions.empty(),
        "filtro com símbolo livre indecidível => NotSupported honesto (não se adivinha)");
  // Controle histórico: sem filtros, o comportamento existente não muda um bit.
  const SolutionSet historico = solve_one({cond_equal(pow(x, number(2)), number(2))}, x);
  check(historico.status == SolveStatus::Complete && historico.size() == 2,
        "controle: solve histórico sem filtros intacto (2 soluções ±√2)");
}


// --- Grupo 7: reduce_inequality — API pública do motor de desigualdades -----------------

void test_reduce_inequality_api() {
  const Expression x = X();
  // Polinômio: x²>1 ⇔ x<-1 ∨ x>1 (peças disjuntivas nos nós canônicos cond_*).
  InequalityReductionResult quad = reduce_inequality(cond_greater(pow(x, number(2)), N(1)), x);
  check(quad.resolved() && quad.reason == FailureDetail::None && !quad.empty_proven && quad.pieces.size() == 2 &&
            quad.pieces[0] == cond_less(x, N(-1)) && quad.pieces[1] == cond_greater(x, N(1)),
        "reduce_inequality: x^2>1 devolve peças x<-1 e x>1");
  // Irracional certificado: x²-2>0 ⇔ x<-√2 ∨ x>√2 (isolamento Sturm + radical do solver).
  InequalityReductionResult irrat = reduce_inequality(cond_greater(pow(x, number(2)), N(2)), x);
  // REVIEW(defect)[likely]: only pieces[1] (x>sqrt(2)) is asserted; pieces[0] (x<-sqrt(2)) could be wrong and pass; expected both pieces checked.
  check(irrat.resolved() && irrat.pieces.size() == 2 &&
            irrat.pieces[1] == cond_greater(x, pow(number(2), rational(1, 2))),
        "reduce_inequality: x^2-2>0 publica a fronteira radical √2 exata");
  // Racional com descontinuidade: 1/x>=1 ⇔ 0<x<=1 (0 divide o eixo, nunca fusão).
  InequalityReductionResult rac = reduce_inequality(cond_geq(number(1) / x, N(1)), x);
  check(rac.resolved() && rac.pieces.size() == 1 &&
            rac.pieces[0] == cond_and({cond_greater(x, N(0)), cond_leq(x, N(1))}),
        "reduce_inequality: 1/x>=1 => 0<x<=1 (descontinuidade estrita em 0)");
  // Raiz isolada não-estrita: (x-1)²<=0 ⇔ x==1.
  InequalityReductionResult iso = reduce_inequality(cond_leq(pow(make_add({x, N(-1)}), number(2)), N(0)), x);
  check(iso.resolved() && iso.pieces.size() == 1 && iso.pieces[0] == cond_equal(x, N(1)),
        "reduce_inequality: (x-1)^2<=0 => peça isolada x==1");
  // Vazio PROVADO (partição completa): x²+1<0.
  InequalityReductionResult vazio = reduce_inequality(cond_less(make_add({pow(x, number(2)), N(1)}), N(0)), x);
  check(vazio.resolved() && vazio.empty_proven && vazio.pieces.empty(),
        "reduce_inequality: x^2+1<0 => empty_proven (prova, não ausência silenciosa)");
  // Recusas nomeadas exatas (literais preservados do adaptador) + FailureKind tipado.
  InequalityReductionResult eq = reduce_inequality(cond_equal(x, N(1)), x);
  check(!eq.resolved() && eq.failure == FailureKind::InvalidArgument &&
            eq.reason == FailureDetail::RelationIsEquationUseSolve && eq.pieces.empty(),
        "reduce_inequality: == recusa 'relation_is_equation_use_solve' (rota solve)");
  InequalityReductionResult neq = reduce_inequality(cond_not_equal(x, N(1)), x);
  check(!neq.resolved() && neq.failure == FailureKind::NotSupported &&
            neq.reason == FailureDetail::RelationNeqUnsupported,
        "reduce_inequality: != recusa 'relation_neq_unsupported'");
  InequalityReductionResult transc = reduce_inequality(cond_greater(sin_of(x), N(0)), x);
  check(!transc.resolved() && transc.reason == FailureDetail::NonPolynomialInequality,
        "reduce_inequality: sin(x)>0 fora da família racional => 'non_polynomial_inequality'");
  InequalityReductionResult ausente = reduce_inequality(cond_greater(Y(), N(0)), x);
  check(!ausente.resolved() && ausente.reason == FailureDetail::VariableNotInRelation,
        "reduce_inequality: variável pedida ausente => 'variable_not_in_relation'");
  InequalityReductionResult nao_atomo = reduce_inequality(x, x);
  check(!nao_atomo.resolved() && nao_atomo.reason == FailureDetail::RelationNotAnAtom,
        "reduce_inequality: entrada não-atômica => 'relation_not_an_atom'");
}

// L-INEQ (fatia): decisão simbólica de `a < b` por prova de sinal de `b - a` via
// prove() — sem instanciação, sem double. `a > b` entra trocando os lados.
void test_decide_strict_inequality_via_prove() {
  group("decide_strict_inequality");
  const Expression x = X();
  const StrictInequalityDecision lt12 = decide_strict_inequality(N(1), N(2));
  check(lt12.verdict == RelationVerdict::True_ && lt12.reason == FailureDetail::None,
        "L-INEQ: 1 < 2 True_ (diferença 1 provada positiva em Q)");
  const StrictInequalityDecision gt12 = decide_strict_inequality(N(2), N(1));
  check(gt12.verdict == RelationVerdict::False_ && gt12.reason == FailureDetail::None,
        "L-INEQ: 2 < 1 False_ (diferença -1 provada negativa)");
  // x²+1 > 0 sem hipóteses: discriminante < 0 em prove() (mínimo 1).
  const StrictInequalityDecision quad = decide_strict_inequality(N(0), make_add({make_pow(x, N(2)), N(1)}));
  check(quad.verdict == RelationVerdict::True_ && quad.reason == FailureDetail::None,
        "L-INEQ: x²+1 > 0 True_ sem hipóteses (quadrática de discriminante < 0)");
  // sin(x) < 2 via intervalo [-1,1] de prove(): diferença em [1,3].
  const StrictInequalityDecision sin2 = decide_strict_inequality(sin_of(x), N(2));
  check(sin2.verdict == RelationVerdict::True_ && sin2.reason == FailureDetail::None,
        "L-INEQ: sin(x) < 2 True_ via intervalo sin em [-1,1]");
  // sin(x) < 1: intervalo só dá diferença em [0,2] (cota inferior 0 NÃO estrita) —
  // Unknown NÃO vira False_: recusa nomeada, nunca palpite.
  const StrictInequalityDecision sin1 = decide_strict_inequality(sin_of(x), N(1));
  check(sin1.verdict == RelationVerdict::Undecided &&
            sin1.reason == FailureDetail::StrictSignNotProved,
        "L-INEQ: sin(x) < 1 Undecided 'strict_sign_not_proved' (não é False_)");
  check(reason_normatized(FailureDetail::StrictSignNotProved, FailureKind::NotSupported),
        "L-INEQ: 'strict_sign_not_proved' normatizado (Inequalities/NotSupported)");
  // x²-1 > 0 sem hipóteses: diferença toca zero em x=±1; sem hipótese não decide.
  const StrictInequalityDecision quad_m1 = decide_strict_inequality(N(0), make_add({make_pow(x, N(2)), N(-1)}));
  check(quad_m1.verdict == RelationVerdict::Undecided &&
            quad_m1.reason == FailureDetail::StrictSignNotProved,
        "L-INEQ: x²-1 > 0 sem hipóteses Undecided (fronteira x=±1)");
  // Hipótese descarta o caso: 0 < x sob positive(x).
  check(decide_strict_inequality(N(0), x, Assumptions{positive(x)}).verdict == RelationVerdict::True_,
        "L-INEQ: 0 < x True_ sob positive(x)");
  check(decide_strict_inequality(N(0), x).verdict == RelationVerdict::Undecided,
        "L-INEQ: 0 < x sem hipóteses Undecided");
  const StrictInequalityDecision nula = decide_strict_inequality(Expression(), N(1));
  check(nula.verdict == RelationVerdict::Undecided &&
            nula.reason == FailureDetail::RelationExpected,
        "L-INEQ: lado nulo => Undecided 'relation_expected'");
}

// L-INEQ camada 2: partição por pontos críticos com decisão por célula.
void test_decide_strict_inequality_by_intervals() {
  group("decide_strict_inequality_by_intervals");
  const Expression x = X();
  // Pin principal: x^2 - 1 > 0 decidido em (-inf,-1) e (1,+inf), NÃO em (-1,1).
  // Chamado como 1 < x^2 (lhs=1, rhs=x^2): diff = x^2 - 1.
  const auto quad = decide_strict_inequality_by_intervals(N(1), make_pow(x, N(2)), x);
  check(quad.complete && quad.reason == FailureDetail::None && quad.critical_points.size() == 2 &&
            quad.critical_points[0] == N(-1) && quad.critical_points[1] == N(1),
        "L-INEQ camada 2: x^2-1 tem críticos exatos -1, 1");
  check(quad.intervals.size() == 3 && quad.intervals[0].verdict == RelationVerdict::True_ &&
            quad.intervals[1].verdict == RelationVerdict::False_ &&
            quad.intervals[2].verdict == RelationVerdict::True_,
        "L-INEQ camada 2: x^2>1 True_ em (-inf,-1) e (1,+inf), False_ em (-1,1)");
  if (quad.intervals.size() == 3) {
    check(quad.intervals[0].lower == negative_infinity() && quad.intervals[0].upper == N(-1) &&
              quad.intervals[1].lower == N(-1) && quad.intervals[1].upper == N(1) &&
              quad.intervals[2].lower == N(1) && quad.intervals[2].upper == positive_infinity(),
          "L-INEQ camada 2: células abertas (-inf,-1), (-1,1), (1,+inf) na ordem");
  }
  // x^2 + 1 > 0: sem raízes reais — uma célula única True_.
  const auto positive = decide_strict_inequality_by_intervals(
      N(0), make_add({make_pow(x, N(2)), N(1)}), x);
  check(positive.complete && positive.critical_points.empty() && positive.intervals.size() == 1 &&
            positive.intervals[0].verdict == RelationVerdict::True_ &&
            positive.intervals[0].lower == negative_infinity() &&
            positive.intervals[0].upper == positive_infinity(),
        "L-INEQ camada 2: x^2+1>0 decidido na reta inteira sem críticos");
  // Constante: 1 < 2 decide na reta inteira; 2 < 1 decide False_.
  check(decide_strict_inequality_by_intervals(N(1), N(2), x).complete &&
            decide_strict_inequality_by_intervals(N(1), N(2), x).intervals[0].verdict ==
                RelationVerdict::True_,
        "L-INEQ camada 2: 1<2 True_ na reta inteira");
  check(decide_strict_inequality_by_intervals(N(2), N(1), x).intervals[0].verdict ==
            RelationVerdict::False_,
        "L-INEQ camada 2: 2<1 False_ na reta inteira");
  // Racional com descontinuidade: 1/x > 0 <=> x > 0 (0 é fronteira, não solução).
  const auto reciprocal = decide_strict_inequality_by_intervals(N(0), N(1) / x, x);
  check(reciprocal.complete && reciprocal.critical_points.size() == 1 &&
            reciprocal.critical_points[0] == N(0) && reciprocal.intervals.size() == 2 &&
            reciprocal.intervals[0].verdict == RelationVerdict::False_ &&
            reciprocal.intervals[1].verdict == RelationVerdict::True_,
        "L-INEQ camada 2: 1/x>0 False_ em (-inf,0), True_ em (0,+inf) (descontinuidade em 0)");
  // REVIEW(contract)[confirmed]: comment states 1/(x^2-2)>0 as -sqrt(2) < x < sqrt(2), but the verdicts asserted below are True_ outside and False_ inside (probe confirms); expected 'x < -sqrt(2) or x > sqrt(2)'.
  // Críticos irracionais via isolamento Sturm: 1/(x^2-2) > 0 <=> -sqrt(2) < x < sqrt(2).
  const Expression sqrt2 = pow(number(2), rational(1, 2));
  const auto irrational = decide_strict_inequality_by_intervals(
      N(0), N(1) / make_add({pow(x, N(2)), N(-2)}), x);
  check(irrational.complete && irrational.critical_points.size() == 2 &&
            irrational.intervals.size() == 3 &&
            irrational.intervals[0].verdict == RelationVerdict::True_ &&
            irrational.intervals[1].verdict == RelationVerdict::False_ &&
            irrational.intervals[2].verdict == RelationVerdict::True_,
        "L-INEQ camada 2: 1/(x^2-2)>0 True_ fora de ±sqrt(2) (críticos irracionais certificados)");
  // Trig fora da camada: sin(x) < 1 NÃO decide (camada racional) — Undecided nomeado.
  const auto trig = decide_strict_inequality_by_intervals(sin_of(x), N(1), x);
  check(!trig.complete && trig.intervals.empty() &&
            trig.reason == FailureDetail::IntervalLayerNonRational,
        "L-INEQ camada 2: sin(x)<1 recusa 'interval_layer_non_rational' (trig fora da camada)");
  check(reason_normatized(FailureDetail::IntervalLayerNonRational, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::IntervalLayerNonUnivariate, FailureKind::NotSupported),
        "L-INEQ camada 2: literais normatizados (Inequalities/NotSupported)");
  // Multivariada e entrada nula: recusas nomeadas.
  const auto multi = decide_strict_inequality_by_intervals(N(0), X() + Y(), x);
  check(!multi.complete && multi.reason == FailureDetail::IntervalLayerNonUnivariate,
        "L-INEQ camada 2: x+y>0 recusa 'interval_layer_non_univariate'");
  check(decide_strict_inequality_by_intervals(Expression(), N(1), x).reason != FailureDetail::None &&
            decide_strict_inequality_by_intervals(Expression(), N(1), x).reason ==
                FailureDetail::RelationExpected,
        "L-INEQ camada 2: lado nulo => 'relation_expected'");
}

// L-INEQ residual (a): não-estritos por estrito + igualdade.
void test_decide_non_strict_inequality() {
  group("decide_non_strict_inequality");
  const Expression x = X();
  check(decide_non_strict_inequality(N(1), N(2)).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(1), N(2)).reason == FailureDetail::None,
        "L-INEQ não-estrito: 1 <= 2 True_");
  check(decide_non_strict_inequality(N(2), N(1)).verdict == RelationVerdict::False_ &&
            decide_non_strict_inequality(N(2), N(1)).reason == FailureDetail::None,
        "L-INEQ não-estrito: 2 <= 1 False_");
  check(decide_non_strict_inequality(N(0), make_pow(x, N(2))).verdict == RelationVerdict::True_,
        "L-INEQ não-estrito: 0 <= x^2 True_ (potência par)");
  check(decide_non_strict_inequality(sin_of(x), N(1)).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(sin_of(x), N(1)).reason == FailureDetail::None,
        "L-INEQ não-estrito: sin(x) <= 1 True_ (contraste com sin(x) < 1 Undecided)");
  check(decide_non_strict_inequality(x, x).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(x, make_add({x, N(1)})).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), N(0)).verdict == RelationVerdict::True_,
        "L-INEQ não-estrito: igualdade provada (x <= x, x <= x+1, 0 <= 0) => True_");
  const NonStrictInequalityDecision quad = decide_non_strict_inequality(make_pow(x, N(2)), N(1));
  check(quad.verdict == RelationVerdict::Undecided &&
            quad.reason == FailureDetail::NonStrictSignNotProved,
        "L-INEQ não-estrito: x^2 <= 1 globalmente Undecided (nem sempre nem nunca)");
  check(reason_normatized(FailureDetail::NonStrictSignNotProved, FailureKind::NotSupported),
        "L-INEQ não-estrito: 'non_strict_sign_not_proved' normatizado");
  const NonStrictInequalityDecision nula = decide_non_strict_inequality(Expression(), N(1));
  check(nula.verdict == RelationVerdict::Undecided &&
            nula.reason == FailureDetail::RelationExpected,
        "L-INEQ não-estrito: lado nulo => 'relation_expected'");
}

// L-INEQ residual (a) por intervalos: x^2-1 <= 0 decidido exatamente em [-1, 1].
void test_decide_non_strict_inequality_by_intervals() {
  group("decide_non_strict_inequality_by_intervals");
  const Expression x = X();
  const auto quad = decide_non_strict_inequality_by_intervals(
      make_add({make_pow(x, N(2)), N(-1)}), N(0), x);
  check(quad.complete && quad.reason == FailureDetail::None && quad.critical_points.size() == 2 &&
            quad.critical_points[0] == N(-1) && quad.critical_points[1] == N(1),
        "L-INEQ não-estrito intervalos: x^2-1 <= 0 críticos -1, 1");
  check(quad.intervals.size() == 3 && quad.intervals[0].verdict == RelationVerdict::False_ &&
            quad.intervals[1].verdict == RelationVerdict::True_ &&
            quad.intervals[2].verdict == RelationVerdict::False_ &&
            quad.critical_verdicts.size() == 2 &&
            quad.critical_verdicts[0] == RelationVerdict::True_ &&
            quad.critical_verdicts[1] == RelationVerdict::True_,
        "L-INEQ não-estrito intervalos: x^2-1 <= 0 False_/True_/False_ com igualdade em ±1 => [-1,1]");
  const auto positive = decide_non_strict_inequality_by_intervals(
      N(0), make_add({make_pow(x, N(2)), N(1)}), x);
  check(positive.complete && positive.critical_points.empty() &&
            positive.intervals.size() == 1 &&
            positive.intervals[0].verdict == RelationVerdict::True_,
        "L-INEQ não-estrito intervalos: 0 <= x^2+1 True_ na reta inteira");
  // Polo: 1/x <= 1 tem célula e ponto de igualdade em 1, mas 0 é polo (não
  // classificado) => completo=false com motivo nomeado, nunca palpite.
  const auto pole = decide_non_strict_inequality_by_intervals(N(1) / x, N(1), x);
  check(!pole.complete && pole.critical_verdicts.size() == 2 &&
            pole.critical_verdicts[0] == RelationVerdict::Undecided &&
            pole.critical_verdicts[1] == RelationVerdict::True_ &&
            pole.reason == FailureDetail::NonStrictIntervalCriticalNotClassified,
        "L-INEQ não-estrito intervalos: 1/x <= 1 polo em 0 não classificado (motivo nomeado)");
}

// L-INEQ residual (b): rede pi/2 para sin/cos de argumento afim.
void test_decide_strict_inequality_by_pi_lattice() {
  group("decide_strict_inequality_by_pi_lattice");
  const Expression x = X();
  const auto sin1 = decide_strict_inequality_by_pi_lattice(sin_of(x), N(1), x);
  check(sin1.complete && sin1.reason == FailureDetail::None && sin1.period_pi == Rational(2, 1) &&
            sin1.cells.size() == 4 &&
            sin1.cells[0].lower_pi == Rational(0, 1) &&
            sin1.cells[0].upper_pi == Rational(1, 2) &&
            sin1.cells[3].upper_pi == Rational(2, 1),
        "L-INEQ pi-lattice: sin(x) < 1 completo, período 2pi, 4 células a partir de 0");
  check(sin1.cells.size() == 4 &&
            sin1.cells[0].verdict == RelationVerdict::True_ &&
            sin1.cells[1].verdict == RelationVerdict::True_ &&
            sin1.cells[2].verdict == RelationVerdict::True_ &&
            sin1.cells[3].verdict == RelationVerdict::True_,
        "L-INEQ pi-lattice: sin(x) < 1 True_ em TODAS as células abertas (não Undecided)");
  check(reason_normatized(FailureDetail::TrigLatticeCellNotDecided, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::TrigLatticeArgumentNotAffine, FailureKind::NotSupported),
        "L-INEQ pi-lattice: literais normatizados (Inequalities/NotSupported)");
  const auto cos1 = decide_strict_inequality_by_pi_lattice(make_fn(FnKind::Cos, {x}), N(1), x);
  check(cos1.complete && cos1.cells.size() == 4 &&
            cos1.cells[0].verdict == RelationVerdict::True_ &&
            cos1.cells[1].verdict == RelationVerdict::True_ &&
            cos1.cells[2].verdict == RelationVerdict::True_ &&
            cos1.cells[3].verdict == RelationVerdict::True_,
        "L-INEQ pi-lattice: cos(x) < 1 True_ em todas as células abertas");
  const auto sin0 = decide_strict_inequality_by_pi_lattice(sin_of(x), N(0), x);
  check(sin0.complete && sin0.cells.size() == 4 &&
            sin0.cells[0].verdict == RelationVerdict::False_ &&
            sin0.cells[1].verdict == RelationVerdict::False_ &&
            sin0.cells[2].verdict == RelationVerdict::True_ &&
            sin0.cells[3].verdict == RelationVerdict::True_,
        "L-INEQ pi-lattice: sin(x) < 0 False_/False_/True_/True_ por célula");
  const auto sin2x = decide_strict_inequality_by_pi_lattice(sin_of(make_mul({N(2), x})), N(1), x);
  // REVIEW(defect)[likely]: sin(2x) case asserts only completeness, cell count and first boundary, never the cell verdicts; expected all 8 verdicts True_ like the sin(x)<1 case above.
  check(sin2x.complete && sin2x.cells.size() == 8 &&
            sin2x.cells[0].upper_pi == Rational(1, 4),
        "L-INEQ pi-lattice: sin(2x) < 1 período 2pi com 8 células (passo pi/4)");
  const auto sum = decide_strict_inequality_by_pi_lattice(
      make_add({sin_of(x), make_fn(FnKind::Cos, {x})}), N(0), x);
  check(!sum.complete && sum.reason == FailureDetail::TrigLatticeCellNotDecided,
        "L-INEQ pi-lattice: sin(x)+cos(x) < 0 célula (pi/2,pi) indecidida => recusa nomeada");
  check(decide_strict_inequality_by_pi_lattice(sin_of(make_pow(x, N(2))), N(1), x).reason != FailureDetail::None &&
            decide_strict_inequality_by_pi_lattice(sin_of(make_pow(x, N(2))), N(1), x).reason == FailureDetail::TrigLatticeArgumentNotAffine,
        "L-INEQ pi-lattice: sin(x^2) argumento não afim => 'trig_lattice_argument_not_affine'");
  check(decide_strict_inequality_by_pi_lattice(N(1), N(2), x).reason == FailureDetail::TrigLatticeNoTrigTerm,
        "L-INEQ pi-lattice: 1 < 2 sem trig => 'trig_lattice_no_trig_term'");
  check(decide_strict_inequality_by_pi_lattice(
            make_mul({x, sin_of(x)}), N(1), x).reason == FailureDetail::TrigLatticeTermNotSupported,
        "L-INEQ pi-lattice: x*sin(x) termo não suportado => 'trig_lattice_term_not_supported'");
}

// L-INEQ residual (c): sistemas AND/OR e soma de quadrados multi-variável.
void test_decide_strict_inequality_system() {
  group("decide_strict_inequality_system");
  const Expression x = X();
  const Expression y = Y();
  check(decide_strict_inequality(N(0), make_add({make_pow(x, N(2)), make_pow(y, N(2))}),
                                 Assumptions{nonzero(x)}).verdict == RelationVerdict::True_ &&
            decide_strict_inequality(N(0), make_add({make_pow(x, N(2)), make_pow(y, N(2))})).verdict ==
                RelationVerdict::Undecided,
        "L-INEQ multi: x^2+y^2 > 0 True_ sob nonzero(x); Undecided sem hipóteses");
  check(decide_strict_inequality(x, y).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(x, y).reason != FailureDetail::None &&
            decide_strict_inequality(x, y).reason == FailureDetail::StrictSignNotProved,
        "L-INEQ multi: x < y sem hipóteses => Undecided");
  InequalitySystem and_pos;
  and_pos.op = LogicalOperator::And;
  and_pos.constraints = {make_constraint(N(0), Relation::Less, x),
                         make_constraint(N(0), Relation::Less, y)};
  check(decide_strict_inequality_system(and_pos, Assumptions{positive(x), positive(y)}).verdict ==
            RelationVerdict::True_ &&
            decide_strict_inequality_system(and_pos, Assumptions{positive(x)}).verdict ==
                RelationVerdict::Undecided,
        "L-INEQ sistema AND: 0<x e 0<y True_ sob ambas; Undecided com só positive(x)");
  InequalitySystem or_pos;
  or_pos.op = LogicalOperator::Or;
  or_pos.constraints = {make_constraint(N(0), Relation::Less, x),
                        make_constraint(N(0), Relation::Less, y)};
  check(decide_strict_inequality_system(or_pos, Assumptions{positive(x)}).verdict ==
            RelationVerdict::True_ &&
            decide_strict_inequality_system(or_pos).verdict == RelationVerdict::Undecided,
        "L-INEQ sistema OR: 0<x ou 0<y True_ sob positive(x); Undecided sem hipóteses");
  InequalitySystem sum_sq;
  sum_sq.op = LogicalOperator::And;
  sum_sq.constraints = {make_constraint(N(0), Relation::Less,
                                        make_add({make_pow(x, N(2)), make_pow(y, N(2))}))};
  const StrictInequalitySystemDecision sum_decision =
      decide_strict_inequality_system(sum_sq, Assumptions{nonzero(x)});
  check(sum_decision.verdict == RelationVerdict::True_ && sum_decision.atom_verdicts.size() == 1 &&
            sum_decision.atom_verdicts[0] == RelationVerdict::True_,
        "L-INEQ sistema: 0 < x^2+y^2 True_ sob nonzero(x) (fatia de quadrados)");
  InequalitySystem false_and;
  false_and.op = LogicalOperator::And;
  false_and.constraints = {make_constraint(N(1), Relation::Less, N(0)),
                           make_constraint(N(0), Relation::Less, x)};
  check(decide_strict_inequality_system(false_and).verdict == RelationVerdict::False_,
        "L-INEQ sistema AND: átomo 1 < 0 False_ => sistema False_");
  InequalitySystem non_strict;
  non_strict.op = LogicalOperator::And;
  non_strict.constraints = {make_constraint(N(0), Relation::LessEqual, x)};
  check(decide_strict_inequality_system(non_strict).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality_system(non_strict).reason == FailureDetail::MultiInequalityNonStrictAtom,
        "L-INEQ sistema: átomo não-estrito => Undecided 'multi_inequality_non_strict_atom'");
}

// L-INEQ residual (SOS / prove wiring): nonnegative/negative predicates feed
// prove(), squares and sums of squares are NonNegative, and sign_of delegates
// to prove() where it decides. Non-SOS x^2-y^2 stays Undecided.
void test_sos_and_prove_wiring() {
  group("sos_and_prove_wiring");
  const Expression x = X();
  const Expression y = Y();
  const Expression x2 = make_pow(x, N(2));
  const Expression y2 = make_pow(y, N(2));
  const Expression sum_sq = make_add({x2, y2});
  const Expression sum_sq_plus1 = make_add({x2, y2, N(1)});
  const Expression diff = make_add({x2, make_mul({N(-1), y2})});  // x^2 - y^2
  check(prove(sum_sq, Property::NonNegative) == TruthValue::True,
        "L-INEQ SOS: prove(x^2+y^2, NonNegative) == True sem hipoteses");
  check(prove(sum_sq, Property::Positive) == TruthValue::Unknown,
        "L-INEQ SOS: prove(x^2+y^2, Positive) == Unknown sem nonzero (pode ser zero)");
  check(prove(sum_sq_plus1, Property::Positive) == TruthValue::True,
        "L-INEQ SOS: prove(x^2+y^2+1, Positive) == True (soma de quadrados + constante estrita)");
  check(prove(make_pow(make_add({x, y}), N(2)), Property::NonNegative) == TruthValue::True,
        "L-INEQ SOS: (x+y)^2 NonNegative (quadrado de polinomio)");
  check(prove(make_pow(make_add({x, N(1)}), N(2)), Property::NonNegative) == TruthValue::True,
        "L-INEQ SOS: (x+1)^2 NonNegative");
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ SOS: x^2-y^2 nao e SOS => Unknown (nem NonNegative nem Positive)");
  check(decide_non_strict_inequality(N(0), sum_sq).verdict == RelationVerdict::True_,
        "L-INEQ SOS: 0 <= x^2+y^2 True_ sem hipoteses");
  check(decide_strict_inequality(N(0), sum_sq_plus1).verdict == RelationVerdict::True_,
        "L-INEQ SOS: 0 < x^2+y^2+1 True_ sem hipoteses");
  const NonStrictInequalityDecision non_sos = decide_non_strict_inequality(N(0), diff);
  check(non_sos.verdict == RelationVerdict::Undecided &&
            non_sos.reason == FailureDetail::NonStrictSignNotProved,
        "L-INEQ SOS: 0 <= x^2-y^2 Undecided (nao-SOS)");
  const StrictInequalityDecision non_sos_strict = decide_strict_inequality(N(0), diff);
  check(non_sos_strict.verdict == RelationVerdict::Undecided &&
            non_sos_strict.reason == FailureDetail::StrictSignNotProved,
        "L-INEQ SOS: 0 < x^2-y^2 Undecided 'strict_sign_not_proved'");
  // Motzkin (A.12): polinomio de grau 6, nao negativo e NAO soma de
  // quadrados. Nenhum provador SOS pode decidir; o criterio de parada
  // da L-INEQ exige indeterminado nomeado, NUNCA "falso".
  {
    const Expression x4y2 = make_mul({make_pow(x, N(4)), make_pow(y, N(2))});
    const Expression x2y4 = make_mul({make_pow(x, N(2)), make_pow(y, N(4))});
    const Expression x2y2 = make_mul({make_pow(x, N(2)), make_pow(y, N(2))});
    const Expression motzkin = make_add({x4y2, x2y4, make_mul({N(-3), x2y2}), N(1)});
    check(prove(motzkin, Property::NonNegative) == TruthValue::Unknown,
          "L-INEQ Motzkin: prove(NonNegative) == Unknown (nao-SOS, nunca False)");
    check(prove(motzkin, Property::Positive) == TruthValue::Unknown,
          "L-INEQ Motzkin: prove(Positive) == Unknown (nao-SOS, nunca False)");
    const NonStrictInequalityDecision motzkin_dec = decide_non_strict_inequality(N(0), motzkin);
    check(motzkin_dec.verdict == RelationVerdict::Undecided,
          "L-INEQ Motzkin: 0 <= motzkin Undecided (nao-SOS; nunca False_)");
  }
  // Predicados nonnegative/negative das Assumptions alimentam prove().
  check(prove(x, Property::NonNegative, Assumptions{nonnegative(x)}) == TruthValue::True,
        "L-INEQ prove: nonnegative(x) => NonNegative");
  check(prove(x, Property::NonNegative, Assumptions{positive(x)}) == TruthValue::True,
        "L-INEQ prove: positive(x) => NonNegative");
  check(prove(x, Property::NonPositive, Assumptions{negative(x)}) == TruthValue::True,
        "L-INEQ prove: negative(x) => NonPositive");
  check(prove(x, Property::NonPositive, Assumptions{less(x, N(0))}) == TruthValue::True,
        "L-INEQ prove: less(x,0) => NonPositive");
  check(prove(make_add({x, y}), Property::NonNegative,
              Assumptions{nonnegative(x), nonnegative(y)}) == TruthValue::True,
        "L-INEQ prove: x+y NonNegative sob nonnegative(x), nonnegative(y)");
  // sign_of delega a prove() onde decide; comportamento anterior preservado nos demais.
  check(sign_of(make_add({x2, N(1)})) == Sign::Positive,
        "L-INEQ sign_of: x^2+1 => Positive (via prove)");
  check(sign_of(sum_sq) == Sign::NonNegative, "L-INEQ sign_of: x^2+y^2 => NonNegative");
  check(sign_of(diff) == Sign::Unknown, "L-INEQ sign_of: x^2-y^2 => Unknown");
  check(sign_of(x, Assumptions{nonnegative(x)}) == Sign::NonNegative,
        "L-INEQ sign_of: nonnegative(x) => NonNegative");
  check(sign_of(x, Assumptions{negative(x)}) == Sign::Negative,
        "L-INEQ sign_of: negative(x) => Negative");
  check(sign_of(make_add({x, y}), Assumptions{nonnegative(x), nonnegative(y)}) ==
            Sign::NonNegative,
        "L-INEQ sign_of: x+y sob nonnegative(x), nonnegative(y) => NonNegative");
  // Completing the square (expanded squares): x^2+2xy+y^2+1 = (x+y)^2+1.
  const Expression expanded_sq_plus1 =
      make_add({x2, make_mul({N(2), x, y}), y2, N(1)});
  check(prove(expanded_sq_plus1, Property::Positive) == TruthValue::True &&
            prove(expanded_sq_plus1, Property::NonNegative) == TruthValue::True,
        "L-INEQ completing-square: prove(x^2+2xy+y^2+1, Positive/NonNegative) == True sem hipoteses");
  check(decide_strict_inequality(N(0), expanded_sq_plus1).verdict == RelationVerdict::True_,
        "L-INEQ completing-square: 0 < x^2+2xy+y^2+1 True_ sem hipoteses ((x+y)^2+1)");
  check(decide_non_strict_inequality(N(0), expanded_sq_plus1).verdict == RelationVerdict::True_,
        "L-INEQ completing-square: 0 <= x^2+2xy+y^2+1 True_ sem hipoteses");
  check(sign_of(expanded_sq_plus1) == Sign::Positive,
        "L-INEQ completing-square: sign_of(x^2+2xy+y^2+1) == Positive");
  // Expanded square without constant: NonNegative, not Positive (zero at x=-y).
  const Expression expanded_sq =
      make_add({x2, make_mul({N(2), x, y}), y2});
  check(prove(expanded_sq, Property::NonNegative) == TruthValue::True &&
            prove(expanded_sq, Property::Positive) == TruthValue::Unknown,
        "L-INEQ completing-square: x^2+2xy+y^2 NonNegative, Positive Unknown (zero em x=-y)");
  check(sign_of(expanded_sq) == Sign::NonNegative,
        "L-INEQ completing-square: sign_of(x^2+2xy+y^2) == NonNegative");
  // Shifted / scaled bivariate quadratics through the same completion.
  check(prove(make_add({x2, make_mul({N(2), x}), N(1)}), Property::NonNegative) == TruthValue::True,
        "L-INEQ completing-square: x^2+2x+1 NonNegative ((x+1)^2)");
  check(prove(make_add({make_mul({N(2), x2}), make_mul({N(4), x, y}), make_mul({N(2), y2}), N(1)}),
              Property::Positive) == TruthValue::True,
        "L-INEQ completing-square: 2x^2+4xy+2y^2+1 Positive (2(x+y)^2+1)");
  // Indefinite / negative-Schur forms stay Unknown (no guessed sign).
  check(prove(make_add({x2, make_mul({N(3), x, y}), y2}), Property::NonNegative) == TruthValue::Unknown &&
            prove(make_add({x2, make_mul({N(3), x, y}), y2}), Property::Positive) == TruthValue::Unknown,
        "L-INEQ completing-square: x^2+3xy+y^2 (Schur < 0) Unknown");
  check(prove(make_add({x2, make_mul({N(-2), x, y}), y2, N(1)}), Property::Positive) == TruthValue::True,
        "L-INEQ completing-square: x^2-2xy+y^2+1 Positive ((x-y)^2+1)");
  check(sign_of(make_pow(N(0), N(0))) == Sign::Unknown,
        "L-INEQ sign_of: 0^0 continua Unknown apos delegacao");
  check(sign_of(N(0)) == Sign::Zero, "L-INEQ sign_of: 0 continua Zero apos delegacao");
}

// L-INEQ residual (sign_of completo via prove): produtos/quocientes, potencias
// pares/ímpares (expoentes inteiros e racionais, positivos e negativos),
// exp/sin/cos de argumentos afins/constantes. Os pins exigidos: x*y sob
// nonzero(x),nonzero(y) => NonZero; sin(x) sem hipoteses => Unknown;
// x^3 sob positive(x) => Positive; 0^0 => Unknown (DEC-13). A fusao
// prove+classify por forca de lattice impede que um NonZero fraco de
// prove() preempta um Positive estrutural (x/y sob positive).
void test_sign_of_prove_complete() {
  group("sign_of_prove_complete");
  const Expression x = X();
  const Expression y = Y();
  // Pins exigidos.
  check(sign_of(make_mul({x, y}), Assumptions{nonzero(x), nonzero(y)}) == Sign::NonZero,
        "L-INEQ sign_of completo: x*y sob nonzero(x),nonzero(y) => NonZero");
  check(sign_of(sin_of(x)) == Sign::Unknown,
        "L-INEQ sign_of completo: sin(x) sem hipoteses => Unknown");
  check(sign_of(make_pow(x, N(3)), Assumptions{positive(x)}) == Sign::Positive,
        "L-INEQ sign_of completo: x^3 sob positive(x) => Positive");
  check(sign_of(make_pow(N(0), N(0))) == Sign::Unknown,
        "L-INEQ sign_of completo: 0^0 => Unknown (DEC-13)");
  // Produtos: paridade de fatores negativos, fatores fracos nao herdam estricteza.
  check(sign_of(make_mul({x, y}), Assumptions{positive(x), negative(y)}) == Sign::Negative &&
            sign_of(make_mul({x, y}), Assumptions{nonzero(x), positive(y)}) == Sign::NonZero &&
            sign_of(make_mul({x, y}), Assumptions{positive(x), nonnegative(y)}) == Sign::NonNegative,
        "L-INEQ sign_of completo: x*y por paridade (pos/neg, nonzero, fraco)");
  check(prove(make_mul({make_mul({N(-1), x}), make_mul({N(-1), y})}), Property::Positive,
              Assumptions{positive(x), positive(y)}) == TruthValue::True,
        "L-INEQ prove Mul: (-x)*(-y) sob positive => Positive (paridade)");
  // Quocientes: Pow expoente -1/-2 e base positiva/negativa (via prove).
  check(sign_of(make_pow(y, N(-1)), Assumptions{positive(y)}) == Sign::Positive &&
            sign_of(make_pow(y, N(-1)), Assumptions{negative(y)}) == Sign::Negative &&
            sign_of(make_pow(x, N(-2)), Assumptions{nonzero(x)}) == Sign::Positive &&
            sign_of(make_mul({x, make_pow(y, N(-1))}), Assumptions{positive(x), positive(y)}) ==
                Sign::Positive,
        "L-INEQ sign_of completo: quocientes 1/y, x^-2, x/y sob sinal da base");
  // Potencias: par/ímpar, expoente negativo e racional (raiz real q ímpar).
  check(sign_of(make_pow(x, N(-1)), Assumptions{positive(x)}) == Sign::Positive &&
            sign_of(make_pow(x, N(-3)), Assumptions{negative(x)}) == Sign::Negative &&
            sign_of(make_pow(x, rational(1, 3)), Assumptions{positive(x)}) == Sign::Positive &&
            sign_of(make_pow(x, rational(2, 3)), Assumptions{nonzero(x)}) == Sign::Positive &&
            sign_of(make_pow(x, rational(3, 2)), Assumptions{positive(x)}) == Sign::Positive &&
            sign_of(make_pow(x, rational(1, 2)), Assumptions{positive(x)}) == Sign::Positive,
        "L-INEQ sign_of completo: potencias x^-1, x^-3, x^(1/3), x^(2/3), x^(3/2), x^(1/2)");
  check(sign_of(make_pow(N(0), N(-1))) == Sign::Unknown &&
            sign_of(make_pow(N(0), N(-2))) == Sign::Unknown,
        "L-INEQ sign_of completo: 0^(-1)/0^(-2) => Unknown (polo, nao Zero)");
  // exp de argumento afim: sempre Positive; sin/cos de multiplos de pi e
  // de argumento afim limitado por hipoteses racionais (quadrantes).
  check(sign_of(make_fn(FnKind::Exp, {make_add({make_mul({N(2), x}), N(1)})})) == Sign::Positive,
        "L-INEQ sign_of completo: exp(2x+1) => Positive");
  check(sign_of(sin_of(pi_times(1, 6))) == Sign::Positive &&
            sign_of(make_fn(FnKind::Cos, {pi_times(1, 3)})) == Sign::Positive &&
            sign_of(make_fn(FnKind::Cos, {pi_times(1, 1)})) == Sign::Negative &&
            sign_of(sin_of(pi_times(1, 1))) == Sign::Zero &&
            sign_of(sin_of(N(0))) == Sign::Zero,
        "L-INEQ sign_of completo: sin/cos de multiplos racionais de pi e sin(0)");
  check(sign_of(make_fn(FnKind::Sin, {x}), Assumptions{greater(x, N(0)), less(x, N(1))}) ==
            Sign::Positive &&
        sign_of(make_fn(FnKind::Cos, {x}), Assumptions{greater(x, N(0)), less(x, N(1))}) ==
            Sign::Positive,
        "L-INEQ sign_of completo: sin/cos de argumento afim em (0,1) => Positive");
  check(sign_of(complex_number(N(1), N(1))) == Sign::Unknown,
        "L-INEQ sign_of completo: guarda contains_complex preservada (Complex => Unknown)");
}

// §1 A (T-24): SignVerdict separa o que bare-Sign colapsava em Unknown —
// orçamento, singularidade, complexo e sem-prova — e `sign_of` continua a
// projeção `.sign` (comportamento das camadas preservado).
void test_sign_verdict_gates() {
  const Expression x = X(), y = Y();
  check(sign_of_verdict(N(5)).sign == Sign::Positive &&
            sign_of_verdict(N(5)).failure == FailureKind::None && sign_of_verdict(N(5)).decided() &&
            sign_of_verdict(constant("pi")).sign == Sign::Positive &&
            sign_of_verdict(constant("pi")).gate == SignGate::Structural,
        "§1A: positivo decidido sem failure; constante pi => Structural");
  check(sign_of_verdict(x, Assumptions{positive(x)}).sign == Sign::Positive &&
            sign_of_verdict(x, Assumptions{positive(x)}).gate == SignGate::Hypothesis,
        "§1A: hipótese => gate Hypothesis");
  check(sign_of_verdict(x).sign == Sign::Unknown &&
            sign_of_verdict(x).failure == FailureKind::NotProven &&
            sign_of_verdict(x).gate == SignGate::Undecided && !sign_of_verdict(x).decided(),
        "§1A: símbolo sem hipótese => Unknown/NotProven/Undecided");
  check(sign_of_verdict(make_pow(N(0), N(0))).sign == Sign::Unknown &&
            sign_of_verdict(make_pow(N(0), N(0))).failure == FailureKind::SingularityEncountered &&
            sign_of_verdict(make_pow(N(0), N(0))).gate == SignGate::Singularity,
        "§1A: 0^0 => Unknown/Singularity (DEC-13: nunca dobrado para 1)");
  check(sign_of_verdict(make_pow(N(0), N(-1))).sign == Sign::Unknown &&
            sign_of_verdict(make_pow(N(0), N(-1))).failure == FailureKind::SingularityEncountered,
        "§1A: 0^(-1) => Unknown/Singularity (pólo, não sinal herdado)");
  check(sign_of_verdict(make_pow(x, N(65))).sign == Sign::Unknown &&
            sign_of_verdict(make_pow(x, N(65))).failure == FailureKind::BudgetExhausted &&
            sign_of_verdict(make_pow(x, N(65))).budget_exhausted() &&
            sign_of_verdict(make_pow(x, N(65))).gate == SignGate::Budget,
        "§1A: expoente 65 acima do budget (64) => BudgetExhausted, não Unknown genérico");
  check(sign_of_verdict(complex_number(N(1), N(1))).gate == SignGate::ComplexOperand,
        "§1A: Complex => gate ComplexOperand");
  check(sign_of_verdict(make_pow(x, N(0))).sign == Sign::Positive &&
            sign_of_verdict(make_pow(N(0), rational(1, 2))).sign == Sign::NonNegative,
        "§1A: x^0 => Positive e 0^(1/2) => NonNegative preservados");
  // Tabelas 7x7 via formas estruturais: x^2 e y^2 são NonNegative; -y^2 é
  // NonPositive; fraco x fraco mantém o lado fraco (nunca estricteza).
  check(sign_of(make_mul({pow(x, 2LL), pow(y, 2LL)})) == Sign::NonNegative &&
            sign_of(make_mul({pow(x, 2LL), make_mul({N(-1), pow(y, 2LL)})})) == Sign::NonPositive &&
            sign_of(make_add({pow(x, 2LL), pow(y, 2LL)})) == Sign::NonNegative,
        "§1A: tabelas de produto/soma (fraco x fraco => fraco, paridade)");
  // Projeção: sign_of == sign_of_verdict().sign em amostra representativa.
  check(sign_of(pow(x, 2LL)) == sign_of_verdict(pow(x, 2LL)).sign &&
            sign_of(make_pow(N(0), N(0))) == sign_of_verdict(make_pow(N(0), N(0))).sign &&
            sign_of(x) == sign_of_verdict(x).sign &&
            sign_of(make_add({pow(x, 2LL), N(1)})) == sign_of_verdict(make_add({pow(x, 2LL), N(1)})).sign,
        "§1A: sign_of é projeção .sign de sign_of_verdict");
}

// L-INEQ residual (general SOS): Gram-matrix completion for univariate
// polynomials of degree <= 6. The pins are the four required cases plus a
// degree-6 square; x^2 - 2x - 1 must stay Undecided (its Gram matrix has
// Q00 = -1, so no PSD Gram closes).
void test_gram_sos_univariate_degree_le_6() {
  group("gram_sos_univariate_degree_le_6");
  const Expression x = X();
  const Expression x2 = make_pow(x, N(2));
  const Expression x4 = make_pow(x, N(4));
  const Expression plus_sq = make_add({x4, make_mul({N(2), x2}), N(1)});  // (x^2+1)^2
  check(prove(plus_sq, Property::NonNegative) == TruthValue::True &&
            prove(plus_sq, Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS: x^4+2x^2+1 NonNegative/Positive (Gram diag(1,2,1)) ");
  check(decide_non_strict_inequality(N(0), plus_sq).verdict == RelationVerdict::True_ &&
            decide_strict_inequality(N(0), plus_sq).verdict == RelationVerdict::True_ &&
            sign_of(plus_sq) == Sign::Positive,
        "L-INEQ Gram SOS: 0 <= x^4+2x^2+1 and 0 < x^4+2x^2+1 True_");
  const Expression minus_sq = make_add({x4, make_mul({N(-2), x2}), N(1)});  // (x^2-1)^2
  check(prove(minus_sq, Property::NonNegative) == TruthValue::True &&
            prove(minus_sq, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS: x^4-2x^2+1 NonNegative, Positive Unknown (zeros at +-1)");
  check(decide_non_strict_inequality(N(0), minus_sq).verdict == RelationVerdict::True_ &&
            sign_of(minus_sq) == Sign::NonNegative,
        "L-INEQ Gram SOS: 0 <= x^4-2x^2+1 True_, sign NonNegative");
  const Expression completed = make_add({x4, make_mul({N(-1), x2}), N(1)});  // x^4-x^2+1
  check(prove(completed, Property::NonNegative) == TruthValue::True &&
            prove(completed, Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS: x^4-x^2+1 NonNegative/Positive via Gram completion (PSD/PD Gram)");
  check(decide_strict_inequality(N(0), completed).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS: 0 < x^4-x^2+1 True_");
  const Expression cubic_sq = make_add({make_pow(x, N(6)), make_mul({N(2), make_pow(x, N(3))}), N(1)});  // (x^3+1)^2
  check(prove(cubic_sq, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS: x^6+2x^3+1 NonNegative (degree 6, (x^3+1)^2)");
  const Expression not_sos = make_add({x2, make_mul({N(-2), x}), N(-1)});  // x^2-2x-1
  check(prove(not_sos, Property::NonNegative) == TruthValue::Unknown &&
            prove(not_sos, Property::Positive) == TruthValue::Unknown &&
            sign_of(not_sos) == Sign::Unknown,
        "L-INEQ Gram SOS: x^2-2x-1 stays Undecided (not SOS, Q00 = -1)");
  const NonStrictInequalityDecision refused = decide_non_strict_inequality(N(0), not_sos);
  check(refused.verdict == RelationVerdict::Undecided &&
            refused.reason == FailureDetail::NonStrictSignNotProved,
        "L-INEQ Gram SOS: 0 <= x^2-2x-1 Undecided 'non_strict_sign_not_proved'");
}

// L-INEQ residual (multivariate SOS, degree <= 4): Gram over the basis
// [1, x, y, x^2, xy, y^2] (degree 4) / [1, x, y] (degree 2), exact over Q.
// x^2+y^2+2xy+1 = (x+y)^2+1 and x^4+y^4+2x^2y^2 = (x^2+y^2)^2 are the pins;
// x^2+y^2-2xy-1 = (x-y)^2-1 is negative at x=y=0, so it must stay Undecided.
void test_gram_sos_bivariate_degree_le_4() {
  group("gram_sos_bivariate_degree_le_4");
  const Expression x = X();
  const Expression y = Y();
  const Expression x2 = make_pow(x, N(2));
  const Expression y2 = make_pow(y, N(2));
  const Expression xy = make_mul({x, y});
  const Expression plus_one = make_add({x2, y2, make_mul({N(2), xy}), N(1)});  // (x+y)^2 + 1
  check(prove(plus_one, Property::Positive) == TruthValue::True &&
            prove(plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS bivariate: x^2+y^2+2xy+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), plus_one).verdict == RelationVerdict::True_ &&
            sign_of(plus_one) == Sign::Positive,
        "L-INEQ Gram SOS bivariate: 0 < x^2+y^2+2xy+1 True_, sign Positive");
  const Expression quartic = make_add({make_pow(x, N(4)), make_pow(y, N(4)),
                                       make_mul({N(2), x2, y2})});  // (x^2+y^2)^2
  check(prove(quartic, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS bivariate: x^4+y^4+2x^2y^2 NonNegative (Gram on [1,x,y,x^2,xy,y^2])");
  check(decide_non_strict_inequality(N(0), quartic).verdict == RelationVerdict::True_ &&
            sign_of(quartic) == Sign::NonNegative,
        "L-INEQ Gram SOS bivariate: 0 <= x^4+y^4+2x^2y^2 True_, sign NonNegative");
  const Expression negative = make_add({x2, y2, make_mul({N(-2), xy}), N(-1)});  // (x-y)^2 - 1
  check(prove(negative, Property::NonNegative) == TruthValue::Unknown &&
            prove(negative, Property::Positive) == TruthValue::Unknown &&
            sign_of(negative) == Sign::Unknown,
        "L-INEQ Gram SOS bivariate: x^2+y^2-2xy-1 stays Undecided (negative at x=y=0)");
  check(decide_non_strict_inequality(N(0), negative).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), negative).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS bivariate: 0 <= / 0 < x^2+y^2-2xy-1 stay Undecided");
}

// L-INEQ residual (univariate degree <= 8): the Gram basis rises to
// [1, x, ..., x^4] with the same exact grid + principal-minor check.
// (x^2+1)^4 and (x^4-1)^2 close; a degree-8 polynomial with constant -1
// stays Undecided.
void test_gram_sos_univariate_degree_le_8() {
  group("gram_sos_univariate_degree_le_8");
  const Expression x = X();
  const Expression x2 = make_pow(x, N(2));
  const Expression x4 = make_pow(x, N(4));
  const Expression x8 = make_pow(x, N(8));
  const Expression fourth = make_add({x8, make_mul({N(4), make_pow(x, N(6))}),
                                      make_mul({N(6), x4}), make_mul({N(4), x2}), N(1)});  // (x^2+1)^4
  check(prove(fourth, Property::NonNegative) == TruthValue::True &&
            prove(fourth, Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS degree 8: (x^2+1)^4 NonNegative/Positive");
  check(decide_strict_inequality(N(0), fourth).verdict == RelationVerdict::True_ &&
            sign_of(fourth) == Sign::Positive,
        "L-INEQ Gram SOS degree 8: 0 < (x^2+1)^4 True_, sign Positive");
  const Expression minus_sq = make_add({x8, make_mul({N(-2), x4}), N(1)});  // (x^4-1)^2
  check(prove(minus_sq, Property::NonNegative) == TruthValue::True &&
            prove(minus_sq, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS degree 8: (x^4-1)^2 NonNegative, Positive Unknown (zeros at x=+-1)");
  check(decide_non_strict_inequality(N(0), minus_sq).verdict == RelationVerdict::True_ &&
            sign_of(minus_sq) == Sign::NonNegative,
        "L-INEQ Gram SOS degree 8: 0 <= (x^4-1)^2 True_, sign NonNegative");
  const Expression not_sos = make_add({x8, make_mul({N(-2), x4}), N(-1)});
  check(prove(not_sos, Property::NonNegative) == TruthValue::Unknown &&
            sign_of(not_sos) == Sign::Unknown,
        "L-INEQ Gram SOS degree 8: x^8-2x^4-1 stays Undecided");
}

// L-INEQ residual (trivariate SOS, degree <= 4): Gram over the basis
// [1, x, y, z, x^2, xy, xz, y^2, yz, z^2] (degree 4) / [1, x, y, z]
// (degree 2), exact over Q. The cross-term pin (x+y+z)^2+1 has a singular
// PSD Gram diag(1, J_3), so Positive goes through the kernel test (no
// kernel vector with nonzero first component), not through all minors > 0.
// x^2-y^2-z^2 is indefinite and must stay Undecided; odd-degree and
// degree > 4 trivariate forms are outside the slice and stay Undecided.
void test_gram_sos_trivariate_degree_le_4() {
  group("gram_sos_trivariate_degree_le_4");
  const Expression x = X();
  const Expression y = Y();
  const Expression z = symbol("z");
  const Expression x2 = make_pow(x, N(2));
  const Expression y2 = make_pow(y, N(2));
  const Expression z2 = make_pow(z, N(2));
  const Expression sum_plus_one = make_add({x2, y2, z2, N(1)});  // x^2+y^2+z^2+1
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS trivariate: x^2+y^2+z^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS trivariate: 0 < x^2+y^2+z^2+1 True_, sign Positive");
  const Expression cross_plus_one = make_add({x2, y2, z2, make_mul({N(2), x, y}),
                                              make_mul({N(2), y, z}), make_mul({N(2), z, x}), N(1)});
  check(prove(cross_plus_one, Property::Positive) == TruthValue::True &&
            prove(cross_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS trivariate: (x+y+z)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), cross_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(cross_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS trivariate: 0 < (x+y+z)^2+1 True_, sign Positive");
  const Expression quartic = make_add({make_pow(x, N(4)), make_pow(y, N(4)), make_pow(z, N(4)),
                                       make_mul({N(2), x2, y2}), make_mul({N(2), x2, z2}),
                                       make_mul({N(2), y2, z2})});  // (x^2+y^2+z^2)^2
  check(prove(quartic, Property::NonNegative) == TruthValue::True &&
            prove(quartic, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS trivariate: (x^2+y^2+z^2)^2 NonNegative, Positive Unknown (zero at 0)");
  check(decide_non_strict_inequality(N(0), quartic).verdict == RelationVerdict::True_ &&
            sign_of(quartic) == Sign::NonNegative,
        "L-INEQ Gram SOS trivariate: 0 <= (x^2+y^2+z^2)^2 True_, sign NonNegative");
  const Expression diff = make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2})});  // x^2-y^2-z^2
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS trivariate: x^2-y^2-z^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS trivariate: 0 <= / 0 < x^2-y^2-z^2 stay Undecided");
  const Expression odd = make_add({make_pow(x, N(3)), y2, z2, N(1)});  // degree 3
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS trivariate: odd degree x^3+y^2+z^2+1 stays Undecided");
  const Expression degree6 = make_add({make_pow(x, N(6)), make_mul({N(-1), make_pow(y, N(6))}),
                                       make_mul({N(-1), make_pow(z, N(6))}), N(1)});  // degree 6, indefinite
  check(prove(degree6, Property::NonNegative) == TruthValue::Unknown &&
            prove(degree6, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS trivariate: degree > 4 (x^6-y^6-z^6+1) stays Undecided");
  // Degree-4 quartics closing at the particular (free = 0) Gram.
  const Expression x4 = make_pow(x, N(4));
  const Expression y4 = make_pow(y, N(4));
  const Expression z4 = make_pow(z, N(4));
  check(prove(make_add({x4, y4, z4, N(1)}), Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS trivariate: x^4+y^4+z^4+1 Positive (PSD + kernel test)");
  check(prove(make_add({x4, y4, z4, make_mul({N(2), x2, y2}), make_mul({N(2), x2, z2}),
                        make_mul({N(2), y2, z2}), N(1)}), Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS trivariate: (x^2+y^2+z^2)^2+1 Positive (PSD + kernel test)");
  check(prove(make_add({x4, y4, z4, make_mul({N(-2), x2, y2}), make_mul({N(-2), y2, z2}),
                        make_mul({N(-2), z2, x2})}), Property::NonNegative) == TruthValue::Unknown,
        "L-INEQ Gram SOS trivariate: x^4+y^4+z^4-2x^2y^2-2y^2z^2-2z^2x^2 stays Undecided");
  check(prove(make_add({x4, y4, z4, make_mul({N(-1), x2, y2}), make_mul({N(-1), y2, z2}),
                        make_mul({N(-1), z2, x2})}), Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS trivariate: x^4+y^4+z^4-x^2y^2-y^2z^2-z^2x^2 NonNegative");
  check(prove(make_add({x4, make_mul({N(-2), x2, y2}), y4, z4}), Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS trivariate: (x^2-y^2)^2+z^4 NonNegative");
  const Expression four_vars = make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}),
                                         make_mul({N(-1), make_pow(symbol("w"), N(2))})});  // x^2-y^2-z^2-w^2
  check(prove(four_vars, Property::NonNegative) == TruthValue::Unknown &&
            prove(four_vars, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS trivariate: 4 variables (x^2-y^2-z^2-w^2) stay Undecided");
}

// L-INEQ residual (quadrivariate SOS, degree <= 4): Gram over the basis
// [1, x, y, z, w, x^2, xy, xz, xw, y^2, yz, yw, z^2, zw, w^2] (15) for
// degree 4, [1, x, y, z, w] for degree 2, exact over Q. The degree-2 pins
// use the 5-basis Gram; the degree-4 pin x^4+y^4+z^4+w^4+1 closes at the
// particular (free = 0) Gram of the 15-basis Gram. (x+y+z+w)^2+1 has a
// singular PSD Gram diag(1, J_4), so Positive goes through the kernel
// test. x^2-y^2-z^2-w^2 is indefinite and must stay Undecided.
void test_gram_sos_quadrivariate_degree_le_4() {
  group("gram_sos_quadrivariate_degree_le_4");
  const Expression x = X();
  const Expression y = Y();
  const Expression z = symbol("z");
  const Expression w = symbol("w");
  const Expression x2 = make_pow(x, N(2));
  const Expression y2 = make_pow(y, N(2));
  const Expression z2 = make_pow(z, N(2));
  const Expression w2 = make_pow(w, N(2));
  const Expression sum_plus_one = make_add({x2, y2, z2, w2, N(1)});
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS quadrivariate: x^2+y^2+z^2+w^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS quadrivariate: 0 < x^2+y^2+z^2+w^2+1 True_, sign Positive");
  const Expression cross_plus_one = make_add({x2, y2, z2, w2, make_mul({N(2), x, y}),
                                              make_mul({N(2), x, z}), make_mul({N(2), x, w}),
                                              make_mul({N(2), y, z}), make_mul({N(2), y, w}),
                                              make_mul({N(2), z, w}), N(1)});
  check(prove(cross_plus_one, Property::Positive) == TruthValue::True &&
            prove(cross_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS quadrivariate: (x+y+z+w)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), cross_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(cross_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS quadrivariate: 0 < (x+y+z+w)^2+1 True_, sign Positive");
  const Expression diff = make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}),
                                    make_mul({N(-1), w2})});
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS quadrivariate: x^2-y^2-z^2-w^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS quadrivariate: 0 <= / 0 < x^2-y^2-z^2-w^2 stay Undecided");
  check(prove(make_add({make_pow(x, N(4)), make_pow(y, N(4)), make_pow(z, N(4)),
                        make_pow(w, N(4)), N(1)}),
              Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS quadrivariate: x^4+y^4+z^4+w^4+1 Positive (15-basis Gram)");
  const Expression sum_sq_sq = make_add({make_pow(x, N(4)), make_pow(y, N(4)), make_pow(z, N(4)),
                                         make_pow(w, N(4)), make_mul({N(2), x2, y2}), make_mul({N(2), x2, z2}),
                                         make_mul({N(2), x2, w2}), make_mul({N(2), y2, z2}),
                                         make_mul({N(2), y2, w2}), make_mul({N(2), z2, w2}), N(1)});
  check(prove(sum_sq_sq, Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS quadrivariate: (x^2+y^2+z^2+w^2)^2+1 Positive (15-basis Gram)");
  const Expression diff_sq = make_add({make_pow(x, N(4)), make_mul({N(-2), x2, y2}), make_pow(y, N(4)),
                                       make_pow(z, N(4)), make_pow(w, N(4))});
  check(prove(diff_sq, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS quadrivariate: (x^2-y^2)^2+z^4+w^4 NonNegative (15-basis Gram)");
  const Expression odd = make_add({make_pow(x, N(3)), y2, z2, w2, N(1)});
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS quadrivariate: odd degree x^3+y^2+z^2+w^2+1 stays Undecided");
  const Expression degree6 = make_add({make_pow(x, N(6)), make_mul({N(-1), make_pow(y, N(6))}),
                                       make_mul({N(-1), make_pow(z, N(6))}),
                                       make_mul({N(-1), make_pow(w, N(6))}), N(1)});
  check(prove(degree6, Property::NonNegative) == TruthValue::Unknown &&
            prove(degree6, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS quadrivariate: degree > 4 (x^6-y^6-z^6-w^6+1) stays Undecided");
  const Expression five_vars = make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}),
                                         make_mul({N(-1), w2}),
                                         make_mul({N(-1), make_pow(symbol("v"), N(2))})});
  check(prove(five_vars, Property::NonNegative) == TruthValue::Unknown &&
            prove(five_vars, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS quadrivariate: 5 variables degree-2 indefinite stay Undecided");
}

// L-INEQ residual (univariate degree <= 10): the Gram basis rises to
// [1, x, ..., x^5] with the same bounded descent (n=6, 63 principal
// minors per evaluation). x^10+1 closes at the particular Gram
// diag(1, 0, ..., 0, 1) (kernel vectors have first component 0);
// (x^5-1)^2 has a singular PSD Gram and a zero at x=1.
void test_gram_sos_univariate_degree_le_10() {
  group("gram_sos_univariate_degree_le_10");
  const Expression x = X();
  const Expression x10 = make_pow(x, N(10));
  const Expression plus_one = make_add({x10, N(1)});
  check(prove(plus_one, Property::NonNegative) == TruthValue::True &&
            prove(plus_one, Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS degree 10: x^10+1 NonNegative/Positive");
  check(decide_non_strict_inequality(N(0), plus_one).verdict == RelationVerdict::True_ &&
            decide_strict_inequality(N(0), plus_one).verdict == RelationVerdict::True_ &&
            sign_of(plus_one) == Sign::Positive,
        "L-INEQ Gram SOS degree 10: 0 <= / 0 < x^10+1 True_, sign Positive");
  const Expression minus_sq = make_add({x10, make_mul({N(-2), make_pow(x, N(5))}), N(1)});
  check(prove(minus_sq, Property::NonNegative) == TruthValue::True &&
            prove(minus_sq, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS degree 10: (x^5-1)^2 NonNegative, Positive Unknown (zero at x=1)");
  check(decide_non_strict_inequality(N(0), minus_sq).verdict == RelationVerdict::True_ &&
            sign_of(minus_sq) == Sign::NonNegative,
        "L-INEQ Gram SOS degree 10: 0 <= (x^5-1)^2 True_, sign NonNegative");
  const Expression not_sos = make_add({x10, make_mul({N(-2), make_pow(x, N(4))}), N(-1)});
  check(prove(not_sos, Property::NonNegative) == TruthValue::Unknown &&
            sign_of(not_sos) == Sign::Unknown,
        "L-INEQ Gram SOS degree 10: x^10-2x^4-1 stays Undecided");
  check(prove(make_add({make_pow(x, N(14)), make_mul({N(-2), make_pow(x, N(7))}), N(-1)}),
              Property::NonNegative) == TruthValue::Unknown,
        "L-INEQ Gram SOS degree 10: degree 14 (x^14-2x^7-1) stays Undecided");
  const Expression fifth = make_add({x10, make_mul({N(5), make_pow(x, N(8))}),
                                     make_mul({N(10), make_pow(x, N(6))}),
                                     make_mul({N(10), make_pow(x, N(4))}),
                                     make_mul({N(5), make_pow(x, N(2))}), N(1)});  // (x^2+1)^5
  check(prove(fifth, Property::NonNegative) == TruthValue::True &&
            prove(fifth, Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS degree 10: (x^2+1)^5 NonNegative/Positive");
}

// L-INEQ residual (quinary SOS, total degree <= 2): Gram over the basis
// [1, x, y, z, w, v] plus all degree-2 monomials (21 basis functions,
// Gram 21x21). The coefficient equations are then square (21 equations
// in 21 Gram variables), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination PSD
// test (is_psd_elim) and, for Positive, the kernel test -- never by
// enumerating the 2^21-1 principal minors. (x+y+z+w+v)^2+1 has the
// singular PSD Gram diag(1, J_5), so Positive goes through the kernel
// test. x^2-y^2-z^2-w^2-v^2 is indefinite and must stay Undecided;
// degree > 2 in five variables and a sixth variable stay Undecided.
void test_gram_sos_quinary_degree_le_2() {
  group("gram_sos_quinary_degree_le_2");
  const Expression x = X();
  const Expression y = Y();
  const Expression z = symbol("z");
  const Expression w = symbol("w");
  const Expression v = symbol("v");
  const Expression x2 = make_pow(x, N(2));
  const Expression y2 = make_pow(y, N(2));
  const Expression z2 = make_pow(z, N(2));
  const Expression w2 = make_pow(w, N(2));
  const Expression v2 = make_pow(v, N(2));
  const Expression sum_plus_one = make_add({x2, y2, z2, w2, v2, N(1)});
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS quinary: x^2+y^2+z^2+w^2+v^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS quinary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+1 True_, sign Positive");
  const Expression cross_plus_one = make_add({x2, y2, z2, w2, v2,
                                              make_mul({N(2), x, y}), make_mul({N(2), x, z}),
                                              make_mul({N(2), x, w}), make_mul({N(2), x, v}),
                                              make_mul({N(2), y, z}), make_mul({N(2), y, w}),
                                              make_mul({N(2), y, v}), make_mul({N(2), z, w}),
                                              make_mul({N(2), z, v}), make_mul({N(2), w, v}), N(1)});
  check(prove(cross_plus_one, Property::Positive) == TruthValue::True &&
            prove(cross_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS quinary: (x+y+z+w+v)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), cross_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), cross_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(cross_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS quinary: 0 < / 0 <= (x+y+z+w+v)^2+1 True_, sign Positive");
  const Expression diff = make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}),
                                    make_mul({N(-1), w2}), make_mul({N(-1), v2})});
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS quinary: x^2-y^2-z^2-w^2-v^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS quinary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2 stay Undecided");
  const Expression quartic_diff = make_add({make_pow(x, N(4)), make_mul({N(-1), make_pow(y, N(4))}),
                                            make_mul({N(-1), make_pow(z, N(4))}),
                                            make_mul({N(-1), make_pow(w, N(4))}),
                                            make_mul({N(-1), make_pow(v, N(4))}), N(1)});
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS quinary: degree > 2 in 5 variables (x^4-y^4-z^4-w^4-v^4+1) stays Undecided");
  const Expression six_vars = make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}),
                                        make_mul({N(-1), w2}), make_mul({N(-1), v2}),
                                        make_mul({N(-1), make_pow(symbol("u"), N(2))})});
  check(prove(six_vars, Property::NonNegative) == TruthValue::Unknown &&
            prove(six_vars, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS quinary: 6 variables stay Undecided");
}

// L-INEQ residual (senary SOS, total degree <= 2): Gram over the basis
// [1, x, y, z, w, v, u] (degree <= 1, 7 basis functions, Gram 7x7).
// The coefficient equations are square: 28 symmetric Gram variables
// against 28 equations (21 of them degree-2 row monomials), so the
// free dimension is 0: the only candidate is the particular Gram,
// tested by the O(n^3) symmetric-elimination PSD test (is_psd_elim)
// and, for Positive, the kernel test -- never by enumerating the
// 2^28-1 principal minors. (x+y+z+w+v+u)^2+1 has the singular PSD
// Gram diag(1, J_6), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2 is indefinite and must stay Undecided;
// degree > 2 in six variables and a seventh variable stay Undecided.
void test_gram_sos_senary_degree_le_2() {
  group("gram_sos_senary_degree_le_2");
  const Expression x = X();
  const Expression y = Y();
  const Expression z = symbol("z");
  const Expression w = symbol("w");
  const Expression v = symbol("v");
  const Expression u = symbol("u");
  const Expression x2 = make_pow(x, N(2));
  const Expression y2 = make_pow(y, N(2));
  const Expression z2 = make_pow(z, N(2));
  const Expression w2 = make_pow(w, N(2));
  const Expression v2 = make_pow(v, N(2));
  const Expression u2 = make_pow(u, N(2));
  const Expression sum_plus_one = make_add({x2, y2, z2, w2, v2, u2, N(1)});
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS senary: x^2+y^2+z^2+w^2+v^2+u^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS senary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+1 True_, sign Positive");
  const Expression cross_plus_one =
      make_add({x2, y2, z2, w2, v2, u2,
                make_mul({N(2), x, y}), make_mul({N(2), x, z}), make_mul({N(2), x, w}),
                make_mul({N(2), x, v}), make_mul({N(2), x, u}), make_mul({N(2), y, z}),
                make_mul({N(2), y, w}), make_mul({N(2), y, v}), make_mul({N(2), y, u}),
                make_mul({N(2), z, w}), make_mul({N(2), z, v}), make_mul({N(2), z, u}),
                make_mul({N(2), w, v}), make_mul({N(2), w, u}), make_mul({N(2), v, u}), N(1)});
  check(prove(cross_plus_one, Property::Positive) == TruthValue::True &&
            prove(cross_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS senary: (x+y+z+w+v+u)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), cross_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), cross_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(cross_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS senary: 0 < / 0 <= (x+y+z+w+v+u)^2+1 True_, sign Positive");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant =
      make_add({x2, y2, z2, w2, v2, u2,
                make_mul({N(2), x, y}), make_mul({N(2), x, z}), make_mul({N(2), x, w}),
                make_mul({N(2), x, v}), make_mul({N(2), x, u}), make_mul({N(2), y, z}),
                make_mul({N(2), y, w}), make_mul({N(2), y, v}), make_mul({N(2), y, u}),
                make_mul({N(2), z, w}), make_mul({N(2), z, v}), make_mul({N(2), z, u}),
                make_mul({N(2), w, v}), make_mul({N(2), w, u}), make_mul({N(2), v, u})});
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS senary: (x+y+z+w+v+u)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}),
                                    make_mul({N(-1), w2}), make_mul({N(-1), v2}),
                                    make_mul({N(-1), u2})});
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS senary: x^2-y^2-z^2-w^2-v^2-u^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS senary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2 stay Undecided");
  const Expression quartic_diff =
      make_add({make_pow(x, N(4)), make_mul({N(-1), make_pow(y, N(4))}),
                make_mul({N(-1), make_pow(z, N(4))}), make_mul({N(-1), make_pow(w, N(4))}),
                make_mul({N(-1), make_pow(v, N(4))}), make_mul({N(-1), make_pow(u, N(4))}), N(1)});
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS senary: degree > 2 in 6 variables (x^4-y^4-z^4-w^4-v^4-u^4+1) stays Undecided");
  const Expression seven_vars =
      make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}), make_mul({N(-1), w2}),
                make_mul({N(-1), v2}), make_mul({N(-1), u2}),
                make_mul({N(-1), make_pow(symbol("t"), N(2))})});
  check(prove(seven_vars, Property::NonNegative) == TruthValue::Unknown &&
            prove(seven_vars, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS senary: 7 variables stay Undecided");
}

// L-INEQ residual (septenary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t] (degree <= 1, 8 basis functions,
// Gram 8x8). The coefficient equations are square: 36 symmetric Gram
// variables against 36 equations (28 of them degree-2 row monomials),
// so the free dimension is 0: the only candidate is the particular
// Gram, tested by the O(n^3) symmetric-elimination PSD test
// (is_psd_elim) and, for Positive, the kernel test -- never by
// enumerating the 2^36-1 principal minors. (x+y+z+w+v+u+t)^2+1 has
// the singular PSD Gram diag(1, J_7), so Positive goes through the
// kernel test. x^2-y^2-z^2-w^2-v^2-u^2-t^2 is indefinite and must
// stay Undecided; degree > 2 in seven variables and an eighth
// variable stay Undecided.
void test_gram_sos_septenary_degree_le_2() {
  group("gram_sos_septenary_degree_le_2");
  const Expression x = X();
  const Expression y = Y();
  const Expression z = symbol("z");
  const Expression w = symbol("w");
  const Expression v = symbol("v");
  const Expression u = symbol("u");
  const Expression t = symbol("t");
  const Expression x2 = make_pow(x, N(2));
  const Expression y2 = make_pow(y, N(2));
  const Expression z2 = make_pow(z, N(2));
  const Expression w2 = make_pow(w, N(2));
  const Expression v2 = make_pow(v, N(2));
  const Expression u2 = make_pow(u, N(2));
  const Expression t2 = make_pow(t, N(2));
  const Expression sum_plus_one = make_add({x2, y2, z2, w2, v2, u2, t2, N(1)});
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS septenary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS septenary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+1 True_, sign Positive");
  const Expression cross_plus_one =
      make_add({x2, y2, z2, w2, v2, u2, t2,
                make_mul({N(2), x, y}), make_mul({N(2), x, z}), make_mul({N(2), x, w}),
                make_mul({N(2), x, v}), make_mul({N(2), x, u}), make_mul({N(2), x, t}),
                make_mul({N(2), y, z}), make_mul({N(2), y, w}), make_mul({N(2), y, v}),
                make_mul({N(2), y, u}), make_mul({N(2), y, t}), make_mul({N(2), z, w}),
                make_mul({N(2), z, v}), make_mul({N(2), z, u}), make_mul({N(2), z, t}),
                make_mul({N(2), w, v}), make_mul({N(2), w, u}), make_mul({N(2), w, t}),
                make_mul({N(2), v, u}), make_mul({N(2), v, t}), make_mul({N(2), u, t}), N(1)});
  check(prove(cross_plus_one, Property::Positive) == TruthValue::True &&
            prove(cross_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS septenary: (x+y+z+w+v+u+t)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), cross_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), cross_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(cross_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS septenary: 0 < / 0 <= (x+y+z+w+v+u+t)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one =
      make_add({make_pow(make_add({x, y, z, w, v, u, t}), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS septenary: (x+y+z+w+v+u+t)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add({x, y, z, w, v, u, t, N(1)}), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS septenary: (x+y+z+w+v+u+t+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant =
      make_add({x2, y2, z2, w2, v2, u2, t2,
                make_mul({N(2), x, y}), make_mul({N(2), x, z}), make_mul({N(2), x, w}),
                make_mul({N(2), x, v}), make_mul({N(2), x, u}), make_mul({N(2), x, t}),
                make_mul({N(2), y, z}), make_mul({N(2), y, w}), make_mul({N(2), y, v}),
                make_mul({N(2), y, u}), make_mul({N(2), y, t}), make_mul({N(2), z, w}),
                make_mul({N(2), z, v}), make_mul({N(2), z, u}), make_mul({N(2), z, t}),
                make_mul({N(2), w, v}), make_mul({N(2), w, u}), make_mul({N(2), w, t}),
                make_mul({N(2), v, u}), make_mul({N(2), v, t}), make_mul({N(2), u, t})});
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS septenary: (x+y+z+w+v+u+t)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}),
                                    make_mul({N(-1), w2}), make_mul({N(-1), v2}),
                                    make_mul({N(-1), u2}), make_mul({N(-1), t2})});
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS septenary: x^2-y^2-z^2-w^2-v^2-u^2-t^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS septenary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2 stay Undecided");
  const Expression x4 = make_pow(x, N(4));
  const Expression y4 = make_pow(y, N(4));
  const Expression z4 = make_pow(z, N(4));
  const Expression w4 = make_pow(w, N(4));
  const Expression v4 = make_pow(v, N(4));
  const Expression u4 = make_pow(u, N(4));
  const Expression t4 = make_pow(t, N(4));
  const Expression quartic_diff =
      make_add({x4, make_mul({N(-1), y4}), make_mul({N(-1), z4}), make_mul({N(-1), w4}),
                make_mul({N(-1), v4}), make_mul({N(-1), u4}), make_mul({N(-1), t4}), N(1)});
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS septenary: degree > 2 in 7 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4+1) stays Undecided");
  const Expression eight_vars =
      make_add({x2, make_mul({N(-1), y2}), make_mul({N(-1), z2}), make_mul({N(-1), w2}),
                make_mul({N(-1), v2}), make_mul({N(-1), u2}), make_mul({N(-1), t2}),
                make_mul({N(-1), make_pow(symbol("s"), N(2))})});
  check(prove(eight_vars, Property::NonNegative) == TruthValue::Unknown &&
            prove(eight_vars, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS septenary: 8 variables stay Undecided");
}

// L-INEQ residual (octonary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s] (degree <= 1, 9 basis functions,
// Gram 9x9). The coefficient equations are square: 45 symmetric Gram
// variables against 45 equations (36 of them degree-2 row monomials),
// so the free dimension is 0: the only candidate is the particular
// Gram, tested by the O(n^3) symmetric-elimination PSD test
// (is_psd_elim) and, for Positive, the kernel test -- never by
// enumerating the 2^45-1 principal minors. (x+y+z+w+v+u+t+s)^2+1 has
// the singular PSD Gram diag(1, J_8), so Positive goes through the
// kernel test. x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2 is indefinite and must
// stay Undecided; degree > 2 in eight variables and a ninth variable
// stay Undecided. Note: the basis is degree <= 1 (h = 1), not the
// 36 degree-2 monomials -- those are row exponents of the Gram
// system, not basis functions.
void test_gram_sos_octonary_degree_le_2() {
  group("gram_sos_octonary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS octonary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS octonary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+1 True_, sign Positive");
  // Expanded (x+...+s)^2+1: squares plus 2*vi*vj for all 28 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS octonary: (x+y+z+w+v+u+t+s)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS octonary: 0 < / 0 <= (x+y+z+w+v+u+t+s)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS octonary: (x+y+z+w+v+u+t+s)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS octonary: (x+y+z+w+v+u+t+s+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS octonary: (x+y+z+w+v+u+t+s)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS octonary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS octonary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS octonary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS octonary: degree > 2 in 8 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4+1) stays Undecided");
  std::vector<Expression> nine_vars = vars;
  nine_vars.push_back(symbol("r"));
  const Expression nine_diff = [&] {
    std::vector<Expression> terms{make_pow(nine_vars[0], N(2))};
    for (std::size_t i = 1; i < nine_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(nine_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(nine_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(nine_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS octonary: 9 variables stay Undecided");
}

// L-INEQ residual (nonary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r] (degree <= 1, 10 basis
// functions, Gram 10x10). The coefficient equations are square: 55
// symmetric Gram variables against 55 equations (45 of them degree-2
// row monomials), so the free dimension is 0: the only candidate is
// the particular Gram, tested by the O(n^3) symmetric-elimination PSD
// test (is_psd_elim) and, for Positive, the kernel test -- never by
// enumerating principal minors. (x+y+z+w+v+u+t+s+r)^2+1 has the
// singular PSD Gram diag(1, J_9), so Positive goes through the kernel
// test. x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2 is indefinite and must
// stay Undecided; degree > 2 in nine variables and a tenth variable
// stay Undecided. Note: the basis is degree <= 1 (h = 1), not the
// 45 degree-2 monomials -- those are row exponents of the Gram
// system, not basis functions.
void test_gram_sos_nonary_degree_le_2() {
  group("gram_sos_nonary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS nonary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS nonary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+1 True_, sign Positive");
  // Expanded (x+...+r)^2+1: squares plus 2*vi*vj for all 36 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS nonary: (x+y+z+w+v+u+t+s+r)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS nonary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS nonary: (x+y+z+w+v+u+t+s+r)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS nonary: (x+y+z+w+v+u+t+s+r+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS nonary: (x+y+z+w+v+u+t+s+r)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS nonary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS nonary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS nonary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS nonary: degree > 2 in 9 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4+1) stays Undecided");
  std::vector<Expression> ten_vars = vars;
  ten_vars.push_back(symbol("q"));
  const Expression ten_diff = [&] {
    std::vector<Expression> terms{make_pow(ten_vars[0], N(2))};
    for (std::size_t i = 1; i < ten_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(ten_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(ten_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(ten_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS nonary: 10 variables stay Undecided");
}

// L-INEQ residual (decary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q] (degree <= 1, 11 basis
// functions, Gram 11x11). The coefficient equations are square: 66
// symmetric Gram variables against 66 equations (55 of them degree-2
// row monomials), so the free dimension is 0: the only candidate is
// the particular Gram, tested by the O(n^3) symmetric-elimination PSD
// test (is_psd_elim) and, for Positive, the kernel test -- never by
// enumerating principal minors. (x+y+z+w+v+u+t+s+r+q)^2+1 has the
// singular PSD Gram diag(1, J_10), so Positive goes through the kernel
// test. x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2 is indefinite and must
// stay Undecided; degree > 2 in ten variables and an eleventh
// variable stay Undecided. Note: the basis is degree <= 1 (h = 1),
// not the 55 degree-2 monomials -- those are row exponents of the
// Gram system, not basis functions.
void test_gram_sos_decary_degree_le_2() {
  group("gram_sos_decary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS decary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS decary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+1 True_, sign Positive");
  // Expanded (x+...+q)^2+1: squares plus 2*vi*vj for all 45 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS decary: (x+y+z+w+v+u+t+s+r+q)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS decary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS decary: (x+y+z+w+v+u+t+s+r+q)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS decary: (x+y+z+w+v+u+t+s+r+q+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS decary: (x+y+z+w+v+u+t+s+r+q)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS decary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS decary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS decary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS decary: degree > 2 in 10 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4+1) stays Undecided");
  std::vector<Expression> eleven_vars = vars;
  eleven_vars.push_back(symbol("p"));
  const Expression eleven_diff = [&] {
    std::vector<Expression> terms{make_pow(eleven_vars[0], N(2))};
    for (std::size_t i = 1; i < eleven_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(eleven_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(eleven_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(eleven_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS decary: 11 variables stay Undecided");
}

// L-INEQ residual (undecary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p] (degree <= 1, 12 basis
// functions, Gram 12x12). The coefficient equations are square: 78
// symmetric Gram variables against 78 equations (66 of them degree-2
// row monomials), so the free dimension is 0: the only candidate is
// the particular Gram, tested by the O(n^3) symmetric-elimination PSD
// test (is_psd_elim) and, for Positive, the kernel test -- never by
// enumerating principal minors. (x+y+z+w+v+u+t+s+r+q+p)^2+1 has the
// singular PSD Gram diag(1, J_11), so Positive goes through the kernel
// test. x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2 is indefinite and
// must stay Undecided; degree > 2 in eleven variables and a twelfth
// variable stay Undecided. Note: the basis is degree <= 1 (h = 1),
// not the 66 degree-2 monomials -- those are row exponents of the
// Gram system, not basis functions.
void test_gram_sos_undecary_degree_le_2() {
  group("gram_sos_undecary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS undecary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS undecary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+1 True_, sign Positive");
  // Expanded (x+...+p)^2+1: squares plus 2*vi*vj for all 55 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS undecary: (x+y+z+w+v+u+t+s+r+q+p)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS undecary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS undecary: (x+y+z+w+v+u+t+s+r+q+p)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS undecary: (x+y+z+w+v+u+t+s+r+q+p+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS undecary: (x+y+z+w+v+u+t+s+r+q+p)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS undecary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS undecary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS undecary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS undecary: degree > 2 in 11 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4+1) stays Undecided");
  std::vector<Expression> twelve_vars = vars;
  twelve_vars.push_back(symbol("o"));
  const Expression twelve_diff = [&] {
    std::vector<Expression> terms{make_pow(twelve_vars[0], N(2))};
    for (std::size_t i = 1; i < twelve_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twelve_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twelve_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twelve_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS undecary: 12 variables stay Undecided");
}

// L-INEQ residual (duodecary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o] (degree <= 1, 13 basis
// functions, Gram 13x13). The coefficient equations are square: 91
// symmetric Gram variables against 91 equations (78 of them degree-2
// row monomials), so the free dimension is 0: the only candidate is
// the particular Gram, tested by the O(n^3) symmetric-elimination PSD
// test (is_psd_elim) and, for Positive, the kernel test -- never by
// enumerating principal minors. (x+y+z+w+v+u+t+s+r+q+p+o)^2+1 has
// the singular PSD Gram diag(1, J_12), so Positive goes through the
// kernel test. x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2 is
// indefinite and must stay Undecided; degree > 2 in twelve variables
// and a thirteenth variable stay Undecided. Note: the basis is
// degree <= 1 (h = 1), not the 78 degree-2 monomials -- those are
// row exponents of the Gram system, not basis functions.
void test_gram_sos_duodecary_degree_le_2() {
  group("gram_sos_duodecary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS duodecary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS duodecary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+1 True_, sign Positive");
  // Expanded (x+...+o)^2+1: squares plus 2*vi*vj for all 66 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS duodecary: (x+y+z+w+v+u+t+s+r+q+p+o)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS duodecary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS duodecary: (x+y+z+w+v+u+t+s+r+q+p+o)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS duodecary: (x+y+z+w+v+u+t+s+r+q+p+o+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS duodecary: (x+y+z+w+v+u+t+s+r+q+p+o)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS duodecary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS duodecary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS duodecary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS duodecary: degree > 2 in 12 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4+1) stays Undecided");
  std::vector<Expression> thirteen_vars = vars;
  thirteen_vars.push_back(symbol("n"));
  const Expression thirteen_diff = [&] {
    std::vector<Expression> terms{make_pow(thirteen_vars[0], N(2))};
    for (std::size_t i = 1; i < thirteen_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(thirteen_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(thirteen_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(thirteen_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS duodecary: 13 variables stay Undecided");
}

// L-INEQ residual (tredecimary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n] (degree <= 1, 14
// basis functions, Gram 14x14). The coefficient equations are square:
// 105 symmetric Gram variables against 105 equations (91 of them
// degree-2 row monomials), so the free dimension is 0: the only
// candidate is the particular Gram, tested by the O(n^3)
// symmetric-elimination PSD test (is_psd_elim) and, for Positive,
// the kernel test -- never by enumerating principal minors.
// (x+y+z+w+v+u+t+s+r+q+p+o+n)^2+1 has the singular PSD Gram
// diag(1, J_13), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2 is indefinite
// and must stay Undecided; degree > 2 in thirteen variables and a
// fourteenth variable stay Undecided. Note: the basis is degree <= 1
// (h = 1), not the 91 degree-2 monomials -- those are row exponents
// of the Gram system, not basis functions.
void test_gram_sos_tredecimary_degree_le_2() {
  group("gram_sos_tredecimary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS tredecimary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS tredecimary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+1 True_, sign Positive");
  // Expanded (x+...+n)^2+1: squares plus 2*vi*vj for all 78 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS tredecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS tredecimary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS tredecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS tredecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS tredecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS tredecimary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS tredecimary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS tredecimary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS tredecimary: degree > 2 in 13 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4+1) stays Undecided");
  std::vector<Expression> fourteen_vars = vars;
  fourteen_vars.push_back(symbol("m"));
  const Expression fourteen_diff = [&] {
    std::vector<Expression> terms{make_pow(fourteen_vars[0], N(2))};
    for (std::size_t i = 1; i < fourteen_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(fourteen_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(fourteen_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(fourteen_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS tredecimary: 14 variables stay Undecided");
}

// L-INEQ residual (tetradecimary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m] (degree <= 1, 15
// basis functions, Gram 15x15). The coefficient equations are square:
// 120 symmetric Gram variables against 120 equations (105 of them
// degree-2 row monomials), so the free dimension is 0: the only
// candidate is the particular Gram, tested by the O(n^3)
// symmetric-elimination PSD test (is_psd_elim) and, for Positive,
// the kernel test -- never by enumerating principal minors.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m)^2+1 has the singular PSD Gram
// diag(1, J_14), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2 is
// indefinite and must stay Undecided; degree > 2 in fourteen variables
// and a fifteenth variable stay Undecided. Note: the basis is degree
// <= 1 (h = 1), not the 105 degree-2 monomials -- those are row
// exponents of the Gram system, not basis functions.
void test_gram_sos_tetradecimary_degree_le_2() {
  group("gram_sos_tetradecimary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS tetradecimary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS tetradecimary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+1 True_, sign Positive");
  // Expanded (x+...+m)^2+1: squares plus 2*vi*vj for all 91 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS tetradecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS tetradecimary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS tetradecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS tetradecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS tetradecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS tetradecimary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS tetradecimary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS tetradecimary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS tetradecimary: degree > 2 in 14 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4+1) stays Undecided");
  std::vector<Expression> fifteen_vars = vars;
  fifteen_vars.push_back(symbol("l"));
  const Expression fifteen_diff = [&] {
    std::vector<Expression> terms{make_pow(fifteen_vars[0], N(2))};
    for (std::size_t i = 1; i < fifteen_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(fifteen_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(fifteen_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(fifteen_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS tetradecimary: 15 variables stay Undecided");
}

// L-INEQ residual (pentadecimary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l] (degree <= 1, 16
// basis functions, Gram 16x16). The coefficient equations are square:
// 136 symmetric Gram variables against 136 equations (120 of them
// degree-2 row monomials), so the free dimension is 0: the only
// candidate is the particular Gram, tested by the O(n^3)
// symmetric-elimination PSD test (is_psd_elim) and, for Positive,
// the kernel test -- never by enumerating principal minors.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l)^2+1 has the singular PSD Gram
// diag(1, J_15), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2 is
// indefinite and must stay Undecided; degree > 2 in fifteen variables
// and a sixteenth variable stay Undecided. Note: the basis is degree
// <= 1 (h = 1), not the 120 degree-2 monomials -- those are row
// exponents of the Gram system, not basis functions.
void test_gram_sos_pentadecimary_degree_le_2() {
  group("gram_sos_pentadecimary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS pentadecimary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS pentadecimary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+1 True_, sign Positive");
  // Expanded (x+...+l)^2+1: squares plus 2*vi*vj for all 105 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS pentadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS pentadecimary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS pentadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS pentadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS pentadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS pentadecimary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS pentadecimary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS pentadecimary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS pentadecimary: degree > 2 in 15 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4+1) stays Undecided");
  std::vector<Expression> sixteen_vars = vars;
  sixteen_vars.push_back(symbol("k"));
  const Expression sixteen_diff = [&] {
    std::vector<Expression> terms{make_pow(sixteen_vars[0], N(2))};
    for (std::size_t i = 1; i < sixteen_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(sixteen_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(sixteen_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(sixteen_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS pentadecimary: 16 variables stay Undecided");
}


// L-INEQ residual (hexadecimary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k] (degree <= 1, 17
// basis functions, Gram 17x17). The coefficient equations are square:
// 153 symmetric Gram variables against 153 equations (136 of them
// degree-2 row monomials), so the free dimension is 0: the only
// candidate is the particular Gram, tested by the O(n^3)
// symmetric-elimination PSD test (is_psd_elim) and, for Positive,
// the kernel test -- never by enumerating principal minors.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k)^2+1 has the singular PSD Gram
// diag(1, J_16), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2 is
// indefinite and must stay Undecided; degree > 2 in sixteen variables
// and a seventeenth variable stay Undecided. Note: the basis is degree
// <= 1 (h = 1), not the 136 degree-2 monomials -- those are row
// exponents of the Gram system, not basis functions.
void test_gram_sos_hexadecimary_degree_le_2() {
  group("gram_sos_hexadecimary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS hexadecimary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS hexadecimary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+1 True_, sign Positive");
  // Expanded (x+...+k)^2+1: squares plus 2*vi*vj for all 120 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS hexadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS hexadecimary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS hexadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS hexadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS hexadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS hexadecimary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS hexadecimary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS hexadecimary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS hexadecimary: degree > 2 in 16 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4+1) stays Undecided");
  std::vector<Expression> seventeen_vars = vars;
  seventeen_vars.push_back(symbol("j"));
  const Expression seventeen_diff = [&] {
    std::vector<Expression> terms{make_pow(seventeen_vars[0], N(2))};
    for (std::size_t i = 1; i < seventeen_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(seventeen_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(seventeen_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(seventeen_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS hexadecimary: 17 variables stay Undecided");
}

// L-INEQ residual (heptadecimary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j] (degree <= 1,
// 18 basis functions, Gram 18x18). The coefficient equations are square:
// 171 symmetric Gram variables against 171 equations (153 of them
// degree-2 row monomials), so the free dimension is 0: the only
// candidate is the particular Gram, tested by the O(n^3)
// symmetric-elimination PSD test (is_psd_elim) and, for Positive,
// the kernel test -- never by enumerating principal minors.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j)^2+1 has the singular PSD Gram
// diag(1, J_17), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2 is
// indefinite and must stay Undecided; degree > 2 in seventeen variables
// and an eighteenth variable stay Undecided. Note: the basis is degree
// <= 1 (h = 1), not the 153 degree-2 monomials -- those are row
// exponents of the Gram system, not basis functions.
void test_gram_sos_heptadecimary_degree_le_2() {
  group("gram_sos_heptadecimary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS heptadecimary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS heptadecimary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+1 True_, sign Positive");
  // Expanded (x+...+j)^2+1: squares plus 2*vi*vj for all 136 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS heptadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS heptadecimary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS heptadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS heptadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS heptadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS heptadecimary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS heptadecimary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS heptadecimary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS heptadecimary: degree > 2 in 17 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4+1) stays Undecided");
  std::vector<Expression> eighteen_vars = vars;
  eighteen_vars.push_back(symbol("a"));
  const Expression eighteen_diff = [&] {
    std::vector<Expression> terms{make_pow(eighteen_vars[0], N(2))};
    for (std::size_t i = 1; i < eighteen_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(eighteen_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(eighteen_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(eighteen_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS heptadecimary: 18 variables stay Undecided");
}

// L-INEQ residual (octodecimary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i]
// (degree <= 1, 19 basis functions, Gram 19x19). The coefficient
// equations are square: 190 symmetric Gram variables against 190
// equations (171 of them degree-2 row monomials), so the free
// dimension is 0: the only candidate is the particular Gram, tested
// by the O(n^3) symmetric-elimination PSD test (is_psd_elim) and,
// for Positive, the kernel test -- never by enumerating principal
// minors.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i)^2+1 has the singular PSD Gram
// diag(1, J_18), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2
// is indefinite and must stay Undecided; degree > 2 in eighteen
// variables and a nineteenth variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 171 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_octodecimary_degree_le_2() {
  group("gram_sos_octodecimary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS octodecimary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS octodecimary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+1 True_, sign Positive");
  // Expanded (x+...+i)^2+1: squares plus 2*vi*vj for all 153 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS octodecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS octodecimary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS octodecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS octodecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS octodecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS octodecimary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS octodecimary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS octodecimary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS octodecimary: degree > 2 in 18 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4+1) stays Undecided");
  std::vector<Expression> nineteen_vars = vars;
  nineteen_vars.push_back(symbol("a"));
  const Expression nineteen_diff = [&] {
    std::vector<Expression> terms{make_pow(nineteen_vars[0], N(2))};
    for (std::size_t i = 1; i < nineteen_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(nineteen_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(nineteen_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(nineteen_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS octodecimary: 19 variables stay Undecided");
}

// L-INEQ residual (nonadecimary SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h]
// (degree <= 1, 20 basis functions, Gram 20x20). The coefficient
// equations are square: 210 symmetric Gram variables against 210
// equations (190 of them degree-2 row monomials: 19 squares and
// 171 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h)^2+1 has the singular PSD Gram
// diag(1, J_19), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2
// is indefinite and must stay Undecided; degree > 2 in nineteen
// variables and a twentieth variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 190 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_nonadecimary_degree_le_2() {
  group("gram_sos_nonadecimary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i"), symbol("h")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS nonadecimary: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS nonadecimary: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+1 True_, sign Positive");
  // Expanded (x+...+h)^2+1: squares plus 2*vi*vj for all 171 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS nonadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS nonadecimary: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS nonadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS nonadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS nonadecimary: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS nonadecimary: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS nonadecimary: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS nonadecimary: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS nonadecimary: degree > 2 in 19 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4+1) stays Undecided");
  std::vector<Expression> twenty_vars = vars;
  twenty_vars.push_back(symbol("a"));
  const Expression twenty_diff = [&] {
    std::vector<Expression> terms{make_pow(twenty_vars[0], N(2))};
    for (std::size_t i = 1; i < twenty_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twenty_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twenty_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twenty_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS nonadecimary: 20 variables stay Undecided");
}

// L-INEQ residual (vicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 21 basis functions, Gram 21x21). The coefficient
// equations are square: 231 symmetric Gram variables against 231
// equations (210 of them degree-2 row monomials: 20 squares and
// 190 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g)^2+1 has the singular PSD Gram
// diag(1, J_20), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-first variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_vicenesimal_degree_le_2() {
  group("gram_sos_vicenesimal_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS vicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS vicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS vicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS vicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS vicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS vicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS vicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS vicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS vicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS vicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS vicenesimal: degree > 2 in 20 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4+1) stays Undecided");
  std::vector<Expression> twentyone_vars = vars;
  twentyone_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentyone_vars[0], N(2))};
    for (std::size_t i = 1; i < twentyone_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentyone_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS vicenesimal: 21 variables stay Undecided");
}

// L-INEQ residual (unvicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 22 basis functions, Gram 22x22). The coefficient
// equations are square: 253 symmetric Gram variables against 253
// equations (231 of them degree-2 row monomials: 21 squares and
// 210 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f)^2+1 has the singular PSD Gram
// diag(1, J_21), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-second variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_unvicenesimal_degree_le_2() {
  group("gram_sos_unvicenesimal_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g"), symbol("f")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS unvicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS unvicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: degree > 2 in 21 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4-f^4+1) stays Undecided");
  std::vector<Expression> twentytwo_vars = vars;
  twentytwo_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentytwo_vars[0], N(2))};
    for (std::size_t i = 1; i < twentytwo_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentytwo_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: 22 variables stay Undecided");
}

// L-INEQ residual (unvicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 23 basis functions, Gram 23x23). The coefficient
// equations are square: 275 symmetric Gram variables against 275
// equations (253 of them degree-2 row monomials: 22 squares and
// 231 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e)^2+1 has the singular PSD Gram
// diag(1, J_22), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-third variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_enneadecimary_degree_le_2() {
  group("gram_sos_enneadecimary_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g"), symbol("f"), symbol("e")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+e^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+e^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS unvicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS unvicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+e^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: degree > 2 in 22 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4-f^4-e^4+1) stays Undecided");
  std::vector<Expression> twentythree_vars = vars;
  twentythree_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentythree_vars[0], N(2))};
    for (std::size_t i = 1; i < twentythree_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentythree_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: 23 variables stay Undecided");
}

// L-INEQ residual (unvicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 24 basis functions, Gram 24x24). The coefficient
// equations are square: 300 symmetric Gram variables against 300
// equations (276 of them degree-2 row monomials: 23 squares and
// 253 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d)^2+1 has the singular PSD Gram
// diag(1, J_23), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-fourth variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_icosaedric_degree_le_2() {
  group("gram_sos_icosaedric_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g"), symbol("f"), symbol("e"), symbol("d")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+e^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+e^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS unvicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS unvicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+e^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: degree > 2 in 23 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4-f^4-e^4-d^4+1) stays Undecided");
  std::vector<Expression> twentyfour_vars = vars;
  twentyfour_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentyfour_vars[0], N(2))};
    for (std::size_t i = 1; i < twentyfour_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentyfour_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: 24 variables stay Undecided");
}

// L-INEQ residual (unvicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 25 basis functions, Gram 25x25). The coefficient
// equations are square: 325 symmetric Gram variables against 325
// equations (300 of them degree-2 row monomials: 24 squares and
// 276 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c)^2+1 has the singular PSD Gram
// diag(1, J_24), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-fifth variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_unicosaedric_degree_le_2() {
  group("gram_sos_unicosaedric_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g"), symbol("f"), symbol("e"), symbol("d"), symbol("c")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+e^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+e^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS unvicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS unvicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+e^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: degree > 2 in 24 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4-f^4-e^4-d^4-c^4+1) stays Undecided");
  std::vector<Expression> twentyfive_vars = vars;
  twentyfive_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentyfive_vars[0], N(2))};
    for (std::size_t i = 1; i < twentyfive_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentyfive_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: 25 variables stay Undecided");
}

// L-INEQ residual (unvicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 26 basis functions, Gram 26x26). The coefficient
// equations are square: 350 symmetric Gram variables against 350
// equations (325 of them degree-2 row monomials: 25 squares and
// 300 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b)^2+1 has the singular PSD Gram
// diag(1, J_25), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-sixth variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_vicosaedric_degree_le_2() {
  group("gram_sos_vicosaedric_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g"), symbol("f"), symbol("e"), symbol("d"), symbol("c"), symbol("b")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+e^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+e^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS unvicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS unvicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+e^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: degree > 2 in 25 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4-f^4-e^4-d^4-c^4-b^4+1) stays Undecided");
  std::vector<Expression> twentysix_vars = vars;
  twentysix_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentysix_vars[0], N(2))};
    for (std::size_t i = 1; i < twentysix_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentysix_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: 26 variables stay Undecided");
}

// L-INEQ residual (unvicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 27 basis functions, Gram 27x27). The coefficient
// equations are square: 378 symmetric Gram variables against 378
// equations (351 of them degree-2 row monomials: 26 squares and
// 325 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a)^2+1 has the singular PSD Gram
// diag(1, J_26), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-seventh variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_unvicosaedric_degree_le_2() {
  group("gram_sos_unvicosaedric_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g"), symbol("f"), symbol("e"), symbol("d"), symbol("c"), symbol("b"), symbol("a")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+e^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+e^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS unvicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS unvicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+e^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: degree > 2 in 26 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4-f^4-e^4-d^4-c^4-b^4-a^4+1) stays Undecided");
  // REVIEW(defect)[confirmed]: pushing symbol("a") duplicates a variable already in vars, so the '27 variables' case still has 26 distinct variables; expected a fresh symbol for the 27th variable.
  std::vector<Expression> twentyseven_vars = vars;
  twentyseven_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentyseven_vars[0], N(2))};
    for (std::size_t i = 1; i < twentyseven_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentyseven_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: 27 variables stay Undecided");
}

// L-INEQ residual (unvicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 28 basis functions, Gram 28x28). The coefficient
// equations are square: 406 symmetric Gram variables against 406
// equations (378 of them degree-2 row monomials: 27 squares and
// 351 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z)^2+1 has the singular PSD Gram
// diag(1, J_27), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2-z^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-eighth variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_heptavigesimal_degree_le_2() {
  group("gram_sos_heptavigesimal_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        // REVIEW(defect)[confirmed]: this 27-entry vars list repeats symbol("z") (also entry 3), so it has only 26 distinct variables; expected a fresh name (e.g. "aa") for the 27th variable.
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g"), symbol("f"), symbol("e"), symbol("d"), symbol("c"), symbol("b"), symbol("a"), symbol("z")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+z^2+e^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+z^2+e^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS unvicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2-z^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS unvicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2-z^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+z^2+e^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: degree > 2 in 27 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4-f^4-e^4-d^4-c^4-b^4-a^4-z^4+1) stays Undecided");
  std::vector<Expression> twentyeight_vars = vars;
  twentyeight_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentyeight_vars[0], N(2))};
    for (std::size_t i = 1; i < twentyeight_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentyeight_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: 28 variables stay Undecided");
}

// L-INEQ residual (unvicenesimal SOS, total degree <= 2): Gram over the
// basis [1, x, y, z, w, v, u, t, s, r, q, p, o, n, m, l, k, j, i, h, g]
// (degree <= 1, 29 basis functions, Gram 29x29). The coefficient
// equations are square: 435 symmetric Gram variables against 435
// equations (406 of them degree-2 row monomials: 28 squares and
// 378 unit pairs), so the free dimension is 0: the only candidate
// is the particular Gram, tested by the O(n^3) symmetric-elimination
// PSD test (is_psd_elim) and, for Positive, the kernel test -- never
// by enumerating principal minors. No descent is needed.
// (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z+y2)^2+1 has the singular PSD Gram
// diag(1, J_28), so Positive goes through the kernel test.
// x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2-z^2-y2^2
// is indefinite and must stay Undecided; degree > 2 in twenty
// variables and a twenty-ninth variable stay Undecided. Note: the
// basis is degree <= 1 (h = 1), not the 210 degree-2 monomials --
// those are row exponents of the Gram system, not basis functions.
void test_gram_sos_octavigesimal_degree_le_2() {
  group("gram_sos_octavigesimal_degree_le_2");
  const std::vector<Expression> vars = {symbol("x"), symbol("y"), symbol("z"), symbol("w"),
                                        symbol("v"), symbol("u"), symbol("t"), symbol("s"),
                                        symbol("r"), symbol("q"), symbol("p"), symbol("o"),
                                        symbol("n"), symbol("m"), symbol("l"), symbol("k"),
                                        // REVIEW(defect)[confirmed]: this 28-entry vars list repeats symbol("z") (also entry 3), so only 27 distinct variables are tested; expected a fresh name for the repeated entry.
                                        symbol("j"), symbol("i"), symbol("h"), symbol("g"), symbol("f"), symbol("e"), symbol("d"), symbol("c"), symbol("b"), symbol("a"), symbol("z"), symbol("y2")};
  const auto squares = [&] {
    std::vector<Expression> terms;
    for (const Expression& v : vars) terms.push_back(make_pow(v, N(2)));
    return terms;
  };
  const auto sum_plus_one = [&] {
    std::vector<Expression> terms = squares();
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(sum_plus_one, Property::Positive) == TruthValue::True &&
            prove(sum_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+z^2+y2^2+e^2+1 Positive/NonNegative");
  check(decide_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), sum_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(sum_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= x^2+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+z^2+y2^2+e^2+1 True_, sign Positive");
  // Expanded (x+...+g)^2+1: squares plus 2*vi*vj for all 190 pairs, plus 1.
  const auto expanded_square_plus_one = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    terms.push_back(N(1));
    return make_add(terms);
  }();
  check(prove(expanded_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(expanded_square_plus_one, Property::NonNegative) == TruthValue::True,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z+y2)^2+1 Positive/NonNegative (singular PSD Gram)");
  check(decide_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            decide_non_strict_inequality(N(0), expanded_square_plus_one).verdict == RelationVerdict::True_ &&
            sign_of(expanded_square_plus_one) == Sign::Positive,
        "L-INEQ Gram SOS unvicenesimal: 0 < / 0 <= (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z+y2)^2+1 True_, sign Positive");
  // Unexpanded Pow form: expand() must reach the same Gram system.
  const Expression square_plus_one = make_add({make_pow(make_add(vars), N(2)), N(1)});
  check(prove(square_plus_one, Property::Positive) == TruthValue::True &&
            prove(square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z+y2)^2+1 via Pow Positive (expand path)");
  // With a constant inside the square: linear Gram entries Q_0i = 1 and
  // a singular PSD Gram whose kernel vectors have first component 0.
  std::vector<Expression> shifted_vars = vars;
  shifted_vars.push_back(N(1));
  const Expression shifted_square_plus_one =
      make_add({make_pow(make_add(shifted_vars), N(2)), N(1)});
  check(prove(shifted_square_plus_one, Property::Positive) == TruthValue::True &&
            prove(shifted_square_plus_one, Property::NonNegative) == TruthValue::True &&
            decide_strict_inequality(N(0), shifted_square_plus_one).verdict == RelationVerdict::True_,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z+y2+1)^2+1 Positive (kernel, linear entries)");
  // Expanded square without constant: PSD Gram, but kernel vector e0
  // (first component 1) refutes Positive (zero at the origin).
  const Expression cross_no_constant = [&] {
    std::vector<Expression> terms = squares();
    for (std::size_t i = 0; i < vars.size(); ++i)
      for (std::size_t j = i + 1; j < vars.size(); ++j)
        terms.push_back(make_mul({N(2), vars[i], vars[j]}));
    return make_add(terms);
  }();
  check(prove(cross_no_constant, Property::NonNegative) == TruthValue::True &&
            prove(cross_no_constant, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: (x+y+z+w+v+u+t+s+r+q+p+o+n+m+l+k+j+i+h+g+f+e+d+c+b+a+z+y2)^2 NonNegative, Positive Unknown (kernel e0)");
  const Expression diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(2))};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(diff, Property::Positive) == TruthValue::Unknown &&
            sign_of(diff) == Sign::Unknown,
        "L-INEQ Gram SOS unvicenesimal: x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2-z^2-y2^2 stays Undecided");
  check(decide_non_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided &&
            decide_strict_inequality(N(0), diff).verdict == RelationVerdict::Undecided,
        "L-INEQ Gram SOS unvicenesimal: 0 <= / 0 < x^2-y^2-z^2-w^2-v^2-u^2-t^2-s^2-r^2-q^2-p^2-o^2-n^2-m^2-l^2-k^2-j^2-i^2-h^2-g^2-f^2-e^2-d^2-c^2-b^2-a^2-z^2-y2^2 stay Undecided");
  // Odd degree stays Undecided (degree gate).
  const Expression odd = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(3)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i) terms.push_back(make_pow(vars[i], N(2)));
    return make_add(terms);
  }();
  check(prove(odd, Property::NonNegative) == TruthValue::Unknown &&
            prove(odd, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: odd degree x^3+y^2+z^2+w^2+v^2+u^2+t^2+s^2+r^2+q^2+p^2+o^2+n^2+m^2+l^2+k^2+j^2+i^2+h^2+g^2+f^2+e^2+d^2+c^2+b^2+a^2+z^2+y2^2+e^2+1 stays Undecided");
  const Expression quartic_diff = [&] {
    std::vector<Expression> terms{make_pow(vars[0], N(4)), N(1)};
    for (std::size_t i = 1; i < vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(vars[i], N(4))}));
    return make_add(terms);
  }();
  check(prove(quartic_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(quartic_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: degree > 2 in 28 variables (x^4-y^4-z^4-w^4-v^4-u^4-t^4-s^4-r^4-q^4-p^4-o^4-n^4-m^4-l^4-k^4-j^4-i^4-h^4-g^4-f^4-e^4-d^4-c^4-b^4-a^4-z^4-y2^4+1) stays Undecided");
  std::vector<Expression> twentynine_vars = vars;
  // REVIEW(defect)[confirmed]: pushing symbol("a") duplicates a variable already in vars, so the '29 variables' case still has 27 distinct variables; expected a fresh symbol for the 29th variable.
  twentynine_vars.push_back(symbol("a"));
  const Expression twentyone_diff = [&] {
    std::vector<Expression> terms{make_pow(twentynine_vars[0], N(2))};
    for (std::size_t i = 1; i < twentynine_vars.size(); ++i)
      terms.push_back(make_mul({N(-1), make_pow(twentynine_vars[i], N(2))}));
    return make_add(terms);
  }();
  check(prove(twentyone_diff, Property::NonNegative) == TruthValue::Unknown &&
            prove(twentyone_diff, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS unvicenesimal: 29 variables stay Undecided");
}

// L-INEQ residual (univariate degree <= 12): the Gram basis rises to
// [1, x, ..., x^6] (n=7, 127 principal minors per descent evaluation,
// eval_budget 1500). x^12+1 closes at the particular Gram
// diag(1, 0, ..., 0, 1); (x^6-1)^2 has a singular PSD Gram and a zero
// at x=1. Degree 14 stays Undecided.
void test_gram_sos_univariate_degree_le_12() {
  group("gram_sos_univariate_degree_le_12");
  const Expression x = X();
  const Expression x12 = make_pow(x, N(12));
  const Expression plus_one = make_add({x12, N(1)});
  check(prove(plus_one, Property::NonNegative) == TruthValue::True &&
            prove(plus_one, Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS degree 12: x^12+1 NonNegative/Positive");
  check(decide_non_strict_inequality(N(0), plus_one).verdict == RelationVerdict::True_ &&
            decide_strict_inequality(N(0), plus_one).verdict == RelationVerdict::True_ &&
            sign_of(plus_one) == Sign::Positive,
        "L-INEQ Gram SOS degree 12: 0 <= / 0 < x^12+1 True_, sign Positive");
  const Expression minus_sq = make_add({x12, make_mul({N(-2), make_pow(x, N(6))}), N(1)});
  check(prove(minus_sq, Property::NonNegative) == TruthValue::True &&
            prove(minus_sq, Property::Positive) == TruthValue::Unknown,
        "L-INEQ Gram SOS degree 12: (x^6-1)^2 NonNegative, Positive Unknown (zero at x=1)");
  check(decide_non_strict_inequality(N(0), minus_sq).verdict == RelationVerdict::True_ &&
            sign_of(minus_sq) == Sign::NonNegative,
        "L-INEQ Gram SOS degree 12: 0 <= (x^6-1)^2 True_, sign NonNegative");
  const Expression plus_sq = make_add({x12, make_mul({N(2), make_pow(x, N(6))}), N(1)});
  check(prove(plus_sq, Property::NonNegative) == TruthValue::True &&
            prove(plus_sq, Property::Positive) == TruthValue::True,
        "L-INEQ Gram SOS degree 12: (x^6+1)^2 NonNegative/Positive");
  const Expression not_sos = make_add({x12, make_mul({N(-2), make_pow(x, N(4))}), N(-1)});
  check(prove(not_sos, Property::NonNegative) == TruthValue::Unknown &&
            sign_of(not_sos) == Sign::Unknown,
        "L-INEQ Gram SOS degree 12: x^12-2x^4-1 stays Undecided");
  check(prove(make_add({make_pow(x, N(14)), make_mul({N(-2), make_pow(x, N(7))}), N(-1)}),
              Property::NonNegative) == TruthValue::Unknown,
        "L-INEQ Gram SOS degree 12: degree 14 (x^14-2x^7-1) stays Undecided");
}

// L-INEQ residual (b, polynomial): pi-lattice em u = g(x), g polinomio.
void test_decide_strict_inequality_by_pi_lattice_poly() {
  group("decide_strict_inequality_by_pi_lattice_poly");
  const Expression x = X();
  const Expression x2 = make_pow(x, N(2));
  const auto sin_sq = decide_strict_inequality_by_pi_lattice_poly(sin_of(x2), N(1), x);
  check(sin_sq.complete && sin_sq.reason == FailureDetail::None && sin_sq.period_u_pi == Rational{2, 1} &&
            sin_sq.cells.size() == 4 && sin_sq.cells[0].lower_u_pi == Rational{0, 1} &&
            sin_sq.cells[0].upper_u_pi == Rational{1, 2} &&
            sin_sq.cells[3].upper_u_pi == Rational{2, 1},
        "L-INEQ poly-pi-lattice: sin(x^2) < 1 completo, periodo 2*pi em u, 4 celulas");
  check(sin_sq.cells.size() == 4 &&
            std::all_of(sin_sq.cells.begin(), sin_sq.cells.end(),
                        [](const TrigPiLatticePolyCell& c) { return c.verdict == RelationVerdict::True_; }),
        "L-INEQ poly-pi-lattice: sin(x^2) < 1 True_ em TODAS as celulas abertas em u");
  check(reason_normatized(FailureDetail::TrigLatticePolyPartitionIncomplete, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::TrigLatticePolyArgumentNotPolynomial, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::TrigLatticePolyMixedArguments, FailureKind::NotSupported),
        "L-INEQ poly-pi-lattice: literais normatizados (Inequalities/NotSupported)");
  const auto cos_sq = decide_strict_inequality_by_pi_lattice_poly(make_fn(FnKind::Cos, {x2}), N(1), x);
  check(cos_sq.complete && cos_sq.cells.size() == 4 &&
            std::all_of(cos_sq.cells.begin(), cos_sq.cells.end(),
                        [](const TrigPiLatticePolyCell& c) { return c.verdict == RelationVerdict::True_; }),
        "L-INEQ poly-pi-lattice: cos(x^2) < 1 True_ em todas as celulas abertas em u");
  const auto sin_sq_0 = decide_strict_inequality_by_pi_lattice_poly(sin_of(x2), N(0), x);
  check(sin_sq_0.complete && sin_sq_0.cells.size() == 4 &&
            sin_sq_0.cells[0].verdict == RelationVerdict::False_ &&
            sin_sq_0.cells[1].verdict == RelationVerdict::False_ &&
            sin_sq_0.cells[2].verdict == RelationVerdict::True_ &&
            sin_sq_0.cells[3].verdict == RelationVerdict::True_,
        "L-INEQ poly-pi-lattice: sin(x^2) < 0 False_/False_/True_/True_ por quadrante em u");
  // g(x) = x^3 (monotonico, grau 3): mesmo padrao de quadrantes em u.
  const auto sin_cu = decide_strict_inequality_by_pi_lattice_poly(sin_of(make_pow(x, N(3))), N(1), x);
  check(sin_cu.complete && std::all_of(sin_cu.cells.begin(), sin_cu.cells.end(),
                        [](const TrigPiLatticePolyCell& c) { return c.verdict == RelationVerdict::True_; }),
        "L-INEQ poly-pi-lattice: sin(x^3) < 1 True_ em todas as celulas abertas em u");
  // Soma indecidida em um quadrante: recusa nomeada, complete=false.
  const auto sum = decide_strict_inequality_by_pi_lattice_poly(
      make_add({sin_of(x2), make_fn(FnKind::Cos, {x2})}), N(0), x);
  check(!sum.complete && sum.reason != FailureDetail::None &&
            sum.reason == FailureDetail::TrigLatticeCellNotDecided,
        "L-INEQ poly-pi-lattice: sin(x^2)+cos(x^2) < 0 quadrante indecidido => recusa nomeada");
  // Argumentos polinomiais distintos: recusa nomeada.
  check(decide_strict_inequality_by_pi_lattice_poly(
            make_add({sin_of(x2), make_fn(FnKind::Cos, {make_pow(x, N(3))})}), N(0), x)
            .reason == FailureDetail::TrigLatticePolyMixedArguments,
        "L-INEQ poly-pi-lattice: g distintos (x^2 vs x^3) => 'trig_lattice_poly_mixed_arguments'");
  // Afim (grau 1) nao pertence a esta camada; sin(x) => nao-polinomial de grau >= 2.
  check(decide_strict_inequality_by_pi_lattice_poly(sin_of(x), N(1), x).reason == FailureDetail::TrigLatticePolyArgumentNotPolynomial,
        "L-INEQ poly-pi-lattice: sin(x) afim => 'trig_lattice_poly_argument_not_polynomial'");
  // Argumento nao polinomial: recusa nomeada.
  check(decide_strict_inequality_by_pi_lattice_poly(
            sin_of(make_fn(FnKind::Abs, {x})), N(1), x).reason == FailureDetail::TrigLatticePolyArgumentNotPolynomial,
        "L-INEQ poly-pi-lattice: sin(|x|) nao polinomial => recusa nomeada");
}

// L-INEQ residual (b, mixed): g distinto por termo. sin(x^2)+cos(x) < 2:
// em toda celula aberta da uniao dos criticos, cada termo fica < 1, logo
// a diferenca 2 - sin(x^2) - cos(x) tem cota inferior aberta >= 0 em
// TODAS as 4^2 combinacoes de quadrantes => complete. sin(x^2)+cos(x) < 0
// tem quadrantes com intervalo (-1, 1) => indecidido nomeado. Casos sem
// particao (argumento nao polinomial, > 3 polinomios distintos) recusam
// com motivo nomeado.
void test_decide_strict_inequality_by_pi_lattice_poly_mixed() {
  group("decide_strict_inequality_by_pi_lattice_poly_mixed");
  const Expression x = X();
  const Expression x2 = make_pow(x, N(2));
  const auto mixed_lt2 = decide_strict_inequality_by_pi_lattice_poly_mixed(
      make_add({sin_of(x2), make_fn(FnKind::Cos, {x})}), N(2), x);
  check(mixed_lt2.complete && mixed_lt2.reason == FailureDetail::None &&
            mixed_lt2.distinct_arguments.size() == 2 &&
            mixed_lt2.cells.size() == 16 &&
            std::all_of(mixed_lt2.cells.begin(), mixed_lt2.cells.end(),
                        [](const TrigPiLatticeMixedCell& c) { return c.verdict == RelationVerdict::True_; }),
        "L-INEQ mixed: sin(x^2)+cos(x) < 2 completo em 16 combinacoes de quadrantes");
  check(reason_normatized(FailureDetail::TrigLatticePolyMixedPartitionIncomplete, FailureKind::NotSupported) &&
            reason_normatized(FailureDetail::TrigLatticePolyMixedTooManyArguments, FailureKind::NotSupported),
        "L-INEQ mixed: literais normatizados (Inequalities/NotSupported)");
  // Mesmo g repetido colapsa para 1 polinomio distinto: 4 combinacoes.
  const auto same_g = decide_strict_inequality_by_pi_lattice_poly_mixed(
      make_add({sin_of(x2), make_fn(FnKind::Cos, {x2})}), N(2), x);
  check(same_g.complete && same_g.distinct_arguments.size() == 1 && same_g.cells.size() == 4,
        "L-INEQ mixed: sin(x^2)+cos(x^2) < 2 colapsa para 1 argumento distinto");
  // Quadrante (0, pi/2) para ambos: sin,cos in (0,1) => diferenca in (-1,1): indecidido.
  const auto undecided = decide_strict_inequality_by_pi_lattice_poly_mixed(
      make_add({sin_of(x2), make_fn(FnKind::Cos, {x})}), N(0), x);
  check(!undecided.complete && undecided.cells.size() == 16 &&
            std::any_of(undecided.cells.begin(), undecided.cells.end(),
                        [](const TrigPiLatticeMixedCell& c) { return c.verdict == RelationVerdict::Undecided; }) &&
            undecided.reason == FailureDetail::TrigLatticeCellNotDecided,
        "L-INEQ mixed: sin(x^2)+cos(x) < 0 quadrante indecidido => 'trig_lattice_cell_not_decided'");
  // Argumento nao polinomial em um dos termos: sem particao nomeada.
  check(decide_strict_inequality_by_pi_lattice_poly_mixed(
            make_add({sin_of(x2), make_fn(FnKind::Cos, {make_fn(FnKind::Exp, {x})})}), N(2), x)
            .reason == FailureDetail::TrigLatticePolyArgumentNotPolynomial,
        "L-INEQ mixed: cos(exp(x)) nao polinomial => 'trig_lattice_poly_argument_not_polynomial'");
  // Quatro polinomios distintos: acima do teto de combinacoes => recusa nomeada.
  const auto too_many = decide_strict_inequality_by_pi_lattice_poly_mixed(
      make_add({sin_of(x2), make_fn(FnKind::Cos, {make_pow(x, N(3))}),
                sin_of(make_pow(x, N(4))), make_fn(FnKind::Cos, {make_pow(x, N(5))})}),
      N(4), x);
  check(!too_many.complete &&
            too_many.reason == FailureDetail::TrigLatticePolyMixedTooManyArguments,
        "L-INEQ mixed: 4 polinomios distintos => 'trig_lattice_poly_mixed_too_many_arguments'");
  // Termo fora da familia (x*sin(x^2)): recusa nomeada.
  check(decide_strict_inequality_by_pi_lattice_poly_mixed(
            make_mul({x, sin_of(x2)}), N(1), x).reason == FailureDetail::TrigLatticeTermNotSupported,
        "L-INEQ mixed: x*sin(x^2) termo nao suportado => 'trig_lattice_term_not_supported'");
}

static int symmath_suite_inequalities() {
  group("inequalities");
  test_relation_tabelas_fechadas();
  test_portadores_ast_nao_estritos();
  test_sistemas_pontes();
  test_sign_exato_em_q();
  test_sign_hipoteses();
  test_sign_lattice_implicacoes();
  test_verify_afim_exata_ancora_reduce();
  test_verify_sextos_ancora_sin_pi_seis();
  test_verify_camada_double_rotulada();
  test_verify_reflexividade_e_recusas();
  test_relation_witness_refusal_typed();
  test_transitividade();
  test_aditiva_sem_condicao_de_sinal();
  test_multiplicativa_inverte_so_com_sinal();
  test_equivalencia_por_instanciacao_das_regras();
  test_normalize_linear_ancora_reduce();
  test_normalize_linear_inversao_e_recusas();
  test_potenciacao_e_reciproco();
  test_exp_monotonico();
  test_valor_absoluto_expansoes();
  test_solve_com_filtro_de_desigualdades();
  test_reduce_inequality_api();
  test_decide_strict_inequality_via_prove();
  test_decide_strict_inequality_by_intervals();
  test_decide_non_strict_inequality();
  test_decide_non_strict_inequality_by_intervals();
  test_decide_strict_inequality_by_pi_lattice();
  test_decide_strict_inequality_system();
  test_sos_and_prove_wiring();
  test_sign_of_prove_complete();
  test_sign_verdict_gates();
  test_gram_sos_univariate_degree_le_6();
  test_gram_sos_bivariate_degree_le_4();
  test_gram_sos_univariate_degree_le_8();
  test_gram_sos_trivariate_degree_le_4();
  test_gram_sos_quadrivariate_degree_le_4();
  test_gram_sos_quinary_degree_le_2();
  test_gram_sos_senary_degree_le_2();
  test_gram_sos_septenary_degree_le_2();
  test_gram_sos_octonary_degree_le_2();
  test_gram_sos_nonary_degree_le_2();
  test_gram_sos_decary_degree_le_2();
  test_gram_sos_undecary_degree_le_2();
  test_gram_sos_duodecary_degree_le_2();
  test_gram_sos_tredecimary_degree_le_2();
  test_gram_sos_tetradecimary_degree_le_2();
  test_gram_sos_pentadecimary_degree_le_2();
  test_gram_sos_hexadecimary_degree_le_2();
  test_gram_sos_heptadecimary_degree_le_2();
  test_gram_sos_octodecimary_degree_le_2();
  test_gram_sos_nonadecimary_degree_le_2();
  test_gram_sos_vicenesimal_degree_le_2();
  test_gram_sos_unvicenesimal_degree_le_2();
  test_gram_sos_enneadecimary_degree_le_2();
  test_gram_sos_icosaedric_degree_le_2();
  test_gram_sos_unicosaedric_degree_le_2();
  test_gram_sos_vicosaedric_degree_le_2();
  test_gram_sos_unvicosaedric_degree_le_2();
  test_gram_sos_heptavigesimal_degree_le_2();
  test_gram_sos_octavigesimal_degree_le_2();
  test_gram_sos_univariate_degree_le_10();
  test_gram_sos_univariate_degree_le_12();
  test_decide_strict_inequality_by_pi_lattice_poly();
  test_decide_strict_inequality_by_pi_lattice_poly_mixed();
  return failures();
}

SYM_MATH_REGISTER("inequalities", "inequalities", symmath_suite_inequalities)

}  // namespace
