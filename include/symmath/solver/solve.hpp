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

/**
 * @details Devolve o literal ASCII canônico de um domínio de resolução.
 * @param domain domínio a nomear
 * @return literal ASCII do domínio; "?" para valor fora da tabela.
 */
SYMMATH_API const char* solve_domain_name(SolveDomain domain);

// O que a Wolfram sinaliza por mensagem vira dado tipado:
//   BranchLimited  — valido apenas no ramo principal de uma funcao inversa;
//   Generic        — vale no espaço genérico de parâmetros restrito pelas hipóteses.
enum class SolveStatus { Complete, Generic, BranchLimited, Unknown };

/**
 * @details Devolve o literal ASCII canônico de um status de solução.
 * @param status status a nomear
 * @return literal ASCII do status; "?" para valor fora da tabela.
 */
SYMMATH_API const char* solve_status_name(SolveStatus status);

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
 *   ExpTrigNoClosedForm -> exp(trig(A)) == exp(trig(B)) com A ou B na incógnita
 *     (ex.: exp(sin(x)) == exp(sin(1))): exp(A) = exp(B) reduz a trig(A) - trig(B) = 2πik
 *     sob Complex (ou = 0 sob Real), e a inversa circular de (constante + 2πik) não tem
 *     forma fechada em k — publicar só a raiz k=0 (ex.: x=1) seria incompleto/unsound.
 *     Recusa NotSupported nomeada, sem soluções publicadas. Append-only.
 * Literais ≤ SYM_UI_MAX_QUAL (32 bytes) — disciplina de ClosedFormNotCertified. Append-only. */
enum class SolveRefusal {
  None = 0,
  NonlinearSystemOutsideSlice,
  RelationNotAnEquation,
  ExpTrigNoClosedForm
};

/**
 * @details Devolve o literal ASCII canônico de uma causa de recusa do núcleo de resolução.
 * @param refusal causa de recusa a nomear
 * @return literal ASCII canônico da causa; "?" para valor fora da tabela.
 */
SYMMATH_API const char* solve_refusal_name(SolveRefusal refusal);

// Cubics/Quartics do Wolfram: expressing raizes por radicais ou Keeping RootOf.
enum class ClosedFormPolicy { Radicals, RootObjects, Auto };
// Auto (roteador inteligente da API): tenta a forma fechada (Cardano/Ferrari)
// e só cai para a enumeração formal rootof quando o fechado falha. É a
// política do REPL — melhor resultado quando existe, completude garantida
// quando não. Radicals/RootObjects seguem como políticas explícitas.

/**
 * @details Devolve o literal ASCII canônico de uma política de forma fechada para raízes.
 * @param policy política a nomear
 * @return literal ASCII da política; "?" para valor fora da tabela.
 */
SYMMATH_API const char* closed_form_policy_name(ClosedFormPolicy policy);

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

  /**
   * @details Indica se o resultado de redução carrega alguma declaração lógica.
   * @return true quando a declaração não é nula.
   */
  SYMMATH_API bool resolved() const { return !statement.is_null(); }

  /**
   * @details Constrói um ReductionResult padrão, sem declaração lógica associada.
   */
  SYMMATH_API ReductionResult();
  /**
   * @details Destrutor padrão de ReductionResult.
   */
  SYMMATH_API ~ReductionResult();
  /**
   * @details Constrói um ReductionResult copiando outro.
   */
  SYMMATH_API ReductionResult(const ReductionResult&);
  /**
   * @details Constrói um ReductionResult movendo outro.
   */
  SYMMATH_API ReductionResult(ReductionResult&&) noexcept;
  /**
   * @details Atribui por cópia outro ReductionResult a este.
   * @return referência para este objeto.
   */
  SYMMATH_API ReductionResult& operator=(const ReductionResult&);
  /**
   * @details Atribui por movimento outro ReductionResult a este.
   * @return referência para este objeto.
   */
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

  /**
   * @details Indica se o conjunto de soluções está vazio.
   * @return true quando não há soluções publicadas; não distingue prova de ausência de busca parcial.
   */
  SYMMATH_API bool empty() const { return solutions.empty(); }
  /**
   * @details Conta quantas soluções foram publicadas.
   * @return número de soluções no conjunto.
   */
  SYMMATH_API std::size_t size() const { return solutions.size(); }
  /**
   * @details Indica se o conjunto foi publicado apenas no espaço genérico de parâmetros.
   * @return true quando o status é genérico.
   */
  SYMMATH_API bool is_generic() const { return status == SolveStatus::Generic; }

  /**
   * @details Indica se a ausência de soluções foi provada pelo fechamento completo do problema, e não apenas pela lista vazia.
   * @return true somente quando o status é completo, não há falha e não há soluções.
   */
  SYMMATH_API bool proven_empty() const {
    return status == SolveStatus::Complete && failure == FailureKind::None && solutions.empty();
  }

  /**
   * @details Constrói um SolutionSet padrão, sem soluções publicadas.
   */
  SYMMATH_API SolutionSet();
  /**
   * @details Destrutor padrão de SolutionSet.
   */
  SYMMATH_API ~SolutionSet();
  /**
   * @details Constrói um SolutionSet copiando outro.
   */
  SYMMATH_API SolutionSet(const SolutionSet&);
  /**
   * @details Constrói um SolutionSet movendo outro.
   */
  SYMMATH_API SolutionSet(SolutionSet&&) noexcept;
  /**
   * @details Atribui por cópia outro SolutionSet a este.
   * @return referência para este objeto.
   */
  SYMMATH_API SolutionSet& operator=(const SolutionSet&);
  /**
   * @details Atribui por movimento outro SolutionSet a este.
   * @return referência para este objeto.
   */
  SYMMATH_API SolutionSet& operator=(SolutionSet&&) noexcept;
};

