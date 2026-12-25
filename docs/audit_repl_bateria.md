# Auditoria REPL — bateria exaustiva pós-ondas (dez/2026)

Data: 18–19/dez/2026 · Base: v2 `e3dd8aa` · Alvo: `ui/build-adapter/smu_adapter.exe`
(doc única desta auditoria; `evidence/repl_exhaustivo/` guarda os artefatos brutos —
casos e runner versionados; saídas capturadas regeneráveis via `run_probe.sh`).

## Contexto e método

Rodada de consolidação após o fechamento das duas ondas lib (`onda1-lib-fecho` → rational_reduce +
suíte; `sprint2-lib-pendencias` → gate ROM §20.1 + pins Gauss ℝ²), integradas por merge sequencial
(`a6dcb1f`, `687bc82`) e validadas (root ctest 30/30, guard strings RC=0).

Bateria adversária sobre a superfície REPL **além dos pins pinados**:
- 54 casos novos (`evidence/repl_exhaustivo/cases/*.in`): sintaxe malformada, numéricos extremos
  (overflow/zér/o/fora-de-domínio), estresse de profundidade e tamanho (parênteses ×500, soma ×5000,
  expand aninhado ×200, linha 100k chars), tipos mistos vetorial×escalar, linalg singular/dimensões,
  seletores fora de faixa, bytes inválidos/controle/acento, citações.
- 7 baterias anteriores reaproveitadas (`evidence/book_suggestions/p1..p7`).
- Protocolo: uma sessão por caso, timeout 20s, captura completa em `evidence/repl_exhaustivo/results/`,
  varredura por tokens suspeitos (`Segmentation|std::|terminate|what()|Assertion|_ZN…|unhandled`),
  alarme de output > 50KB. Runner: `evidence/repl_exhaustivo/run_probe.sh`.
- Critério de erro da casa: crash/hang/vazamento = grave; recusa sem causa nomeada = violação de
  política; silêncio sem recusa onde há dados do usuário = perda silenciosa.

## Resultado global

- **0 crashes, 0 hangs, 0 tokens suspeitos em 61/61 casos.**
- Suítes ui: 324/324 pré-correção; root ctest 30/30; pós-correção E1/E2: **UI 329/329** (pins
  377–381 novos; reconfigurar CMake — o glob do corpus corre no configure).
