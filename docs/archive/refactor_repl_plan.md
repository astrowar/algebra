# Plano de refactor do REPL — pós F1–F4 (dez/2026)

Data: 19/dez/2026 · Base: `9b1fecb` + working tree F1–F4 não commitado ·
Alvo: `ui/src/session.c` (2932 linhas), `ui/adapter/symmath_adapter.cpp` (6159 linhas)

## Por que agora

Duas rodadas seguidas mexeram no REPL (E1/E2 em `e3dd8aa`; F1–F4 em
`docs/audit_repl_eval_fold.md`) e o código absorveu as correções por acréscimo:

- `expand_walk` (expansão de bindings) cresceu de varredura simples para
  recursão com tabela designadora, pilha de sombreamento e interação delicada
  com DECL-FIRST — a primeira versão do sombreamento quebrou 4 pins
  (191/194/197/198). É hoje a área de maior risco por linha.
- `session.c` é um monolito: tabela de comandos, sugestões, `assume`, `plot`,
  bindings/expansão, `try_assign`, dispatch e loop REPL, com protótipos
  adiantados espalhados (ex.: `gate_eval_presentation` declarado duas vezes).
- `symmath_adapter.cpp` é outro monolito: conversão, `eval_expression_op`
  (cadeia de ~43 `if (name == ...)`), handlers `op_*`, subsistema `deq_*`
  (dsolve) e desigualdades, com estado global (`g_declared_storage`,
  `g_derivative_computed_mode`).
- Três fontes de verdade sobre comandos: tabela `CMD` (session.c), lista
  `is_expression_op_name` + if-chain (adapter) e tabela `designator_mode`
  (session.c). Arities e designadores podem divergir silenciosamente.

Nenhum defeito aberto depende de refactor (329/329 verde). O refactor é
estrutural: extrair, nomear e testar — sem mudar comportamento.

## Princípios (não negociáveis)

1. **Goldens byte-a-byte são o contrato.** Corpus (315 casos) + `ctest` 329/329
   + `tools/full_check.sh` verde em cada fase. Nenhuma regeneração de
   `.expect.txt` em fases de extração; regeneração só para pins **novos**
   (Fase 1) ou comportamento novo aprovado.
2. **Sem mudança de comportamento.** Refactor ≠ correção. Achados novos vão
   para o doc de auditoria, não para a fase em curso.
3. **Sem tocar na lib** (`include/`/`src/` da symmath) — disciplina F2.
4. **API pública estável:** `ui/include/sym/session.h` e `engine.h` sem
   mudança de layout de `sm_session`/`sm_engine` (hospedeiros e testes
   compilam contra eles).
5. **Fases independentes e mergeáveis:** cada fase fecha verde e pode parar.
6. **Caracterização antes de mover código** (Fase 1 antes da 2).

## Fase 0 — Baseline e commit (meio dia)

- Commitar o working tree F1–F4 (`session.c`, `symmath_adapter.cpp`, 13
  `.expect.txt`, `docs/audit_repl_eval_fold.md`) como unidade.
- Rodar `tools/full_check.sh` (lib 30/30, UI 329/329, guard de strings) e
  registrar o resultado neste doc (preencher "Baseline" abaixo).
- Snapshot: `git status` limpo; lista de pins no commit.

**Saída:** árvore limpa, baseline medido.

## Fase 1 — Caracterização: fechar o gap binding × designador (1–2 dias)

A F4 documentou que nenhum pin exercita binding + designador. Antes de mexer
em `expand_walk`, transformar a evidência do doc em regressão permanente:

- Novos casos de corpus (`.in.txt`/`.expect.txt`, sem `--record` cego: saída
  conferida à mão contra a tabela de evidência da F4):
  - `x=0` → `solve(x*x==0,x)`, `solve(x==1,x)`, `diff(x^2,x)`, `intg(x,x)`,
    `series(exp(x),x,0,3)`, `x+1` (binding de valor intacto);
  - `x=3` → `diff(x^2,x)`, `substitute(x+1,x,5)`, `grad(x^2+y^2,[x,y])`,
    `analyze_rational(1/x,x)`;
  - `y = function(x)` → `dsolve(D(y(x),x)+1==0,y)` (DECL-FIRST × sombreamento);
  - `solve(x==x,x)`, `solve(1==1,x)` (identidade, `<complete> x: qualquer valor`).
