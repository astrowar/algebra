// Resolucao de equacoes — ESQUELETO (taxonomia da pagina de indice de Equation Solving).
//
// A pagina consultada e um INDICE: lista ~25 funcoes sem contratos nem opcoes. O que dela
// se extrai é a taxonomia em tres eixos (exato / numerico / assintotico) e, dentro do eixo
// exato, o FORMATO do retorno: regras de substituicao (Solve), vetores de valores
// (SolveValues), combinacoes logicas completas (Reduce) ou uma testemunha (FindInstance).
//
// Por isso ha UM nucleo (`solve`, devolvendo SolutionSet rico) e projeções finas, em vez de
// quatro algoritmos. As paginas individuais confirmam os dois pontos centrais usados aqui:
//   * Solve devolve regras prontas para substituição ("replacement rules ... directly used
//     for substitution") e tem a seção "Generic and Non-Generic Solutions" — soluções genericas
//     podem omitir valores especiais de parametro;
//   * Reduce devolve combinação lógica completa, com condições.
//
// Escopo deste estagio: apenas o eixo EXATO. O numerico (NSolve, FindRoot, NDSolve) vive em
// solver/numeric.hpp e nunca contamina o núcleo; as assintóticas ficam fora.
#pragma once
#include "symmath/core/api.hpp"

#include <optional>
#include <string>
#include <vector>

#include "symmath/algebra/structural.hpp"   // Replacement {from, to}
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/proof_origin.hpp"  // [SPRINT-2/F1] ProofOrigin append-only nos Results
#include "symmath/engine/limits.hpp"

namespace symmath {

// Solve (generico) vs Reduce (completo).
enum class SolveMode { Generic, Complete };

enum class SolveDomain { Complex, Real, Integer };

SYMMATH_API const char* solve_domain_name(SolveDomain domain);   // diagnostico

// O que a Wolfram sinaliza por mensagem vira dado tipado:
//   BranchLimited  — valido apenas no ramo principal de uma funcao inversa;
//   Generic        — vale no espaço genérico de parâmetros restrito pelas hipóteses.
enum class SolveStatus { Complete, Generic, BranchLimited, Unknown };

SYMMATH_API const char* solve_status_name(SolveStatus status);   // diagnostico

/* [SPRINT-0/RECUSAS-CRUAS] CAUSA nomeada append-only das recusas estruturadas do núcleo solve,
 * no mesmo molde tipado de IntegrationRefusal (calculus/integrate.hpp) e da norma da matriz
 * normativa (failure_matrix.hpp regra 4: famílias com canal tipado NÃO usam literal solto — o
 * literal canônico vive em solve_refusal_name(), ponto único):
 *   NonlinearSystemOutsideSlice -> sistema multi-desconhecido cuja extração linear falha
 *     (ex.: [x*y==1, x+y==3]): o núcleo exato de sistemas cobre APENAS lineares+quadrados
 *     paramétricos SLD-05; antes a recusa chegava CRUA ('entrada invalida para esta operacao',
 *     audit §6.2). ACIONÁVEL: enviar um sistema LINEAR nas incógnitas (ou uma única equação
 *     univariada — rota solve_one), ou resolver não-linear por outra face numerica.
 *   RelationNotAnEquation -> entrada RELACIONAL sem equação alguma (ex.: x^2-4>0 sozinho):
 *     solve consome EQUAÇÕES; desigualdades puras pertencem à família inequalities (verificação)
 *     ou ao caminho Reduce/isolate registrado em docs/desigualdades.md. Espelha Solve::nsmet do WM.
 * Literais ≤ SYM_UI_MAX_QUAL (32 bytes) — disciplina de ClosedFormNotCertified. Append-only. */
enum class SolveRefusal {
  None = 0,
  NonlinearSystemOutsideSlice,
  RelationNotAnEquation
};

SYMMATH_API const char* solve_refusal_name(SolveRefusal refusal);   // literal canônico ASCII

// Cubics/Quartics do Wolfram: expressing raizes por radicais ou Keeping RootOf.
enum class ClosedFormPolicy { Radicals, RootObjects, Auto };
// Auto (roteador inteligente da API): tenta a forma fechada (Cardano/Ferrari)
// e só cai para a enumeração formal rootof quando o fechado falha. É a
// política do REPL — melhor resultado quando existe, completude garantida
// quando não. Radicals/RootObjects seguem como políticas explícitas.

SYMMATH_API const char* closed_form_policy_name(ClosedFormPolicy policy);   // diagnostico

struct SolveOptions {
  // UNICO controle de alcance: Complete ⇒ conjunto completo com condições (comportamento de
  // Reduce), incluindo valores especiais de parâmetro; Generic ⇒ soluções genéricas, podendo
  // omitir casos degenerados (comportamento de Solve). Não há flag redundante para isso.
  SolveMode mode = SolveMode::Complete;
  SolveDomain domain = SolveDomain::Complex;
  ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects;
  ResourceLimits limits;
};

// Resultado de reduce: a forma lógica completa é uma Expression booleana
// (cond_and/cond_or/cond_not/cond_equal), não uma lista de soluções — por isso um tipo próprio
// em vez de reusar SolutionSet.
struct ReductionResult {
  Expression statement;                    // combinação lógica válida
  SolveStatus status = SolveStatus::Unknown;
  Assumptions conditions;
  FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified;   // [SPRINT-2/F1] append-only; espelha o canal de solve

  SYMMATH_API bool resolved() const { return !statement.is_null(); }

