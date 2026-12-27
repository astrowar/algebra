# Roadmap REPL SymMath — APROVADO pelo dono (dez/2026)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: sprints 0–3 executados; 4–5 (modular, combinatória) seguem sem marcas (L-MOD). Face de lib `series_convergence` fechada 2026-12-27 (`a48c588a`) — exposição no REPL segue pendente.

Cronograma oficial de evolução da interface e das capacidades que a alimentam, derivado da proposta
de 12 áreas (`docs/design/repl_evolution_spec.md`, em produção) e dos gaps medidos em
`docs/design/repl_gap_audit.md`. Prioridades P0→P3 na ordem do dono. Cada sprint só fecha quando
os **critérios obrigatórios** (abaixo) passam para toda operação新增.

## Sprint 0 — Correção e confiabilidade (P0)
| Item | Origem do gap | Natureza |
|---|---|---|
| `n_integrate` com bordas transcendentes (π) | defecto #1 do audit (recusa `<not-supported>` nas duas camadas; digitalização já existe via `transcendental_digits`) | lib |
| Diagnóstico nomeado de dependências em integrais iteradas ( ConditionalUnchecked publicado sem diagnosticar range invertido) | defecto #2 do audit | lib |
| Literais canônicos para as cinco recusas cruas medidas (`diff(x,x,x)`, argc dsolve, solve não-linear, intg com ranges, relação >0 no canal genérico) | paridade de comunicação do audit + OAD-103 | lib+ui |
| RED-first para cada defeito | disciplina da casa | testes |

## Sprint 1 — Cálculo multivariável (P1)
gradient · jacobian · hessian · divergence · curl · classify_critical_point
(specs prontas: `api_propostas_calculo.md` N1/N2/N10).

## Sprint 2 — Integração e análise (P1)
intg com ranges-lista/E6 · n_integrate multidimensional · desigualdades (face) · numv com precisão configurável · lim direcional.
(face parcial já em produção por uiA/uiB quando este documento nasceu — verificar estado antes de duplicar).

## Sprint 3 — Álgebra linear (P2)
dot · transpose · matmul · det · inverse · row_reduce/LU · eigensystem.
(SPIKE de sintaxe de listas-aninhadas precede; specs N5–N7 do doc de cálculo.)

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L (L-MOD).

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L (L-SER-CONV).

## Critérios obrigatórios para conclusão de QUALQUER operação nova
1. disponível na biblioteca pública (include/);
2. forma de expressão no REPL quando aplicável;
3. passa `test_universal_expr`;
4. golden tests;
5. testes de erros e argumentos inválidos;
6. preserva exatidão quando a operação é exata;
7. preserva domínio e condições de validade;
8. recusas com literais canônicos (append-only);
9. respeita limites de memória configurados;
10. determinística entre execuções.

## Regras de execução
- Uma frente por vez por território (ui vs lib); trabalho paralelo apenas em cópias/worktrees isolados;
- merges sequenciais coordenados; corpus ui em faixas disjuntas por agente;
- cada item carrega RED medido ANTES do fix; goldens byte-a-byte salvo justificativa escrita;
- ROM estimado [MEDIR-DEPOIS] conforme lição ROM-04; push somente com autorização explícita.