- Estender `test_universal_expr` (que já faz paridade comando × catálogo ×
  tabela) para cobrir a tabela designadora: todo nome designador deve ter
  aridade mínima ≥ 2 na tabela `CMD` ou em `is_expression_op_name`.

**Saída:** ctest > 329, todos verdes; gap da F4 fechado.

**Concluída em 19/dez/2026** (`fix(repl): Fase 1`): pins 382–385 no corpus
(binding zero/três, dsolve × DECL-FIRST, identidade de `solve`) + guard
`guard_designators_match_expected` em `test_universal_expr` (exportado
`sm_designator_mode` em session.h; paridade nos dois sentidos: lista esperada ×
tabela, e comandos/expr-ops/catálogo sem designador fora da lista).
ctest: **333/333**.

## Fase 2 — Descompor `session.c` (2–3 dias)

Extrair módulos C puros, mesmo `sym_ui_core`, layout de `sm_session` intacto.
Cabeçalho interno `ui/include/sym/session_internal.h` (ou `ui/src/internal.h`)
para o que atravessa módulos; eliminar protótipos adiantados espalhados.

| Módulo novo | Conteúdo | Origem em session.c |
|---|---|---|
| `ui/src/session_expand.c` | `find_var`, `reserved_name`, `decl_function_var`, `designator_mode`, `is_shadowed`, `expand_walk`, `expand_bindings`, `has_binding_ref`, `exp_ctx` | linhas ~1110–1620 |
| `ui/src/session_cmds.c` | `run_session_cmd`, subsistema `assume` (`build_assume_spec`, `run_assume`), `run_plot` | ~470–1000, ~2113–2420 |
| `ui/src/session.c` (restante) | tabela `CMD`, sugestões, `emit_*`, `split_args`, `run_call`, `run_bare`, `run_core_span`, `try_assign`, loop REPL, `sm_session_*` | resto |

Ordem de extração: `session_expand.c` primeiro (maior risco, já caracterizado
pela Fase 1), depois `session_cmds.c`. `argbuf`/`subs` continuam no
`sm_session` (estado da linha atual); nenhum global novo.

**Riscos:** `expand_walk` usa `argbuf` como scratch e recursão sobre `s->subs`;
mover sem mudar a ordem de escrita. `run_core_span` é o único chamador de
`expand_bindings` (e `run_call`/`try_assign` usam `find_var`).

**Saída:** `full_check` verde, zero diff no corpus.

**Concluída em 19/dez/2026** (`refactor(repl): Fase 2`): `session.c` 2932 →
1642 linhas; novos `session_expand.c` (521) e `session_cmds.c` (781) + header
interno `ui/src/session_internal.h` (funções compartilhadas un-static;
`exp_rc` migrou para ele). `reserved_name` passou a usar os accessors
`sm_command_count`/`sm_command_name` em vez da tabela `commands` local.
`full_check`: lib 30/30, UI **333/333**, guard OK; zero diff em `.expect.txt`.

Refino do escopo (mesma fase): `exp_ctx` plano (array de sombreamento com
push/pop) virou `exp_state` compartilhado (ciclo/profundidade) + `exp_scope`
lexical com `parent` — cada designador abre um filho no frame da chamada e
`is_shadowed` sobe a cadeia; a fonte de binding resolve no escopo do uso.
Sem mudança de comportamento (333/333 + sonda de aninhamento: `diff(y,x)`
com `y=x+1` → `1`, `diff(diff(x^2,x),x)` → `2`).

## Fase 3 — Descompor o adaptador (3–4 dias)