- Estresse dentro do projeto: linhas acima do buffer do host são recusadas POR NOME ("linha excede o
  buffer do hospede") e o processo sobrevive; output grande é eco dos bytes descartados, não explosão.

## Achados

| # | Defeito | Severidade | Status |
|---|---------|-----------|--------|
| E1 | `solve()` recusava SEM causa nomeada (`recusado: entrada invalida para esta operacao`) | MÉDIO | **CORRIGIDO** — `847d193` |
| E2 | última linha SEM newline final descartada em silêncio no EOF | MÉDIO-BAIXO | **CORRIGIDO** — `6630235` |
| E3 | bytes inválidos/controle/acento removidos silenciosamente (mudam semântica) | BAIXO | **ABERTO — decisão do dono** |
| E4 | `part()` tem dois caminhos de erro incoerentes | BAIXO | **ABERTO — raiz é gap Sprint 3** |
| E5 | `1e400` recusa com causa rotulada `integer_fora_do_alcance` | COSMÉTICO | **ABERTO** |

### E1 — corrigido (merge `e3dd8aa`)
- `solve(x,y)` / `solve(1,x)` / `eval(solve(x,y))` → `<solve_requires_relation>` (literal novo,
  append-only; distinto de `relation_not_an_equation` da lib — ali a relação existe mas não é equação).
- `solve(x==y,x,y)` → `<solve_arity>` REUSADO (zero literal novo; o token já vivia na rota
  forma-expressão — fecha paridade CMD≡expressão, fato [SHC-222]: a sessão transporta até 4 argv).
- Molde: precedente `9d39f87` (dsolve). Canal tipado solver ⇒ matriz de falhas NÃO tocada (regra 4);
  tokens normatizam em `ui/docs/grammar.md` + INDEX. Pins 377–379 (377 causa nas duas rotas, 378
  aridade CMD, 379 controles: `solve(x==y,x)` continua resolvendo).

### E2 — corrigido (merge `e3dd8aa`)
- Host passa a fechar a linha pendente no EOF com CR (slot NUL garantido por construção) e avaliá-la;
  `printf '2+'` agora sai com o mesmo `erro[sintaxe] coluna 3: unexpected token` da forma terminada.
- Face oversized legada preservada byte-a-byte (restos já descartados por nome seguem reentregues sem
  terminador — corpus 145 cmp idêntico pós-banner; exceção legada `terminator_dropped` intacta).
- Pins 380/381 (stdin sem trailing newline; RED coletado em `evidence/fix_e1e2_red.txt`, GREEN em
  `_green.txt`, sonda `evidence/fix_e1e2_probe.sh`).

### E3 — ABERTO: descarte silencioso de bytes não-ASCII/controle
Repros medidos: `\xff\xfe` → linha some sem recusa; `caf\xe9` → símbolo `caf` AVALIADO como exato;
`x\x01y` → `xy` (= produto x·y — mudança de semântica sem aviso). Não há política ASCII escrita em
`docs/politica_strings.md`, `docs/portabilidade_stdcpp.md` nem `ui/docs/grammar.md`.
**Próximo passo (decisão do dono)**: ou normatizar política de descarte nomeado (ex.: motivo
`non_ascii_input_discarded` + coluna, molde das recusas de buffer), ou declarar explicitamente na
gramática que bytes não-imprimíveis são ignorados por design. Mudança toca o lexador do host — exige
OK porque altera strings observáveis.

### E4 — ABERTO: coerência de `part()` (raiz: Part fora do catálogo)
`part([],1)` → erro SINTÁTICO antes da resolução de nome; `part([1,2],1)` → "unknown function name".
Mesma função, dois caminhos de erro. Raiz registrada: `part` não está no catálogo confirmado de 69
funcs; a spec verificada existe (`docs/mathScript/Part.md`, WolframScript 12.3) e as faces LU/
eigensystem/Part estão na fila Sprint 3 (`docs/archive/pontos_de_retomada_2026-12.md` item 5).
**Próximo passo**: ao aterrissar Part/Sprint 3, pinar a ORDEM de validação (resolver nome antes de
validar argumento) como caracterização; não consertar isoladamente agora (moveria erro sem destino).

### E5 — ABERTO: rótulo de causa trocado em literal decimal
`1e400` e `-1e400` recusam com `integer_fora_do_alcance` — literal DECIMAL rotulado como inteiro.
**Próximo passo**: trocar/expandir o literal (append-only: novo token p/ literais decimais fora de
alcance, manter o antigo publicado só onde o fato é de fato inteiro) OU aceitar como custo se a troca
mover goldens desproporcionalmente. Cosmético — baixa prioridade.

## Comportamentos honestos CONFIRMADOS (não-bugs)

- `1/0`, `1/0.0` permanecem EXATOS simbólicos (`1 * 0^(-1)`) — disciplina "jamais fabricamos float
  falso"; avaliação numérica explícita é caminho separado.
- `sqrt(-1)`, `log(0)`, `log(-5)`, `0^0` preservados na forma exata (faces de complexos exatos em
  Q(i) já existem: `conj`/`abs_c`, commit `8ead04e`).
- Overflow/fora-de-alcance recusado com causa (só o RÓTULO de E5 é questionado).
- Juxtaposição `x y z → x*y*z` é design documentado.
- Funções fora do catálogo (factorial/mod/asin/eigensystem…) geram sugestões "did you mean" corretas.
- Recusas dimensionais de linalg nomeadas: `matmul_dim_mismatch`, `dot_dim_mismatch`,
  `matrix_row_not_a_list`, `matrix_singular_proved`.
- Baterias p1–p7: todas as recusas saem com causa nomeada (dsolve/diff_order/iter_range_inverted…).

## Pendências decorrentes (fila consolidada)

1. **E3** — decisão de política de bytes não-ASCII/imprimíveis (dono).
2. **E5** — rótulo decimal vs inteiro (cosmético).
3. **Sprint 3** — faces LU/eigensystem/Part (resolve E4 na raiz) + RSA/combinatório toolkit (Sprint 4).
4. **feat-sistemas-nl** — branch remoto ainda aguarda ctest completo do worktree + merge coordenado
   (item 1 do ponto de retomada anterior; NÃO tocado nesta rodada).
5. **Gauss ℝ² iterada** — adiada com motivo medido (§ evidence/sprint2lib_progress.md): falta caminho de
   borda −∞ + cisão e^{a+b}; O witness pinado antigo tinha expoente POSITIVO (corrigido nos pins
   0770897). Porta separada p/ ranges≥2 recuperaria ~6,5 KiB por gc-sections (decisão de API, dono).
6. **Memoization de painel interno** do quadrador aninhado (alavanca de custo registrada; alteraria
   valores observáveis de pins GT — exige OK).
7. **Extensões do harness trocadas nesta sessão**: `@tintinweb/pi-subagents` removido; instalados
   `pi-agents@0.47.0` + `pi-scheduler@0.3.2` (carregam em sessão nova / `/reload`).

Retomada segura: `git pull`, ler este arquivo + `docs/archive/pontos_de_retomada_2026-12.md`.