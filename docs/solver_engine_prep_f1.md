# Prep F1 — Polynomial: lacunas (racionais simples + grau-1 paramétrico) — RASCUNHO DE CONTRATO

> **EXECUTADO (higiene documental):** briefing consumado — sub-lote F1 entregue em `08a3ce8`
> (report: `docs/solver_engine_report_fecho.md`). Mantido no caminho original porque
> `src/solver/trig_solve.*` e testes citam estes contratos como PROVENIÊNCIA de goldens.

> **Status: PREPARAÇÃO READ-ONLY** (gate SOLV-D1 fechado em bc70a88 — nada implementado).
> Plano-canônico: `docs/missao_solver_engine.md` §FASE 1 + §(c) Família POLY. Este doc é briefing
> do worker F1 quando o gate abrir. ORDEM: só depois da F2-prep/TRG-03 conforme fila da missão
> (F1 poly lacunas roda após os sub-lotes trig da F2 na ordem dada pelo orquestrador).

## 1. Estado atual verificado (HEAD bc70a88)

- Coberto e maduro: linear exato, quadrática (direta + SLD-02 paramétrica com Nonzero(lider),
  SOLV-001/002 corrigidos em f40f496 + casus N1=B), grau≥3 (Ruffini/Cardano/Ferrari/RootOf),
  Gauss multi-incógnita racional, interseção multi-equação SOMENTE raízes racionais
  (`solve.cpp::intersect_rational_roots`).
- Lacuna F1-1 (**equações racionais**): `normalize_equation`/`univariate_coeffs`
  (`src/solver/solve_detail.cpp:420`) recusa forma com denominador ⇒ `x+1/x=2` cai em
  refusal ⇒ NotSupported. Hoje NÃO há redução common-denominator antes da factoração.
- Lacuna F1-2 (**linear simbólico grau-1**, gap #7 do plano / test-cilindro):
  `solve({p = (3/2)·m·xd}, {xd})` → vazio+NotSupported mesmo com nonzero(m). A F1 absorve o
  análogo grau-1 da Bhaskara formal: x → c/a sob condition `nonzero(a)` publicável.
- Lacuna F1-3 (opcional, só se barato): interseção multi-equação estendida a radicais via
  substituição+canonicalização sobre `canon_rat_functions_equal`; senão gap documentado.
- SM-1/SOLV-D1: `proven_empty==TRUE` enganoso em multiplicidade — DONO: fix-solvd1 (em curso).
  A F1 consome o resultado; pin de regressão pós-decisão no lote.

## 2. Contratos das lacunas

### F1-1 Equações racionais simples
- Pipeline: `together` → igualdade de numeradores ⇒ polinômio P(x)=0; condições publicadas:
  `nonzero(denom_i)` para cada denominador original coletado (padrão anti-SOLV-003: coletar
  domínios via `collect_poles`-like, nunca hardcode).
- Golden dourado: `x + 1/x = 2` → {x→1} (+{x→?}: checar segunda raiz — num'erador x²−2x+1
  tem raiz dupla x=1; ATENÇÃO colisão conceitual com SOLV-D1/multiplicidade: o lote F1 roda
  APÓS SOLV-D1 landeado exatamente por isso). Condition publicada: `nonzero(x)`.
- Vizinhos obrigatórios: `(x−a)²+b=0` b∈{negativo?,zero,posicional símbolo}; denominador com
  símbolos livres; denominador-zero caso degenerado publicado como condition, nunca silenciado.

### F1-2 Linear simbólico
- `a·x + b = 0`, a símbolo livre: x → −b/a sob `nonzero(a)` published; Complete ⇔ condição
  publicada cobrindo o caso degenerado a=0 (contrato header + SOLV-002 já ratificado).
- Sem hypothesis de domínio: manter dobra honesta atual (não degradar goldens existentes).
- Gatilho real: padrão isolamento velocidade/momento (test-cilindro). Verificar que
  `solve({p=(3/2)m·xd},{xd})` com assumptions nonzeros passa a devolver Replacement.

### F1-3 Interseção com radicais (OPCIONAL)
- Só se reimplementação ≤ ~60 LOC sobre `canon_rat_functions_equal`; senão gap formal.

## 3. Goldens F1 (catálogo §c do plano-canônico)

| entrada | esperado | verificação |
|---|---|---|
| 2x−6=0 | {x→3} Complete cond=∅ | exato |
| x²−5=0 | {±√5} canônico Complete | subst exata |
| x²+z−4=0 | ±√(4−z) + Nonzero(lider) | regressão SOLV-001 |
| x⁵−x−1 Radicals / RootObjects | NotSupported / root_of k=0..4 count==grau | contagem estrutural |
| x²+2x+1 | pós-SOLV-D1: proven_empty()==false | REGRESSÃO SOLV-D1 red→green |
| x+1/x=2 | x→1 + nonzero(x) | subst + domain |
| a·x+b=0 símbolo | x→−b/a + nonzero(a) | gatilho cilindro |
| Sistema inconsistente | proven_empty()==true | golden atual mantido |

## 4. Arquivos-alvo, orçamento, portões

- Alvos: `src/solver/solve.cpp`, `src/solver/solve_detail.cpp`; possível extração privada
  `src/solver/rational_reduce.{hpp,cpp}` (MESMO módulo solver-symbolic, manifesto+CMake).
- Budget: +~250 LOC ≈ +8–12 KiB (solver-symbolic ~41 KiB de 200 KiB).
- Portões por sub-lote: ctest 100% + function_length --check + module_budget --check
  build-embed + embedded NO_EXCEPTIONS. Ciclo serial revisao-redundancia→mantenedor-docs.
- Concorrência (regra 9): ler git diff dos alvos antes de editar; otimizacao-tamanho e
  w-mat03 podem ter WIP em node_build/poly_canon — paths disjuntos, mas releitura obrigatória.

## 5. Gate de início (NÃO NEGOCIÁVEL)

- [ ] commit SOLV-D1 no log (fix-solvd1) — confirmado ausente em bc70a88
- [ ] commit D4 SYMMATH_STACK_BUDGET (otimizacao-tamanho) — confirmado ausente em bc70a88
- Ambos reportados ao orquestrador via agent_send na abertura.

## 6. Alinhamentos registrados (eco do autopiloto-todo)

- **DES-12/D5**: o usuário exige que o contrato escrito LISTE quais APIs usam identidade como
  recusa. A F1 NÃO cria segundo padrão de recusa silenciosa: toda recusa nova publica
  FailureKind explícito + condição publicada; o lote F1 coordena com o dono do COR-02 slice
  (`4ce016c`, truncamento jamais publicado como sucesso) antes de fechar fronteiras de falha
  em solve — alinhamento combinado via autopiloto-todo.
- Superfícies verdes estáveis reutilizáveis pela F2 (verificadas pelo autopiloto no HEAD):
  SLD-03 RootOf coerente (`dfc3d4a`), TRG-04 trig_factor por fatoração de anel (`7cb0773`;
  extensão = TRG-04b AGUARDA-DECISÃO / D7 REJEITADA — fora do escopo), CPL-07 (recusa
  string→AST pinada, não há parser textual), ALG-BUDGET-PARTIAL (`21b3463`).