Primeiro, criar biblioteca: `symmath_adapter_lib` (STATIC) em `ui/CMakeLists.txt`
e ligar `smu_adapter`, `test_regressions_c45` e `test_universal_expr` a ela —
hoje os dois testes compilam `adapter/symmath_adapter.cpp` direto, o que
impede divisão por arquivos.

Depois, extrair (mesmo namespace, sem mudar assinaturas `sm_status op_*`):

| Módulo novo | Conteúdo |
|---|---|
| `ui/adapter/adapter_convert.cpp` | `convert*`, `text_to_expr`, `expr_to_text`, `span_to_string` |
| `ui/adapter/adapter_expr_ops.cpp` | `eval_expression_op` — cadeia de 43 `if` vira tabela de dispatch nome → handler (funções pequenas por nome) |
| `ui/adapter/adapter_ops.cpp` | `op_eval`, `op_diff`, `op_integrate`, `op_solve`, `op_equivalent`, demais `op_*` |
| `ui/adapter/adapter_dsolve.cpp` | subsistema `deq_*`, `op_declare_fn` |
| `ui/adapter/adapter_ineq.cpp` | `solve_inequality_core` e helpers `ineq_*` |

**Riscos:** helpers compartilhados entre módulos (`convert`, `conv_refuse`,
`format_into`, `copy_capped`, `collect_free_symbols`) — declarar em
`ui/adapter/adapter_internal.h`; `g_declared_storage` fica junto ao dsolve
na Fase 5, não nesta.

**Saída:** `full_check` verde, zero diff no corpus.

**Concluída em 19/dez/2026** (`refactor(repl): Fase 3`): `symmath_adapter_lib`
(STATIC) com `adapter_convert.cpp` (18), `adapter_ineq.cpp` (10),
`adapter_expr_ops.cpp` (5), `adapter_dsolve.cpp` (32) e `adapter_ops.cpp` (39)
+ `adapter_common.h` (includes, globais, structs de trabalho e declarações
cruzadas); `smu_adapter`, `test_regressions_c45` e `test_universal_expr`
linkam a biblioteca. `symmath_adapter.cpp` removido. O `namespace {` anônimo
saiu (funções cruzadas ganharam linkage externo via header). `full_check`:
lib 30/30, UI **333/333**, guard OK; zero diff em `.expect.txt`.

**Adiado da Fase 3 (registrado, não esquecido):** converter a cadeia de 43 `if`
de `eval_expression_op` em tabela de dispatch nome → handler. O split foi
mecânico e seguro; a conversão da cadeia muda o corpo de cada ramo e exige
uma rodada própria com verificação por família (pins de `test_universal_expr`).

## Fase 4 — Fonte única de metadados de comandos (1 dia)

Hoje aridade/designador vivem em 3 lugares. Consolidação **sem fundir os
dois paths de dispatch** (são semânticas diferentes: `run_call` quebra
argumentos como texto; `eval_expression_op` parseia AST — fundir é escopo
separado e arriscado):

- `designator_mode` (session.c) passa a ser a única tabela de designadores,
  com aridade mínima/máxima por nome, e o teste de paridade da Fase 1 passa
  a conferir `CMD` × `is_expression_op_name` × designadores.
- Documentar a divisão de responsabilidades em `ui/docs/grammar.md`
  (CMD = forma comando; expressão = forma avulsa; designador = camada de
  expansão de bindings, anterior a ambos).

**Saída:** paridade testada em CI; divergência vira falha de teste, não bug.

**Concluída em 19/dez/2026** (`refactor(repl): Fase 4`): a tabela designadora
de `session_expand.c` virou fonte única enriquecida (`mode`, `min_args`,
`max_args`, `only_when` — o caso especial do `dsolve` saiu do `expand_walk`
para a tabela); novos accessors `sm_designator_arity` e `sm_command_arity`.
`guard_designators_match_expected` confere modo+aridade+only_when contra a
lista esperada, sanidade estrutural do modo, e espelhamento exato da faixa
CMD para nomes de comando. Teste negativo: mutar `intg` 2-5→2-4 falha com
2 divergências nomeadas. `full_check`: lib 30/30, UI **333/333**, guard OK.

