# SPRINT-2 progresso (anti-bloqueio do dono)

Missão: F1 [PROOF-ORIGIN] + F2 [ANALYZE-RATIONAL] + F3 [RECURRENCE].

## Estado inicial medido
- Branch v2, HEAD 295a4d2 (sprint1 completo). Working tree com edições NÃO-commitadas de irmãos
  ativos: `nested-d-fix` (ui/adapter/symmath_adapter.cpp, tests/integration_campaign_test.cpp,
  tests/expr_parser.hpp, corpus 155–159) e agente integ* (src/calculus/integrate.cpp).
  Regra adotada: NUNCA stagear arquivos deles; meus commits levam só os meus caminhos.
- Coordenação enviada a `repl-corpus-mais`: reservo numeração de corpus ≥160 para as faces novas
  (analyze_rational / solve_linear_recurrence); aviso antes de tocar ui/src/session.c|parser.c e
  ui/adapter/symmath_adapter.cpp quando chegar a fase REPL das faces.

## F1 ProofOrigin — decisão de design registrada
- Novo header core/proof_origin.hpp: enum class ProofOrigin : unsigned char (7 valores, vocabulário
  P4 de insights_fundamentos) + proof_origin_name() literal canônico público num único ponto
  (molde failure_matrix/integration_status_name).
- Campo appended NO FIM de structs existentes que já têm status/conditions: IntegrationResult,
  SolutionSet, ReductionResult, LimitResult, SymbolicOdeResult (+ novos tipos F2/F3 nascem com o campo).
- Default Unverified (comportamento antigo intacto byte-a-byte); wiring somente onde a casa JÁ prova:
  * integrate Closed (primitiva verificada por derivação) => VerificationBySubstitution;
    ConditionalUnchecked+FormalSubstitutionUnverified => Unverified (Def 9.1: pendente declarada).
  * dsolve residual_verified=true => VerificationBySubstitution (pecinha citada pela missão).
  * solve Complete+exato => ExactComputation; Generic (espaço genérico sob hipóteses) => UserAssumed.
  * limit Exists => ExactComputation; demais statuses ficam Unverified (ausência != palpite).
- Nunca renumerar status existentes; campos append-only no fim dos aggregates.

## F2 analyze_rational — decisões registradas
- novo calculus/rational_shape.hpp; consome polynomial_gcd + roots de denominador reduzido +
  grau/coeficientes líderes + divisão polinomial para oblíqua + limit ±∞ lateral quando útil.
- Ausências tipadas (Thm 11.16 parte 3 "no horizontal asymptote" é RESPOSTA, não erro): enum
  RationalShapeStatus append-only com *_status_name(); canal tipado evita literal na failure_matrix.
- Crossing da assíntota (Ex 11.19 anti-ingenuidade): report carrega numerador do resto f−L sobre q;
  crossings = raízes racionais exatas desse resto (pin x=2 do Ex 11.19 provado por substituição).

## F3 solve_linear_recurrence — decisões registradas
- novo solver/recurrence.hpp; regra como lista de coeficientes racionais c1..ck (a_n = Σ c_j a_{n-j})
  + forcing familiar Q(n)s^n (constante e geométrica nesta fatia; fora => recusa nomeada
  ForcingFormUnsupported, append-only). Charpoly via coef diretos + raízes racionais exatas +
  deflacao Ruffini (machinery eigen/SLD-01) quando grau >= 3.
- VERIFICAÇÃO por substituição: termos gerados EXATAMENTE pela própria recorrência comparados à
  forma fechada (canonização rational); terms_checked visível. Sem segunda verdade aritmética
  (canon_rat_* / Integer existentes).
- Raiz complexa par conjugado: forma fechada real via fold cos/sin fica ADIADO se custo alto;
  pin mínimo honesto = detecção do par + periodicidade medida quando r é raíz da unidade em Q(i).

## Log
- (preenchendo conforme avanço)
## FECHAMENTO (medido)
- F1 commit b41f1c8 (ProofOrigin + wiring 6 tipos; 22 pins); ctest raiz 26/26.
- F2 commit 2704530 (analyze_rational lib 38 pins S17 cap 11) + fix cfe4ce5 (completude pelo
  residual do scan; 40 pins) + face REPL no commit do irmão 204b91c (índice compartilhado —
  hunks meus em symmath_adapter.cpp viajaram nele; conteúdo verificado por mim no binário).
- F3 commit d585580 (solve_linear_recurrence 25 pins D1 cap 6 + internal/dense_rat_poly dono
  único de scan/gcd/divisão compartilhado com F2).
- Faces REPL: commit 03b9927 (parser.c 50→52 funcs, session help, pin de contagem atualizado
  de propósito, guard universal-expr pin_analyze_recurrence_family).
- Corpus: commit d4c7e4d (lote 164–172 + INDEX; expect gravados via corpus_runner --record com
  determinismo 2x embutido). Faixa 173–179 fica livre para o irmão se precisar.
- Estado final MEDIDO: ctest raiz 26/26 verde; suite ui completa 197/197 verde;
  tools/check_internal_strings.sh OK (20 arquivos sob catraca). Push NÃO executado.
- Incidentes coordenados: linha duplicada deq_publish (acidente do nested-d-fix, removida e
  reconhecida por ele); contagem de catálogo 50→52 exige atualização proposital do pin
  test_session.c:376 (precedente do repl-corpus-mais seguido).
- ADIADO registrado (não bloqueante): forma fechada REAL do par complexo conjugado em
  recorrências (fold cos/sin à la push_pair_chain do dsolve) — hoje ausência nomeada
  characteristic_roots_incomplete + periodicidade medida quando existe; Q(n) polinomial não
  constante no forçante (Prop 6.17 completo) — família atual é c·sⁿ; crossing da oblíqua só
  para restos com raízes racionais (mesma disciplina de enumeração exata do denominador).