  // [ROM-PAS-6] Membros especiais fora de linha (corpo em solve.cpp).
  SYMMATH_API ReductionResult();
  SYMMATH_API ~ReductionResult();
  SYMMATH_API ReductionResult(const ReductionResult&);
  SYMMATH_API ReductionResult(ReductionResult&&) noexcept;
  SYMMATH_API ReductionResult& operator=(const ReductionResult&);
  SYMMATH_API ReductionResult& operator=(ReductionResult&&) noexcept;
};

struct SolutionSet {
  // Uma solucao = lista de ligações aplicáveis direto em substitute().
  std::vector<std::vector<Replacement>> solutions;
  SolveStatus status = SolveStatus::Unknown;
  Assumptions conditions;                 // restringem o espaco de parametros
  FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified;   // [SPRINT-2/F1] append-only no fim; decisões exatas em Q fecham ExactComputation, recusas ficam Unverified
  /* [SPRINT-0/RECUSAS-CRUAS] causa tipada append-only no fim dos dados: quando failure!=None,
   * `refusal` NOMEIA o sítio da recusa estruturada (default None preserva todo comportamento
   * vigente byte-a-byte; consumidor presentation publica o literal de solve_refusal_name()). */
  SolveRefusal refusal = SolveRefusal::None;

  SYMMATH_API bool empty() const { return solutions.empty(); }
  SYMMATH_API std::size_t size() const { return solutions.size(); }
  SYMMATH_API bool is_generic() const { return status == SolveStatus::Generic; }

  // "Provadamente sem solução" não é o mesmo que "lista vazia": empty() só diz que nada foi
  // encontrado. Esta forma exige que o motor tenha FECHADO o problema (status Complete) e não
  // esteja se declarando não-suportado; assim a ausência vira fato, não silêncio.
  SYMMATH_API bool proven_empty() const {
    return status == SolveStatus::Complete && failure == FailureKind::None && solutions.empty();
  }

  // [ROM-PAS-6] Membros especiais fora de linha (corpo em solve.cpp); ver calculus/integrate.hpp.
  SYMMATH_API SolutionSet();
  SYMMATH_API ~SolutionSet();
  SYMMATH_API SolutionSet(const SolutionSet&);
  SYMMATH_API SolutionSet(SolutionSet&&) noexcept;
  SYMMATH_API SolutionSet& operator=(const SolutionSet&);
  SYMMATH_API SolutionSet& operator=(SolutionSet&&) noexcept;
};

// Núcleo: resolve um sistema de equações (cond_equal/cond_* em nivel Expression).
SYMMATH_API SolutionSet solve(const std::vector<Expression>& equations,
                  const std::vector<Expression>& unknowns,
                  const Assumptions& assumptions = {}, const SolveOptions& options = {});

// [ROM-06] Entrada escalar: exatamente um desconhecido explicito. ADDITIVA — `solve` continua
// disponivel para chamadas com vetor de incognitas. Mesma validacao (desconhecido, equacoes,
// dominio inteiro, identidade de sistema vazio) na mesma ordem e com os mesmos motivos de recusa;
// roteia direto para o caminho escalar sem depender do motor de multiplas incognitas.
SYMMATH_API SolutionSet solve_one(const std::vector<Expression>& equations,
                                  const Expression& unknown,
                                  const Assumptions& assumptions = {},
                                  const SolveOptions& options = {});

// [DEC-15] Canal de procedência das projeções (BUG-17): distingue VALORES PUBLICADOS,
// PROVA de ausência, RECUSA estruturada e busca PARCIAL (vazio sem prova nem falha — o caso
// que a API antiga tornava indistinguível). ADDITIVO: nada existente muda; `Values` registra
// o que foi publicado e NÃO alega completude (para completude/ramo leia solve() direto).
enum class ProjectionStatus { Values, ProvenEmpty, NotSupported, Partial };

struct SolveProvenance {
  ProjectionStatus status = ProjectionStatus::Partial;
  FailureKind failure = FailureKind::None;   // espelha SolutionSet::failure
  Assumptions conditions;                    // domínio paramétrico onde os valores valem
};

// Projeção: apenas os valores encontrados para cada incógnita.
// LOSSY por contrato (BUG-17): `{}` aqui cobre tanto PROVA de ausência quanto busca parcial —
// use solve_values_report quando precisar distinguir (DEC-15).
SYMMATH_API std::vector<std::vector<Expression>> solve_values(const std::vector<Expression>& equations,
                                                 const std::vector<Expression>& unknowns,
                                                 const Assumptions& assumptions = {},
                                                 const SolveOptions& options = {});

// [DEC-15] Projeção com canal de procedência: o out-param recebe o mapeamento documentado no
// header (soluções≠vazio→Values; proven_empty→ProvenEmpty; failure≠None→NotSupported espelhado;
// resto→Partial). Valores devolvidos idênticos aos da projeção lossy correspondente.
SYMMATH_API std::vector<std::vector<Expression>> solve_values_report(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance);

// Projeção: condição lógica completa (análogo de Reduce) já que equações são Expressions.
SYMMATH_API ReductionResult reduce_equations(const std::vector<Expression>& equations,
                                 const std::vector<Expression>& unknowns,
                                 const Assumptions& assumptions = {},
                                 const SolveOptions& options = {});

// Projeção: uma única testemunha, quando existir.
// LOSSY por contrato (BUG-17): `nullopt` cobre tanto PROVA de ausência quanto "não decidí" —
// use find_instance_report quando precisar distinguir (DEC-15).
SYMMATH_API std::optional<std::vector<Replacement>> find_instance(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions = {}, const SolveOptions& options = {});

// [DEC-15] Testemunha com canal de procedência (mesmo mapeamento de solve_values_report).
SYMMATH_API std::optional<std::vector<Replacement>> find_instance_report(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance);

}  // namespace symmath
