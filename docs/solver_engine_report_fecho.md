# REPORT-SÍNTESE — Missão Solve Engine GO F1+F2 (FECHADA)

> Documento de fechamento da missão executiva despachada pelo usuário/orquestrador. Escopo GO:
> **F1 poly lacunas + F2 famílias trig n∈ℤ**; exp/log (F3) e EDO (F4/F5) ADIADOS por decisão
> vinculante (docs/TODO.md §DEC §PACOTE PÓS-QUESTIONÁRIO, D1/D5). Read-only plan-canônico:
> docs/TODO.md §SLD-SOLV-F3..F5. Contratos de execução: docs/solver_engine_prep_f{1,2}.md.

## 1. Gates pré-execução (todos satisfeitos antes de qualquer edição)

| Gate | Requisito do usuário | Landing | Estado |
|---|---|---|---|
| G2 — SOLV-D1 | proven_empty enganoso corrigido ANTES de F1 | `26b2416` | ✅ auditado linha-a-linha pelo lead (loop de higiene encerrado sem corretivo) |
| G3 — D4 HWM | SYMMATH_STACK_BUDGET + medição xtensa/QEMU | `7c424ce` (ledger §8) + `9ddfeed` (manifest) + `b311d4e` (mechanism) | ✅ espera estrita mantida contra oferta de gate parcial |
| fix-s1-lote | motor identidades sonoro p/ F2 | já landeado pré-missão | ✅ confirmado no log |

Preparação read-only durante gates fechados: levantamento de código + rascunhos de contrato
(`3eca407`, deltas `456d172`) — zero edições em src/include/testes até abertura.

## 2. Sub-lotes entregues (cada um: RED→GREEN + portões + revisor APPROVED + mantenedor push)

| Sub-lote | Escopo | Hash | Evidência-chave |
|---|---|---|---|
| **A — TRG-03** | valores especiais π-opaco: tabela estrutural sen/cos/tan nos quartos, polos=ausência honesta | `a955f3e` | RED 10 falhas→0; 3 negativos anti-palpite (sin(π/3), tan(π/2), sin(π/5)) |
| **B — sin mono-termo** | família {arcsin(c)+2πk, π−arcsin(c)+2πk}+integer(k); porteiro DEC-S1=A | `884773c` | sonda do revisor probe_famb: zero hole conhecido |
| **C — cos/tan/afim** | períodos próprios (tan=π pinado); afim racional concreto rede π/a·k | `16a2c67` | golden obrigatório sin(2x−π/3)=0⇒π/6+πk/2 por cobertura-de-rede M-host |
| **D — zeros simbólicos** | DES-09 fechado: sin(kL)=0⇒k=nπ/L integer(n)∧nonzero(L) DEC-09=A explícito; pegadinha racional-dependência pinada POR DESIGN (dono GM/Bloco 2) | `94ce26b` | pin test-box evoluído SUPERSEDED com verificação tripla ±1e-10 |
| **F1 — poly lacunas** | racionais simples (common-denominator CONS-01 + nonzero(denom) coletados) + linear grau-1 paramétrico (gatilho cilindro fechado) + fix soundness is_zero_term Mul-aninhado | `08a3ce8` | golden À MÃO x+1/x=2⇒{1} comportamento REAL pós-SOLV-D1; RED 18→0 |

## 3. Substantivos do sub-lote B pendurados aqui por rastreabilidade (omissão de corpo do
commit `884773c`, decisão registrada: sem corretivo histórico; referência cruzada permanente)

1. **Contrato**: docs/solver_engine_prep_f2.md §3 linhas 1–4 (`456d172`) — escopo mono-termo
   arg-nua, dois geradores, determinismo principal-primeiro.
2. **Condição dura do usuário (DEC-S1=A)**: família NUNCA Complete sem prova de completude
   publicada; c símbolo ⇒ BranchLimited POPULADO; enum novo `Partial` REJEITADO nesta entrega
   (additive-mínimo; granularidade fina futura = DEC própria — eco do orquestrador registrado
   no prep §3).