/**
 * @details Resolve um sistema de equações simbólicas, devolvendo o conjunto de soluções com status, condições e canal de falha.
 * @param equations equações do sistema
 * @param unknowns incógnitas a resolver
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return conjunto de soluções encontradas, com status de completude e condições aplicáveis.
 */
SYMMATH_API SolutionSet solve(const std::vector<Expression>& equations,
                  const std::vector<Expression>& unknowns,
                  const Assumptions& assumptions = {}, const SolveOptions& options = {});

/**
 * @details Resolve um sistema de equações com exatamente um desconhecido explícito, usando a mesma validação e as mesmas recusas do núcleo geral, mas roteando direto para o caminho escalar.
 * @param equations equações a resolver
 * @param unknown único desconhecido explícito
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return conjunto de soluções para o desconhecido, com status e condições.
 */
SYMMATH_API SolutionSet solve_one(const std::vector<Expression>& equations,
                                  const Expression& unknown,
                                  const Assumptions& assumptions = {},
                                  const SolveOptions& options = {});

struct LinearPairSolution {
  std::vector<std::pair<Expression, Expression>> pairs;  // (incógnita, valor), na ordem de `unknowns`
  bool unique = false;   // solução única cobrindo todas as incógnitas
  FailureKind failure = FailureKind::None;
  SolveRefusal refusal = SolveRefusal::None;
  Assumptions conditions;
};

/**
 * @details Face pareada de `solve_linear_system` (núcleo interno): resolve um sistema
 * linear exato e devolve pares (incógnita, valor) na ordem das incógnitas.
 * @param equations Equações lineares.
 * @param unknowns Incógnitas a resolver.
 * @return Pares quando há solução única cobrindo todas as incógnitas; `unique=false`
 * com falha/recusa nomeada caso contrário (inconsistente, família paramétrica ou fora da fatia).
 * @note Face fina sobre o núcleo existente — sem novo algoritmo.
 */
SYMMATH_API LinearPairSolution solve_linear(const std::vector<Expression>& equations,
                                             const std::vector<Expression>& unknowns);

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

/**
 * @details Projeta a resolução de um sistema nos valores encontrados para cada incógnita, registrando no canal de procedência se os valores foram publicados, se a ausência foi provada, se houve recusa ou se a busca foi parcial.
 * @param equations equações a resolver
 * @param unknowns incógnitas a resolver
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @param provenance saída preenchida com o status de procedência da projeção
 * @return mesmos valores da projeção simples, com procedência registrada em provenance.
 * @note Face primária (T-05): a projeção lossy `solve_values` é definida sobre esta.
 */
SYMMATH_API std::vector<std::vector<Expression>> solve_values_report(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance);

/**
 * @details Projeta a resolução de um sistema apenas nos valores encontrados para cada incógnita.
 * @param equations equações a resolver
 * @param unknowns incógnitas a resolver
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return valores por incógnita; vetor vazio cobre tanto prova de ausência quanto busca parcial.
 * @note Projeção legada de solve_values_report(): devolve só os valores; para
 *       distinguir prova de ausência, recusa e busca parcial, use solve_values_report().
 */
SYMMATH_API std::vector<std::vector<Expression>> solve_values(const std::vector<Expression>& equations,
                                                 const std::vector<Expression>& unknowns,
                                                 const Assumptions& assumptions = {},
                                                 const SolveOptions& options = {});

/**
 * @details Reduz um sistema de equações à condição lógica completa sobre as incógnitas, no estilo de Reduce.
 * @param equations equações a reduzir
 * @param unknowns incógnitas da redução
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return declaração lógica completa com status, condições e canal de falha.
 */
SYMMATH_API ReductionResult reduce_equations(const std::vector<Expression>& equations,
                                 const std::vector<Expression>& unknowns,
                                 const Assumptions& assumptions = {},
                                 const SolveOptions& options = {});

/**
 * @details Procura uma única testemunha para um sistema de equações, registrando no canal de procedência se ela foi publicada, se a ausência foi provada, se houve recusa ou se a busca foi parcial.
 * @param equations equações a satisfazer
 * @param unknowns incógnitas da testemunha
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @param provenance saída preenchida com o status de procedência da busca
 * @return uma testemunha quando encontrada, com procedência registrada em provenance.
 * @note Face primária (T-05): a projeção lossy `find_instance` é definida sobre esta.
 */
SYMMATH_API std::optional<std::vector<Replacement>> find_instance_report(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions, const SolveOptions& options, SolveProvenance& provenance);

/**
 * @details Procura uma única testemunha — um conjunto de substituições satisfazendo as equações — quando uma existe.
 * @param equations equações a satisfazer
 * @param unknowns incógnitas da testemunha
 * @param assumptions hipóteses sobre parâmetros
 * @param options modo, domínio e política de forma fechada
 * @return uma testemunha quando encontrada; nullopt cobre tanto prova de ausência quanto ausência de decisão.
 * @note Projeção legada de find_instance_report(): devolve só a testemunha;
 *       para distinguir prova de ausência, recusa e busca parcial, use find_instance_report().
 */
SYMMATH_API std::optional<std::vector<Replacement>> find_instance(
    const std::vector<Expression>& equations, const std::vector<Expression>& unknowns,
    const Assumptions& assumptions = {}, const SolveOptions& options = {});

}  // namespace symmath
