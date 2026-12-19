// trig_identities.hpp — MOTOR DE IDENTIDADES transcendentes (unidade privada interna).
//
// Por que vive em src/internal/ e NÃO em src/algebra/: o consumidor principal é core/equivalence.cpp
// (equivalent() precisa provar tan ≡ sin/cos ANTES de declarar diferenças). O core nunca desce a
// dependência para src/algebra (mesma regra do comentário de equivalence.cpp); internal/ é a camada
// compartilhada com precedência explícita (internal/poly_canon.*, internal/text.*, internal/walk.*).
// Mantém-se autocontida quanto a dependências (usa apenas core: Expression/Rational/Assumptions).
//
// SEMÂNTICA DE PROVA (D3 — ausência ≠ palpite):
//   * trig_id_rewrite aplica identidade que vale UNCONDITIONALMENTE sempre; regras condicionais
//     (domínio de log, |x|<=1 de inversas) só disparam quando as hypotheses cobrem o domínio.
//     Sem hypothesis a forma é preservada — honestidade antes de beleza.
//   * trig_id_equal prova equivalência por forma racional exata sobre átomos Fn reescritos:
//     l ≡ r  ⟺  num_l·den_r − num_r·den_l é identicamente nulo (algebra exata de Rational).
//   * trig_id_candidate produz formas MENORES para o simplify (custo de nós decide depois).
// TUDO é puro e determinístico (C1); nenhum estado global, nenhum cache.
#pragma once

#include <optional>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "internal/poly_canon.hpp"   // CanonBudget / canon_budget_spend

namespace symmath {

// Verdadeiro quando alguma folha é uma das funções transcendentes cobertas pelo motor.
// Portão barato: equivalent() só paga o custo do normalizador racional quando há o que normalizar.
bool has_identity_surface(const Expression& expression);

// Reescreve o nó (e descendentes) pelas identidades do pacote:
//   incondicional:  tan=sin/cos, tanh=sinh/cosh, sinh/cosh/tanh via exp, valores especiais
//           (sin(0)=0, cos(0)=1, exp(0)=1, log(1)=0...), tan(arctan x)=x,
//           [TRG-03] tabela estrutural de π: sin/cos/tan(k·π/2), k∈ℚ sobre o átomo opaco pi()
//           (matching nos terminais canônicos, padrão DEC-04=B); somas Add de termos π-puros
//           colapsam coeficientes racionais exatos; polos (tan ímpar de π/2) e k fora da tabela
//           são AUSÊNCIA honesta — sem double no caminho simbólico, sem estado global;
//           piragóricas cos²→1−sin² e cosh²→1+sinh² (disparam ANTES do desdobrar exponencial);
//           [DEC-06=B] piragórica com recíproco: tanh²→1−cosh^{−2} (tanh²=(cosh²−1)/cosh²;
//           o recíproco é açúcar Pow(fn,−1) — sec/csc/sech/csch não são kinds da AST).
//   sob hypotheses: log(a*b), log(a/b), log(a^r) exigem positive; log(exp x) exige real(x);
//           exp(log x) exige positive(x); sin(arcsin x)/cos(arccos x) exigem -1<x<1 declarado.
//           [DEC-04=B] CONVENÇÃO DE RAMO PRINCIPAL (única, vale p/ reais — fase complexa é
//           CPL-02/CPL-03, gated pela mesma decisão): o log usa o ramo principal com corte no
//           semieixo negativo (regras condicionais acima já a pressupõem via positive/real);
//           as composições função∘inversa só publicam quando hypotheses Greater/Less delimitam
//           o intervalo principal ABERTO: arcsin(sin x)=x e arctan(tan x)=x sob −π/2<x<π/2,
//           arccos(cos x)=x sob 0<x<π (endpoints = gap da desigualdade não-estrita).
//           SEM hypothesis ⇒ AUSÊNCIA sempre (nunca palpite); potências fracionárias mantêm a
//           mesma política (átomo opaco P:...^p/q sem hipótese; fusão de torre só com expoente
//           externo inteiro).
// Orçamento: cada visita desconta CanonBudget; esgotado devolve a entrada intacta.
Expression trig_id_rewrite(const Expression& expression, const Assumptions& assumptions,
                           CanonBudget& budget);

// Regra PONTUAL de um nó (sem recursão nos filhos): a mesma tabela acima aplicada a um único nó.
// Consumida pelo refine() de simplify (regras sob hypotheses) e pelo próprio trig_id_rewrite.
// nullopt quando nenhuma regra se aplica ao nó.
std::optional<Expression> trig_id_node_rule(const Expression& node, const Assumptions& assumptions,
                                            CanonBudget& budget);

// Prova matemática por normalização racional exata (num/den sobre átomos pós-rewrite).
// false = "não provado" (nunca um palpite): orçamento esgotado ou forma fora do domínio.
bool trig_id_equal(const Expression& left, const Expression& right, const Assumptions& assumptions,
                   CanonBudget& budget);

// Candidata menor para o simplify: colapsa combinações piragráficas (sin²+cos²→1,
// cos²−sinh²→1), valores especiais e decomposições log incondicionais seguras.
// nullopt quando nenhuma regra se aplica (o chamador mantém a entrada).
std::optional<Expression> trig_id_candidate(const Expression& expression, CanonBudget& budget);

}  // namespace symmath