3. **Pré-requisitos honrados**: TRG-03 primeiro dentro da F2 (`a955f3e` precede B/C/D);
   SOLV-D1 intocado (`26b2416`); gate DEC-04=B preservado como golden negativo.
4. **RED→GREEN**: tmp/famB_red.txt 9 falhas nas positives → green 295/295.
5. **Sonda de sonoridade do revisor** (tmp/probe_famb.cpp): risco teórico sin(x)−2√4=0 forcando
   Complete sem bound caiu em BranchLimited honesto — zero hole conhecido.
6. **Nota de manutenção viva**: rechechar simplify-vs-Complete se um dia `simplify` ganhar
   extração de radicais quadrados perfeitos (√4→2) — ponto exato a rechecar é o parse não-Rational
   do c antes do gate de unidade (registrado pelo revisor no ciclo B).
7. **Desvio aceito**: dobra de sinais −(−c)→c via simplify() pública (ADD canônico não dobra
   sob CONS-01); aritmética exata/determinística; poly_canon ordem canônica intocada.
8. **c=0 Real**: geradores NÃO-colapsados arcsin(0)+2πk/π−arcsin(0)+2πk — enumeração completa
   preservada; golden incorporado no ciclo C conforme pedido do revisor.

## 4. Contratos transversais honrados na série inteira

- Complete ⇔ argumento publicado em conditions (contrato header + SOLV-002 herdado).
- DEC-09=A: nonzero EXPLÍCITO publicado (`4cc3b5c`), nunca inferido em silêncio.
- Ausência > palpite em toda dobra; Estimated jamais promovido (F10/DEC-07=B); DES-11:
  goldens trig estruturais equivalent(), verificação numérica via M-host std rotulado.
- Zero superfície pública nova em TODOS os sub-lotes (include/ intocado; additivo interno puro).
- Proibido lookup de forma famosa (anti-SOLV-003); expected values só EM testes.
- Diretriz pilha ledger §8 (`7c424ce`): recursão rasa/travessia em trig_solve e rational paths.
- Processo consolidado: dossier na mesa do orquestrador NO MESMO CICLO do dispatch ao revisor.

## 5. Resíduos e filas derivadas (não bloqueantes)

- **SLD-06** (fila, dono arbitrado GM/Bloco 5): interseção multi-equação estendida a
  radicais/símbolos — canal conditions+substituição-canônica.
- **COR-01c** (coordenação core): head() cego para funções-definidas-por-usuário — resolver F1
  evita uso; unificar replace_variable_node privado quando INT-05/N2 landear (nota do revisor).
- Vizinhos (x−a)²+b na forma FATOREADA: NotSupported (limitação read_x_term pré-existente, gap
  registrado fora do escopo F1).
- tan(a·u+b)=0 simbólico: pinado como negativa correta (rede própria exigiria polo-exclusão
  paramétrica — fora das linhas 1–7 do prep).
- Pegadinha sin(x)=sin(kx): ausência POR DESIGN declarada no teste; dono futuro GM/Bloco 2.
- F3 exp/log e F4/F5 EDO/GM: ADIADOS por decisão vinculante — reavaliar depois (materials:
  planos §FASE 3/4/5 do plano-canônico permanecem válidos como briefing futuro).

## 6. Portões finais (medições convergentes lead/revisor/mantenedor)

ctest FULL 37/37 nos dois ambientes (árvore + snapshot isolado base+staged); function_length
rc=0 baseline 35 SEM --update; module_budget rc=0 solver-symbolic 65.200 B/200 KiB dedicado
HY-03; flash mínimo inalterado por dead-strip (atribuição factual SZ-P4 busy, sem juízo global);
goldens D01/D04 intocados em todos os ciclos; zero escritas git por agentes da missão.