Decisão registrada: os dois paths de dispatch (CMD × expressão) seguem
separados por design (textos crus vs AST) — a Fase 4 unifica só os
*metadados*, não os paths.

## Fase 5 — Estado global do adaptador (decisão, 1 dia)

Auditar os 9 usos de `g_declared_storage`/`g_derivative_computed_mode`
(`op_declare_fn`, caminho `D` computado). Opções:

1. **Manter** com comentário de escopo (processo único, `adapter_main` cria
   um engine) + teste que intercala duas sessões e prova isolamento.
2. **Mover** para contexto por-engine — só se `sm_engine` admitir sem quebrar
   o layout público; caso contrário, **não fazer** (princípio 4).

**Saída:** decisão registrada em `docs/audit_repl_eval_fold.md` ou novo doc
curto; comportamento idêntico.

**Concluída em 19/dez/2026** (`refactor(repl): Fase 5`): decisão = **manter
process-global** (mover exigiria heap em `engine_init` + `destroy` que nenhum
host chama; contrato stateless preservado). Auditoria registrada em
`docs/adapter_estado_global.md`. A auditoria achou um bug real: a remoção
(`!nome`) deslocava só `g_declared_functions`, deixando `g_declared_vars`
 apontando para a variável da entrada removida — corrigido + travado por
`pin_declared_registry_interleaved` e `pin_deriv_computed_mode_restored`.
`full_check`: lib 30/30, UI **333/333**, guard OK.

## Fase 6 — Endurecimento (contínuo)

- Estender `ui/tests/test_fuzz.c` para a expansão: propriedades (expansão de
  linha já expandida é idempotente; designador nunca vira valor de binding).
- Re-rodar `tools/full_check.sh` + guard de strings a cada fase.
- Performance de `expand_walk`: fora de escopo (linhas ≤ 512 bytes; medir
  antes de otimizar — casa: nada sem medir).

**Concluída em 19/dez/2026** (`test(repl): Fase 6`): novo alvo
`test_session_expansion` (sessão real + adaptador) com 7 grupos de
propriedades da expansão — valor/recursão, sombreamento, escopo de uso da
fonte, designadores aninhados, solve/lista, ciclos/`_` não definido e
profundidade de cadeia (teto `SYM_UI_MAX_VARS`). `test_fuzz` já exercitava
linhas aleatórias contra a sessão (com test_engine); as propriedades
semânticas precisavam do engine real. `full_check`: lib 30/30, UI
**334/334**, guard OK.

## O que NÃO fazer

- Não fundir `run_call` e `eval_expression_op`.
- Não regenerar goldens em fases de extração (diff inesperado = parar e
  investigar, não `--record`).
- Não mudar `sm_session`/`sm_engine` nem assinaturas `op_*`.
- Não corrigir G1–G3/G5–G6 dentro do refactor (lacunas da auditoria; G6
  `x+1+1` é decisão de escopo do fold F1).
- Não otimizar sem medir.

## Baseline

Fase 0 concluída em 19/dez/2026:

- Commits: `b5ff7ca` (F1–F4 + docs de auditoria) e `cf063ea` (este plano).
- `tools/full_check.sh`: **lib 30/30, UI 329/329, guard de strings OK** (333/333
  após a Fase 1, com os 4 pins novos de corpus).
- Achado da Fase 0: o `ctest` anterior reportava 329/329 com binário
  `test_universal_expr` desatualizado (rebuild só de `smu_adapter`). Com o
  rebuild completo, 4 expectativas em `test_universal_expr` pinavam a política
  pré-F1 (corrigidas: `add(1,1)`→`2`, `add(-2,2)`→`0`, `add(1,1/8)`→`9/8`) e
  `op_eval_at` (CMD) não aplicava o fold que `op_eval` aplicava à rota
  expressão — fold adicionado em `op_eval_at`, restaurando comando ≡
  expressão e exigindo 1 pin novo (85 `list(3,3)`). Fix commitado em
  `fix(repl): baseline Fase 0` (ver `git log`).
