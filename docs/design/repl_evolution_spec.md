# SPEC DE EVOLUÇÃO DEFINITIVA DO REPL — 12 áreas × estado medido × ondas pós-uiA/uiB

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: spec executável de 19/dez; ondas R0–R5 sem critério de conclusão registrado neste arquivo.

**Missão (dono):** transformar a proposta de evolução colada (12 áreas, priorização P0→P2) na
especificação executável cruzada com o estado ATUAL da casa. **Fase APENAS DOCUMENTOS** — toda a
implementação vem depois, em onda sequencial (§5), pós-uiA/uiB.
**Branch:** v2 · HEAD desta medição: `b6b11fe` (roadmap aprovado landed; docs-base `fa2dff8`+audits).
**Probes vivos (read-only):** `evidence/spec_read/probe_areas.txt`, `probe_areas2.txt`, `probe_areas3.txt`,
`probe_areas4.txt` (via `ui/build-adapter/smu_adapter.exe --script`) + WL aquecido
`evidence/spec_read/wl_probe.wl`, `wl_probe2.wl` (WolframScript 1.6.0). Fontes lidos: `ui/src/session.c`
(2665 linhas), `ui/src/parser.c`, `ui/adapter/symmath_adapter.cpp` (`kExprOps[]`),
`include/symmath/**`, `docs/politica_strings.md`, `docs/audit_ode_cycle.md` (OAD-101…106),
`ui/docs/interface_contract.md`, `ui/docs/cli_extensions.md`, `ui/tests/repl_corpus/INDEX.md`.
**Documentos-irmãos:** `repl_gap_audit.md` (39 gaps medidos), `api_propostas_calculo.md`,
`api_propostas_abstrata.md`, `repl_roadmap.md` (sprints 0–5 aprovados pelo dono — esta spec é o
derivado executável que o próprio roadmap cita como entrada). Nada aqui duplica os sprints do
roadmap: as ondas §5 são o mesmo cronograma refinado até comando-a-comando, sem renumerar nada.

---

## Índice

- [§0 Sumário executivo — tabela mestra das 12 áreas](#0-sumário-executivo--tabela-mestra-das-12-áreas)
- [§1 As 12 áreas, estado medido ↔ delta ↔ WL ↔ custo ↔ risco ↔ testes](#1-as-12-áreas)
  - [A1 Descoberta contextual (:help <tópico> / :examples)](#a1-descoberta-contextual)
  - [A2 Inspeção (:tree/:inspect/:explain) — AST real e tipo/domínio/exatidão](#a2-inspeção)
  - [A3 Formatação configurável (standard/pretty/linear/latex/debug)](#a3-formatação)
  - [A4 Aproximação N[pi] / numv(pi,50) + :precision](#a4-aproximação)
  - [A5 Histórico inteligente + vars automáticas \_ __ ___ + replay](#a5-histórico)
  - [A6 Funções nomeadas f(x)=expr + gestão de nomes](#a6-funções-nomeadas)
  - [A7 Sistema de hipóteses :assume/:ask + resultados tipados](#a7-hipóteses)
  - [A8 Laudos matemáticos estruturados + :verbosity](#a8-laudos)
  - [A9 Pipeline |> como açúcar puro de composição](#a9-pipeline)
  - [A10 Perfis student/research/compact + :config](#a10-perfis)
  - [A11 Diagnósticos estruturados (P0 do dono)](#a11-diagnósticos)
  - [A12 Sintaxe consolidada de sessão madura + separações arquiteturais](#a12-arquitetura)
- [§2 Conflitos com decisões vigentes e harmonizações obrigatórias](#2-conflitos-com-decisões-vigentes)
- [§3 Plano de ondas sequenciais pós-uiA/uiB (com critérios de done)](#3-plano-de-ondas)
- [§4 Planos de teste REPL — faixas de corpus por área](#4-planos-de-teste-corpus)
- [§5 onde discordo / alternativas argumentadas](#5-discordo-e-alternativas)
- [§6 Artefatos de medição](#6-artefatos-de-medição)

---

<a id="0-sumário-executivo--tabela-mestra-das-12-áreas"></a>
## §0 Sumário executivo — tabela mestra das 12 áreas

Custo: S (<1 dia), M (dias), L (semana+, arquitetural). Onda = sequência de §3 (pós-uiA/uiB).
"Já existe, surpreendentemente" = capacidade medida viva hoje que encurta o trabalho.

| # | Área | Prioridade dono | Já existe (medido) | Delta principal | Custo | Onda |
|---|---|---|---|---|---|---|
| 1 | Descoberta contextual `:help <tópico>` / `:examples <op>` | P1 | `help` sem argumento imprime overview por família; accessors read-only do catálogo já expostos ao parser/session | tópico+arg em `:help`; tabela estática assinatura/restrições/exemplos por op | M | R1 |
| 2 | Inspeção `:tree`/`:ast`/`:inspect`/`:explain` | P1 (prioridade dele no texto) | `format canonical` já dá dump `mul(add(a,b),c)`; `sm_result` já carrega exact/approximate/n_entries/conditions; NodeType é rico | comando de inspeção COM tipo/domínio/exatidão por nó, via nova porta de engine (não tocar internals) | M | R1 |
| 3 | Formatação standard/pretty/linear/latex/debug | P1 | **:format já tem 4 formatos**: `linear\|2d\|pretty\|canonical` (render_linear/render_2d/render_pretty 1096 linhas); recusa nomeada lista os 4 válidos | aliases append-only (`standard`→pretty?, `debug`→canonical) + formatters `latex`/`debug` novos | S-M | R1 |
| 4 | Aproximação + `:precision` | P1 | `numv` já sai com LAUDO completo (método/precisão pedida/efetiva/arredondamento/erro_acotado — medido); lib `numv_eval(root,digits)` pronta; rótulo `[aproximado]` nunca promovido a exato | dígitos `numv(pi,50)` **[terreno uiA — não repetir]**; alias `N()`/`:precision` ficam aqui | S | R1 |
| 5 | Histórico smart + `\_\_`/\`\_\_\_` + replay | P2 | `_` existe e é honroso (recusa antes de existir; `clear` reseta); `:hist` lista ring-buffer; bindings guardam fonte (lazy-form) | `:hist N/search/delete/replay` + slots `__`,`___` | M | R3 |
| 6 | Funções nomeadas + `:vars/:functions/:unset/:reset` | P2 | **declaração parcial VIVA**: `f = function(x)` declara e `f(x)` ecoa `f` (DECL-FIRST, aridade validada); sugestões Levenshtein prontas | decisão de gramática p/ corpo `f(x)=expr`; `:unset/:reset/:functions` | M (+decisão dono) | R4 |
| 7 | Hipóteses `:assume`/`:ask` + resultados `<proven>` | P1 (arquitetural L) | **FACE JÁ EXISTE**: `assume nome >0/<termo/!=0` vivo, viaja p/ `intg` + eval simples; lib tem `Assumptions{real,integer,positive,nonzero,even,odd,injective,...}` + `refine/full_simplify/best_candidate(e, assumptions)` + solve/limit aceitam assumptions | predicados-chave (`real/integer/positive/nonzero`), slot p/ `simplify/solve/limit`, `:ask`, `<proven>true/false/unknown>` tipado | L (win barato parcial) | R2 |
| 8 | Laudos estruturados + `:verbosity` | P1 (arquitetural M-L) | laudo JÁ vive no canal conditions: `intg` → `<closed> log(x)+C condicoes: nonzero(x)`; `solve` → `<complete> resultados:`; verbose on/off/status pinado (corpus 102/109) | níveis compact/normal/detailed/proof SEM quebrar pins; blocos Method/Verification/Completeness por Solve/Integrate/DSolve; ProofOrigin exposto em detailed | M-L | R2 |
| 9 | Pipeline `\|>` | P2 | nada (léxico recusa `\|>` — `unexpected character` medido) | token novo no léxico do núcleo (append-after) + expansão de açúcar NO PARSE (sem engine novo) | S-M | R3 |
| 10 | Perfis + `:config` | P2 | limites de sessão já nomeados (SYM_UI_MAX_*; `width/height` existem); `verbose/format/width` são config ad-hoc | comandos `:config precision/memory/output/profile`; persistência NÃO (sessão volátil) | M | R3 |
| 11 | Diagnósticos estruturados (Reason/Expression/alternativas + categorias distintas) | **P0** | ~71% das malformadas já saem com categoria+coluna; recusas nomeadas de ALTA qualidade quando existem | corrigir CONSTÂNCIA: literais p/ ~5 recusas cruas medidas + taxonomia sintaxe/tipo/args/unsupported/mat-limit/compute-limit/indeterminate + `:diagnostics`/`:explain_error` | M (S p/ literais) | **R0** |
| 12 | Sintaxe de sessão madura + separações arquiteturais | P2 (docs) | **A separação JÁ existe e é contratual**: `sm_engine` = invoke(texto, argv)/handles opacos; REPL C99 malloc-free não conhece tipos da lib (interface_contract.md) | codificar nas 3 interfaces futuras; capítulo "sessão madura digitável" (docs+pins) | S (docs) | R1 (docs) / contínuo |

Legenda de conflitos: nenhuma área deste documento toca det/dot/matmul/inverse/transpose
(uiB, corpus 241–253 na branch irmã) nem desigualdades/numv-dígitos/lim-direcional
(uiA, corpus 209–280 na família de faixas dos irmãos). Interseções declaradas em §2.

---

<a id="1-as-12-áreas"></a>
## §1 As 12 áreas — estado medido ↔ delta ↔ WL ↔ custo ↔ risco ↔ testes

Formato de cada área: **(a)** estado atual MEDIDO · **(b)** delta proposto · **(c)** equivalência WL
quando aplicável · **(d)** custo/dependências/conflitos · **(e)** riscos · **(f)** testes.

---

<a id="a1-descoberta-contextual"></a>
### A1 — Descoberta contextual (`:help calculus`, `:help intg`, `:examples integrate`)

**(a) Estado medido.** `help` sem argumento funciona e imprime overview por famílias
(algebraica/calculo/equacoes/listas/edo/avaliacao/funcoes/analise/constantes/sessao + exemplos
digitáveis + lista "não suportado") — probe_areas #1. Mas `:help intg`, `:help calculus` e
`:examples integrate` TODOS falham hoje: `erro[sintaxe] coluna 6: unexpected trailing text after
'help'` e `unknown session command 'examples'` — `help` aceita zero argumentos (medido). A matéria-
prima estrutural já está exposta read-only: `commands[]` em session.c (nome+aridade mn/mx),
accessors do parser (`sm_catalog_fn_count/name`, `sm_catalog_const_*`) e o próprio help-overview
mantido à mão. Assinaturas ricas existem só em comentários de código (ex.: bloco `[ASSUME]` no CMD
de intg) — não são superfícies públicas.

**(b) Delta.** (i) `:help <nome>` com tópico resolvendo contra três tabelas fechadas (comandos de
cálculo, funções do catálogo, comandos de sessão) — nome desconhecido mantém a recusa/sugestão
Levenshtein atuais; (ii) tabela estática append-only `topic_info[]` por operação: assinatura formal,
restrições medidas (o que a porta recusa), tipos aceitos, método usado, limitações conhecidas
(cross-reference aos cards da casa); (iii) `:examples <op>` fatia a mesma tabela. Conteúdo EM
PORTUGUÊS-BR ASCII consistente com o resto da UI; strings são data, não lógica (política de strings
§diagnóstico).

**(c) WL.** Forma-alvo (não oracle byte-a-byte): as opções públicas das operações WL são metadado
estruturado — medido: `Options[Integrate]` → `{Assumptions -> $Assumptions, GenerateConditions ->
Automatic, GeneratedParameters -> None, PrincipalValue -> False}`. Nota estratégica: a própria WL
trata **Assumptions como opção de primeira classe de cada operação** — respaldo direto do design de
slot-da-hipótese já usado por `intg` nesta casa (A7).

**(d) Custo M · dependências: nenhuma.** Sem conflito com uiA/uiB (camada de apresentação/sessão;
nenhum render file tocado). Atenção só à disciplina ROM: texto de ajuda é rodatanova.

**(e) Riscos.** ROM embed: cada string de tópicos pesa em alvo embarcado — registrar delta no
`docs/size_ledger.md` com disciplina [MEDIR-DEPOIS] (lição ROM-04). Goldens: `help` sem argumento
deve permanecer BYTE-A-BYTE (pin atual); tópico novo não altera saída existente.

**(f) Testes.** Corpus 320–329 (§4): `:help intg`, `:help despeito` (desconhecido+sugestão),
`:examples diff`, help-sem-arg golden intacto. Guard `test_universal_expr` intocado (descoberta não
cria ops).

---

<a id="a2-inspeção"></a>
### A2 — Inspeção (`:tree` / `:ast` / `:inspect` / `:explain`) —AST real, tipo, domínio, exatidão

**(a) Estado medido.** Não há comando algum disso — `(tree)`, `inspect sin(x)+1`, `explain cos(x)`
avaliam como EXPRESSÃO multiplicativa (`[exato] tree`, `inspect * sin(x) + 1` — medido; coerente
com "tudo é expressão"). O que existe e serve de base:
- `format canonical` produz vista fn-style real da árvore: `(a+b)*c` → `mul(add(a,b),c)` (medido) —
  é o mais próximo de `:ast` que a casa já publica;
- o formatador da lib (`core/format.hpp`) faz dump PREFIXADO estável `add(x,mul(2,y))` — duas vistas
  já coexistem;
- `sm_result` já transporta metadado: `exact`, `approximate`, `n_entries`, `conditions`, `qualifier`
  (interface_contract.md) — tipo/exatidão POR RESULTADO já fluem; falta por nó e por sub-expressão;
- `NodeType` é rico (RootOf, Piecewise, Lambda, Apply, Derivative, Complex, Numeric...) — material
  suficiente para "tipo/domínio" honestos.

**(b) Delta.** Comando `:inspect expr` (bloco multilinha): cabeça/tipo (FnKind ou NodeType), forma
canon + prefix, flags exato/aproximado, condições pendentes, profundidade/tamanho; opcionalmente
`--full` com children recursivo (=:tree). `:explain expr` = narrativa de uma linha gerada da MESMA
estrutura (nunca de string avulsa). **Restrição arquitetural (item 12):** o REPL não pode andar nos
internals da lib — a inspeção precisa de uma PORTA NOVA no contrato de engine (ex.:
`SYM_OP_INSPECT` devolvendo canais textuais estruturados), amendment APPEND-ONLY em
`ui/docs/interface_contract.md` (a tabela de sm_op lá declara "operação fora daqui não existe por
contrato"). Alternative barata fase-1: `:inspect` apenas re-formata o que `EVAL`+`canonical` já
devolvem (S), sem porta nova; fase-2 completa quando domain-check da lib expuser tipo formal.

**(c) WL.** Sem oracle direto (WL não imprime sua AST ao usuário); shape-alvo pedagógico é o
espelho de `FullForm` (prefix) + `TreeForm`. Registrar no corpus como referência conceitual, não GT.

**(d) Custo M (fase-1 S · fase-2 M) · deps: fase-2 depende de porta de engine (decisão de contrato).**
Sem interseção com faixas/slices de uiA/uiB (render_pretty intocado; inspect usa buffer próprio).

**(e) Riscos.** Amendment de `sm_op` mexe no contrato inviolável de interface — exige RED primeiro e
merge coordenado (ninguém mais adicionando sm_op concorrente). Risco menor: `:inspect x` colidir com
expressão legítima `inspect(...)`? Não — comandos de sessão casam por prefixo com fronteira de
palavra; mas PINAR que `foo(...)` dentro de expressão segue sendo expressão (goldens c31).

**(f) Testes.** Corpus 340–349: inspect sobre polinômio/racional/transcendente/aproximado/recusado;
pin de que o default continua imprimindo a linha canônica única (nada de inspeção silenciosa).

---

<a id="a3-formatação"></a>
### A3 — Formatação configurável (standard/pretty/linear/latex/debug) SEM mudança de semântica

**(a) Estado medido.** Quase tudo já existe: `:format` aceita `linear|2d|pretty|canonical`
(mensagem de recusa lista os quatro — medido) e há três renderers reais
(`ui/src/render_linear.c` 161L, `render_2d.c` 332L, `render_pretty.c` 1096L). O default é a
apresentação infix-prettificada (`(a+b)*c` → `(a + b)*c`). Ausentes: os nomes `standard`, `latex`,
`debug` — `format latex`/`format debug`/`format standard` todos recusam com erro nomeado bom (medido).
Invariant já garantido hoje: format troca só apresentação; semântica/valores imunes
(arbitragem pinada do dono).

**(b) Delta.** (i) aliases APPEND-ONLY no dispatch de `format`: `debug`→`canonical` (dump fn-style
=recurso de depuração que já funciona), `standard`→DECIDIR donos (proposta: pretty, ver §5-alt-3),
(ii) formatter `latex`: camada NOVA em `ui/src/render_latex.c` seguindo o padrão dos renderers
existentes (entrada: Expression canônica; saída: string TeX ASCII) — a lib já entrega a AST via
channel EVAL/canonical, então é trabalho de presentation pura, sem motor; (iii) documentar mapa
"o que cada formato promete" em ui/docs/grammar.md.

**(c) WL.** `TeXForm` existe, mas medido aqui ele devolve **inertes** em `wolframscript -file`
(`TeXForm[(a + b) c]` → same) — paridade LaTeX da WL depende do frontend; tratamos latex como
shape-alvo próprio da casa, não oracle. Paridade real mensurável: linear/pretty/canonical contra
os próprios pins (já pinados).

**(d) Custo S (aliases) + M (renderer latex) · deps: nenhuma.** CONFLITO DIRETO A EVITAR: uiA owns
"saidas de desigualdades/numv" e uiB "faces matriciais" — o renderer não deve mudar o output
dessas faces; latex para listas-aninhadas/matriz fica PARA DEPOIS (consumidor de uiB decide shape).

**(e) Riscos.** Goldens byte-a-byte: qualquer toque em render_pretty/linear revalida corpus inteiro
— strategy: formatadores novos em arquivo NOVO, aliases só somam strings de aceite (a mensagem de
recusa "format expects..." muda de texto ⇒ esse golden específico precisa de justificativa escrita,
conforme regra de merge da casa).

**(f) Testes.** Corpus 350–359: cada formato × 3 expressões representative + `format bogus` pin
(permanece listando os nomes válidos completos, agora com aliases).

---

<a id="a4-aproximação"></a>
### A4 — Aproximação `N[pi]`/`N[pi,50]` OU manter `numv(pi,50)` + `:precision`

**(a) Estado medido.** `numv(pi)` → `[aproximado] <machine-approximation> ~3.141593` com laudo FULL
no channel conditions: `metodo:machin_leibniz; precisao:solicitada=16;efetiva=15;
arredondamento:ieee754-round-nearest; erro_acotado:max=1.2e-16` (medido — isto já É um mini-laudo,
ver A8). `numv(pi,50)` → `erro[aridade]` (CMD fixo 1..1). Lib pronta: `numv_eval(root,
requested_digits, ...)` (numeric/transcendent.hpp:127). A promoção indevida a exato está IMpossível
por construção: rótulo `[aproximado]` + `carries_approximate()` varre containers
(symmath_adapter.cpp:417 — medido no fonte). Default de dígitos é configurável por chamada na LIB
mas não na SESSÃO.

**(b) Delta.** **Dígitos por chamada `numv(pi,50)` = terreno do uiA** (briefing do dono: uiA =
desigualdades + numv dígitos + lim direcional; audit top-10 item 10 já o endereçou) — ESTA SPEC NÃO
O REPETE; registra só a costura de sessão (argc 1..2 no CMD, comentado `[ASSUME]` no CMD de intg já
mostra o padrão "alargar argc na sessão, adaptador decide"). Fica AQUI: (i) `:precision N | machine`
como setting de SESSÃO que vira o requested_digits-default das chamadas `numv` SEM argumento explícito
(chamada explícita sempre vence o setting); (ii) DECIDIR sobre `N[...]`: ver §5-alt-1 — proposta:
aceitar `N(expr)` e `N(expr,digits)` como FN-alias append-after de numv SOMENTE se o lex marker
`[` de WL exigir token novo; caso contrário manter `numv` canônico + `numeric()` como alias longo.
Regra permanente a pinar: aproximação NUNCA sai com rótulo `[exato]` (já verdadeiro hoje — virar pin
explícito de corpus).

**(c) WL medido (oracle!)** `N[Pi]` → `3.141592653589793`; `N[Pi,50]` → 50 dígitos com sufixo
`` `50 ``; `Precision[N[Pi,50]]` → `50.`; `N[Pi+E,20]` → soma digitalizada com precisão 20. Shape-alvo:
`numv(pi,50)` deve publicar ≥50 dígitos corretos + precisão efetiva rotulada (a casa já rotula tudo —
parity de COMUNICAÇÃO acima da WL; parity de VALOR verificável dígito-a-dígito no corpus).

**(d) Custo S (precision setting; dígitos ficam com uiA) · deps: NONE bloqueante; coordenação com uiA
para a largura do slot.** Sem conflito de faixas desde que a costura do argc seja feita UMA vez
(uiA implementa; waves posteriores só consomem).

**(e) Riscos.** Setting global de sessão vs determinismo/idempotência: script `--script` nunca seta
precision ⇒ goldens inalterados por default; `:precision` muda comportamento FUTURO de numv — exige
que scripts pinadosdeclarem explicitamente quando quiserem dígitos specific (disciplina anti-flake).
ROM: tabela de digits ok; nenhum float novo no core C99 (engine decide).

**(f) Testes.** Corpus 360–367: `numv(pi)` golden intacto; `numv(pi,50)` (RED esperando face uiA);
`:precision 20` + `numv(e)`; `N[pi]` se o alias for aprovado; pin "[aproximado] nunca [exato]".

---

<a id="a5-histórico"></a>
### A5 — Histórico inteligente + vars automáticas `_` `__` `___` + replay

**(a) Estado medido.** `_` existe e é HONROSO: recusa dedicada antes de qualquer avaliação, retorna
último resultado após, e `clear` reseta (medido no audit §6.1 + probe). Bindings guardam o TEXTO-FONTE
(lazy-form, precedencia-safe `(source)`) — cli_extensions.md documenta por quê. `:hist` lista o
ring-buffer sem argumento; `hist 5` recusa (`unexpected trailing text` — medido); overflow+clear
pinados (corpus 146/147). NÃO existem `__`, `___` (avaliam como símbolos livres), search, delete,
replay. Idempotência de sessão já medida: duas execuções do mesmo script → saídas idênticas.

**(b) Delta.** (i) slots `__` (penúltimo) e `___` (antepenúltimo) alimentados pela MESMA máquina de
`set_last_result` (shift register de 3), mesma recusa honrosa quando inexistentes; (ii) `:hist N`,
`:hist /padrao` (substring case-sensitive determinístico), `:hist delete N`, `:hist replay N` —
replay REEXECUTA o texto-fonte no contexto ATUAL (nunca finge estado antigo: bindings resolvidos
hoje; se um binding sumiu, a recusa é a DECL-FIRST normal — honestidade > fantasia); (iii) números de
linha estáveis no `:hist` (posições do ring, já determinísticas). Replay é açúcar de sessão (invoca o
dispatch interno por número), SEM engine novo.

**(c) WL.** `%3`/`Out[n]` existem (medido: `(%3) = Out[0]`), mas a WL guarda resultados, não fontes;
nosso replay-reavalia-no-contexto-atual é DECISÃO CONTRA-WL deliberada (a WL também re-avalia referências
no kernel atual na prática — convergência conceptual a registrar).

**(d) Custo M · deps: nenhuma externa; depende da disciplina lazy-form existente (pronta).** Zero
interseção com uiA/uiB. `clear` deve continuar resetando histórico E os 3 slots (extensão do
comportamento atual de `_`).

**(e) Riscos.** Ring-buffer capado (SYM limits) — replay de item evictado deve RECUSAR nomeadamente
(não reviver). Goldens de hist existentes (146/147) permanecem válidos se formato de listagem não
mudar — manter listagem byte-a-byte e adicionar colunas só em modo novo.

**(f) Testes.** Corpus 380–389: `_`/`__`/`___` shift + clear-reset; replay com binding presente /
removido / índice morto; search sem match.

---

<a id="a6-funções-nomeadas"></a>
### A6 — Funções nomeadas (`f=function(x)` + `f(x)=expr`) + `:vars/:functions/:constants/:unset/:reset`

**(a) Estado medido.** Metade já VIVE: `f = function(x)` → `declared: f = function(x)`; `f(3)` →
recusa ACIONÁVEL ("function application must match its declaration ... only the declared variable is
accepted"); `f(x)` → `[exato] f` (eco simbólico — o corpo NÃO existe: `decl_function_var` exige fonte
exatamente `function(var)`, corpo "= expr fica FORA por ambiguidade com a gramática '='", follow-up
documentado no próprio session.c). Reatribuição por binding DESREGISTRA no motor (sem fantasma nos
gates de D). `:vars` lista bindings; NÃO existem `:functions`, `:constants`, `:unset`, `:reset`
(medido: `unset f`/`reset` avaliam como produtos). Catálogo fechado impede shadowing — binding sobre
nome reservado é recusa nomeada (boa disciplina a preservar).

**(b) Delta.** (i) DECISÃO DE GRAMÁTICA do corpo (único ponto duro da área, ver §5-alt-4): proposta
append-after — LEFT side `IDENT '(' IDENT ')'` seguido de `'=' expr` vira declaração (disambígua por
forma: binding comum nunca tem parêntese no LHS; `==` permanece equivalência). Alternativa mínima:
estender o canal atual p/ `f = function(x, x^2)` (dois campos, zero gramática nova). Dono decide.
(ii) `f(args)` passa a SUBSTITUIR o corpo (avalia args + aplica — exige nó Apply/Lambda da lib, que
EXISTE: `lambda/apply_function` em expression.hpp — win barato); aridade ≠ declarada segue recusa
nomeada atual. (iii) `:functions` (só decls), `:constants` (fatia de pi/e/i + bindings constant-name?
não — só catálogo), `:unset nome` (remove binding + desregistra), `:reset` (= clear de bindings +
assumptions + slots; nome distinto de `clear` porque clear hoje É amplo demais sem declarar escopo).

**(c) WL.** `f[x_]:=x^2`/Function shapes — referenciais de UX, não oracles de saída.

**(d) Custo M · deps: decisão do dono sobre gramática ANTES de qualquer RED.** Lambda/Apply da lib já
existem (medido em discovery.md). Sem interseção com faixas dos irmãos.

**(e) Riscos.** Dupla grafia de atribuição (`a = 1` vs `f(x) = expr`) conFundir usuário — mitigar com
`:help` + mensagens orientativas; collision com `dsolve(eq,y,x)`-style args (IDENT( IDENT ) já tem
caminho próprio em preflight — pinar que dsolve NÃO é sequestrado pela nova gramática).

**(f) Testes.** Corpus 390–399: declare→apply→arity-mismatch→reattribution-desregistra→unset→reset;
pins de dsolve/map/apply intactos.

---

<a id="a7-hipóteses"></a>
### A7 — Sistema de hipóteses (`:assume`/`:ask`) + resultados `<proven>` tipados

**(a) Estado medido — o BIG WIN BARATO desta spec.** A FACE DE SESSÃO JÁ EXISTE E VIAJA:
- `assume x>0` → `hipoteses: x > 0` (medido); suporta `nome > termo / < termo / != termo`, tokens
  localizados por busca (sem exigência de espaço), RHS número-ou-nome, capacity nomeada, `assume clear`,
  listagem nua (session.c:582–745);
- recusa orientativa excelente para `assume a=1` ("'=' fixes a value: use 'a = 1' (binding)") — medido;
- HIPÓTESES VIAJAM: slot-extra argv para `intg` e para eval simples (build_assume_spec; session.c:953)
  — pattern "a sessão transporta, o adaptador interpreta";
- a LIB é rica: `Assumptions` imutável com `real()/integer()/positive()/nonzero()/even()/odd()/
  periodic()/injective()...` (core/assumptions.hpp) + `refine/full_simplify/best_candidate(e,
  assumptions)` (algebra/simplify.hpp) + `solve(eqs,unk,assumptions,options)` + `limit(e,pt,assumptions,opts)`;
- o que FALTA é face/ponte: predicados-chave (`assume n integer`, `assume x real` — recusa hoje,
  medido: "assume expects 'nome > 0', ..." ); slot só cobre intg+eval (simplify/solve/limit NÃO recebem
  as hipóteses da sessão — prova: `assume x>0; simplify((x^2)^(1/2))` segue mudo); `:ask` não existe;
  resultado tipado `<proven>true/false/unknown>` não existe como face (conditions carregam premissas
  `nonzero(x)` cruas — medido).

**(b) Delta.** (i) predicados como PALAVRA no RHS: `assume n integer|x positive|x real|x nonzero`
mapeando 1:1 para os construtores da lib (win barato declarado); (ii) alargar o SLOT para
SIMPLIFY/SOLVE/LIMIT/EQUIVALENT ports que já aceitam Assumptions na lib — mesma mecânica argv-extra
do intg; (iii) `:ask expr` (ou `assumes(expr)` como expr-op?) devolvendo conjunção relevante
(`:ask sqrt-def-type`) — shape mínimo: listar hipóteses ativas + o que cada port consume;
(iv) CANAL DE VEREDITO: Resultados derivados sob hipótese publicam `<proven>` ∈ {true,false,unknown}
onde a lib TEM prova (`ProofOrigin::UserAssumed` marca exatamente isso — hypothesis declarada NUNCA
é prova, invariant já escrito no header de proof_origin.hpp); **ausência de prova ≠ falsidade**
fica como regra de apresentação pinada; (v) hipóteses NO CONTEXTO, jamais contaminando a AST global
(já verdade por construção — assumptions são params separados, puramente funcionais).

**(c) WL medido (oracle canônico do dono!):** `Simplify[Sqrt[x^2]]` → `Sqrt[x^2]` (inalterado);
`Simplify[Sqrt[x^2], x>0]` → `x`; `Refine[Sqrt[x^2], x>0]` → `x`; `Refine[..., Element[n,Integers]]`
→ inalterado; `Assuming[x>0, Integrate[1/x,x]]` → `Log[x]`. Alvos espelho: com `assume x>0`, a casa
deve chegar em `x` para `(x^2)^(1/2)` — HOJE não chega (medido; faltam regras de rewrite √(x²)→|x|
na lib + slot no simplify). Honestidade registrada: o exemplo canônico depende ALSO do alias `sqrt`
(b9 do audit) e de regra de library — a face sozinha não basta; o pin RED-first nasce daí.

**(d) Custo L total, MAS decomponível: i+ii = S-M (pontes puras, libs prontos); iii = S; iv = M
(consumer de ProofOrigin); v = grátis.** Deps: (iv) conversa com A8/A2 (canal Result Model). Sem
interseção direta com uiA (desigualdades usam `solve(rel,x)` — hipóteses RELACIONAIS podem alimentar
esse fluxo; coordenar shape com uiA antes de merge, NÃO implementar face de desigualdade aqui).

**(e) Riscos.** Alargar slots muda saídas de portas quando hipóteses existirem — só com hipóteses
ativas (default off ⇒ goldens intactos). `assume n integer` + operações que ainda não consome o
predicado devem dizer `<unknown>` NAMING o campo ignorado (nunca fingir uso). Política de strings:
literais `<proven>`/status append-only.

**(f) Testes.** Corpus 400–415: cada predicado × simpl/intg/solve; sqrt-canônico RED (esperado
vermelho até regra de lib lander); `:ask` list; proven≠false pin (caso indeterminado sai unknown,
jamais false); contaminação-zero pin (AST global idêntica com/sem assume).

---

<a id="a8-laudos"></a>
### A8 — Laudos matemáticos estruturados + `:verbosity`

**(a) Estado medido.** O ESQUELETO DO LAUDO JÁ EXISTE como convenção de canais, não como bloco:
- `intg` → `<closed> log(x) + C` + conditions `nonzero(x)` (premissa) — medido;
- `solve` → `<complete> resultados: 1) x=-1 2) x=1` — completude rotulada;
- `dsolve(linear,...)` → `<generic> exp(-x)*(...)` — status de família;
- `numv` → metodo/precisão/arredondamento/erro_acotado (A4);
- gates find_root/optimize → `<converged>`/escopo/avisos (audit §6.3 mede a qualidade: "quando
  nomeadas, são de alta qualidade — levam evidência");
- `verbose on/off/status` CONTROLA a exibição do channel conditions (DESIG-PROVA gate: padrão limpo,
  trilha só com verbose; arbitragem do dono pinada nos corpus 102/109 — INVIOLÁVEL);
- lib supplies structured evidence everywhere: `IntegrationStatus` enum, `FrontierReport`,
  `ProofOrigin` (7 valores append-only), `*_report` APIs (simplify_report, apart_report...).

**(b) Delta.** (i) BLOCO padronizado Method/Verification/Completeness por família (Solve/Integrate/
DSolve/numéricas), montado NO ADAPTADOR a partir dos campos estruturados que já existem (não é
máquina nova de prova — é formatação de metadado existente); (ii) `:verbosity compact|normal|
detailed|proof` SUBSUMINDO verbose: `normal`≡verbose-on-hoje (byte-idêntico), `compact`≡default-off-
hoje, `detailed` acrescenta blocos Method/Verification, `proof` acrescenta origem tipada
(`ProofOrigin` literal via `proof_origin_name`) — mapeamento TAL que os pins 102/109 passam sem
edição (verbose permanece funcionando como atalho binário deprecated-but-stable);
(iii) invariant herdados: laudo NUNCA promote status (ConditionalUnchecked continua visivelmente
pendente — defecto #2 do audit é o exemplo a corrigir via A11, não via laudo mentiroso).

**(c) WL.** Sem equivalente (WL não publica method/verification/laudos ao usuário — vantagem
diferencial da casa, registrar como FEATURE de comunicação própria; GT externo dos sibling-docs já
cobre o lado matemático).

**(d) Custo M-L (arquitetural como o dono classificou) · deps: A11 (taxonomia de recusas alimenta o
bloco Verification negativo); ProofOrigin wiring (c14 do audit, S) é pré-requisito natural.** Bloqueio
de faixas: blocos mudam saídas de solve/intg/dsolve — essas portas têm pins densos; estratégia =
blocos só em verbosity≥detailed (default/normal untouched ⇒ goldens vivos intactos).

**(e) Riscos.** ROM: templates de laudo são rodata [MEDIR-DEPOIS]. Dupla verdade verbosidade×verbose
⇒ matriz de estados pequena e pinada (2×4) em corpus. canon: nunca gerar texto de laudo fora da borda
de diagnóstico (política strings: IDs/literais estáticos atravessam a borda).

**(f) Testes.** Corpus 416–431: matriz verbosity×operação (12 casos mínimos); pin verbose-on ≡
verbosity-normal byte-a-byte; pin ConditionalUnchecked-visível; pin ProofOrigin ausente ≠ Unverified
falso.

---

<a id="a9-pipeline"></a>
### A9 — Pipeline `|>` como AÇÚCAR PURO de composição

**(a) Estado medido.** Nada: `|>` cai em `erro[sintaxe] coluna 6: unexpected character` (medido) —
o léxico do parser do núcleo não tem o token. Precedentes úteis: conectivos lógicos (`&&`/`||`/`!`)
também NÃO existem (fato M6 do doc irmão) — há caminho conhecido de lex-append-after (spec c18/taut
do audit mostra o pattern e seu custo M).

**(b) Delta.** (i) token `|>` append-after no lexer + parsing com PRECEDÊNCIA MÍNIMA e associatividade
à direita: `a |> f` ≡ `f(a)`; `a |> f |> g` ≡ `g(f(a))` (chaining WL-like); placeholders `#1` NÃO
entram nesta rodada (açúcar de composição, não de lambdas — anotar como follow-up); (ii) expansão
acontece NO PARSER, antes do engine — nenhum sm_op novo, nenhuma mutabilidade, guard
`test_universal_expr` permanece válido por construção (a forma-expansão resultante já é gramática
existente); (iii) documentação de precedência em ui/docs/grammar.md com tabela comparativa vs
operadores binários (decisão registrada — ver §5-alt-5).

**(c) WL.** `//.`/`|>` WL: chaining right-associated idêntico ao proposal — shape-alvo fiel.

**(d) Custo S-M · deps: token de lexer (mexe em parser.c — território compartilhado! coordenar janela
de merge com uiA/uiB para não colidir em tests/test_parser.c).** Sem dependência matemática.

**(e) Riscos.** Léxico é coração do parser com goldens densos — append-after estrito + pin de que
nenhuma entrada antiga muda de parse (suite test_parser full). Conflito potencial: `|` isolado já é?
Verificar (não medido — RED inclui `a | b` como caso malformado pinado).

**(f) Testes.** Corpus 440–449: chain duplo/triplo, precedência vs `+`/`==`, malformados (`x|>`,
`|>x`), pin de regressão lexical.

---

<a id="a10-perfis"></a>
### A10 — Perfis student/research/compact + `:config`

**(a) Estado medido.** Config ad-hoc já existe como comandos de sessão: `format`, `width N`,
`height N`, `verbose` (todos medidos/vivos); limites estáticos nomeados (SYM_UI_MAX_VARS etc.) com
recusas SIZE dedicadas ("too many session bindings...use clear"). Nenhum mechanism de perfis/per-site
settings; sessão é VOLÁTIL por design (idempotência medida — nenhum timestamp/estado vazando).

**(b) Delta.** (i) `:config output <fmt>`, `:config precision N|machine`, `:config verbosity
<nível>`, `:config memory soft|hard` (mapeando para limites já nomeados, EXIBINDO valores ativos —
memory settings apenas REPORTAM+limitam orçamento de sesión dentro dos tetos estáticos actuales; NÃO
cria heap novo); (ii) `:profile student|research|compact` = presets compostos (student: verbose
ligado+laudos detalhados+examples sugeridos; research: canonical+laudo completo; compact: tudo
suprimido+listagens enxutas) — preset é só sequência de `:config`s (state único, sem camadas
confusas); (iii) `:config` nu lista setting=valor (superfície introspectiva barata). Persistência
entre processos: FORA (violaria idempotência/medibilidade; dono pode reabrir).

**(c) WL.** Shapes conceptuais (Options/FormatRules), sem oracle.

**(d) Custo M · deps: CONSOME A3 (format names finais), A4 (:precision), A8 (verbosity) — ordem
natural coloca perfis DEPOIS dessas ondas (ver §3, R3+).** Sem interseção com faixas dos irmãos.

**(e) Riscos.** Settings globais × determinismo: scripts pinados rodam com defaults ⇒ inalterados;
perfis que ligam verbose em DEFAULT seria breaking — proibido (defaults atuais congelados por pin).

**(f) Testes.** Corpus 460–469: cada profile × snapshot de 3 saídas; `:config` listing determinístico
(ordem fixa de chaves); setting inválido nomeado.

---

<a id="a11-diagnósticos"></a>
### A11 — Diagnósticos estruturados (P0 do dono)

**(a) Estado medido — base forte, constância fraca (diagnóstico do audit CONFIRMADO ao vivo).**
- BOA: ~71% das malformadas saem `erro[categoria] coluna N: msg` com categorias reais
  (sintaxe/aridade/delimitador/nome-desconhecido/profundidade/tamanho — emit_err em session.c lista 6);
  sugestões Levenshtein acionáveis; CALL-PREFLIGHT já entrega diagnostico do parser antes do motor;
  recusas nomeadas internas são snake_case canônicas com canal qualifier ("nunca silêncio" — guard
  `pin_named_refusal_channel`).
- RUIM (medido nesta missão, probe_areas2): TRÊ confirmados AO VIVO de `recusado: entrada invalida
  para esta operacao` SEM literal — `diff(x,x,x)`, `solve([x*y==1,x+y==3],[x,y])`,
  `intg(x*y,[x,0,1],[y,0,x])`; o audit totalizou ~5 pontos crus; `find_root(cos(x)-x,x,0,2)` →
  `<not-supported>` genérico sem causa; `lim(exp(-x^2),x,infinity)` → `<unknown>` genérico;
  `solve(x^2-4>0,x)` → "operacao nao suportada pelo motor" sem literal (porta de desigualdade —
  COORDENAR shape com uiA para não pinar duas verdades).
- Taxonomia DONO pede 7 categorias DISTINTAS: sintaxe / tipo / argumento-inválido /
  não-implementado / limitação-matemática / limite-computacional / indeterminado. Hoje a casa TEM os
  materiais (FailureKind{NotSupported,InvalidArgument,ResourceLimit} + ABSENT + statuses de motor +
  OAD-103 medindo fail-open do budget-walk como recusa-causa-típica) mas o vocabulário público não
  as separa todas — `not-supported` carrega simultaneamente "não implementado" e "limitação
  matemática"; ResourceLimit vs math-limit nunca chegam distintos à tela.

**(b) Delta.** (i) LITERAIS append-only para os ~5 pontos crus (nomes candidatos do audit já
prontos: `order_arg_not_integer`, `dsolve_arg_count`, `solve_nonlinear_system_out_of_slice`,
`intg_ranges_not_supported_yet`, `relation_not_an_equation`) — S imediato, casa com Sprint-0 do
roadmap; (ii) TAXONOMIA pública de 7 classes mapeada por tabela appendix-only: cada FailureKind ×
status de motor × porta → uma classe (tabela versionada em docs; consumidores novos usam classes,
literais antigos permaneceM válido — append-only); (iii) RECUSA RICA: Reason (literal+frase),
Expression (a sub-expressão culpada quando localizável — coluna já existe para sintaxe), alternativas
sugeridas (ex.: relação no lugar de equação → apontar desigualdade/UIA quando aplicável; operador
familiar → alias); (iv) `:diagnostics` (lista últimos diagnósticos da sessão com classes) +
`:explain_error <id>` (explica a classe em uma linha) — state leve de sessão, determinístico,
zerado por `clear`.

**(c) WL.** WL tem message-names (`Solve::ifun`, `Power::infy` — medido que Messages[] existe) —
shape-alvo de IDs estáveis; nosso equivalente é o literal snake_case canônico já normatizado.

**(d) Custo: S para (i); M para (ii)+(iii); M para (iv) · deps: (ii) precede (iii)/(iv) naturalmente;
(i) é independente e IMEDIATO.** Conflito: itens de recusa das portas de desigualdade pertencem à
onda uiA — OURS pinam só os crus gerais (diff/solve-linear-intg), deixando `relation_not_an_equation`
para acordar com uiA (§2).

**(e) Riscos.** Cada literal novo é CONTRATO PÚBLICO append-only (policy da casa) — escolher nomes
com cuidado red-first; mudança de `entrada invalida...` em portas pinadas exige golden-update
JUSTIFICADO por escrito (regra de merge da casa); ROM: frases de recusa = rodata [MEDIR-DEPOIS].

**(f) Testes.** Corpus 301–319 (faixa RESERVADA para malformadas por categoria nova — §4): um pin
por classe × porta; regression suite completa antes/depois (as 24 amostras do audit §6.3 viram
matriz de classificação mantida verde).

---

<a id="a12-arquitetura"></a>
### A12 — Sintaxe consolidada de sessão madura + separações arquiteturais

**(a) Estado medido — a separação JÁ EXISTE E É CONTRATUAL (surpresa positiva da missão).**
`ui/docs/interface_contract.md` declara: a camada de texto conversa com QUALQUER motor exclusivamente
por TEXTO e handles opacos (`struct sm_engine{invoke(user,op,const char*const*,argc,sm_result*)}`);
nenhum tipo da biblioteca aparece no núcleo; sm_op espelha SOMENTE o catálogo confirmado; os 5 status
de fidelidade e as regras "adaptador mapeia Falha→status SEM interpretar" estão escritos. O core é
C99 malloc-free/stdio-free (cli_extensions.md); adapters já trocaram de motor sem tocar a UI
(existem build-sym/build-intr-adapter/build-adapter). O que FALTA é a FACE humana: sessões maduras
digitáveis não documentadas (help-overview existe, mas não há walkthrough de fluxo real).

**(b) Delta.** (i) `ui/docs/advanced_session.md`: 5–8 sessões completas transcritas (descoberta→
cálculo→inspeção→hipóteses→laudo→pipeline) — cada linha VALIDADA contra a saída real (nunca fictícia;
methodology anti-presunção); (ii) formalizar as TRÊ interfaces futuras consumindo o mesmo motor
(cli-interativo / batch-script / futura embedding-API) citando o contrato sm_engine como espinha;
(iii) checklist "sintaxe consolidada": tabela única comando↔forma-nua↔forma-colon↔expr-op (o guard
test_universal_expr já garante a paridade — o doc vira DERIVADO automático dela).

**(c) WL.** n/a (housekeeping architectural).

**(d) Custo S (docs+pins) · deps: nenhuma; beneficia-se das ondas R1–R4 (escrever POR ÚLTIMO dentro
de cada release ou como living-document por seção).** Zero conflito.

**(e) Riscos.** Doc-deriva (documento mente se comandos mudarem) — mitigation: cada exemplo traz o
comando exato runner de corpus correspondente (doc↔corpus cross-linked).

**(f) Testes.** Runner dedicado valida que TODO trecho digitável dos docs aparece idêntico no corpus
(pins `.in.txt` espelhando os blocos doc).

---

<a id="2-conflitos-com-decisões-vigentes"></a>
## §2 Conflitos com decisões vigentes e harmonizações obrigatórias

| # | Decisão vigente (fonte) | O que a proposta das 12 áreas toca | Harmonização OBSERVADA nesta spec |
|---|---|---|---|
| K1 | **Arbitragem verbose pinada corpus 102/109** ("verbose altera apenas verbosidade; padrão limpo" — owner) | A8 quer `:verbosity` em 4 níveis | verbose PERMANECE como atalho binário estável; `:verbosity normal`≡`verbose on` byte-a-byte; nenhum golden de verbose muda (A8-b-ii) |
| K2 | **OAD-102/audit_ode_cycle: singulares só re-provadadas; OAD-103: budget fail-open vira recusa-causa** | A11 cria taxonomia de recusas | classes novas NÃO reinterpretam refusals existentes: `not-supported` split happens only em portas novas/atocadas; OAD-103-class (`compute_budget_exceeded`) nasce como literal NOVO, jamais rebatizando `<not-supported>` velho |
| K3 | **Hipóteses existem COMO LIB** (Assumptions/refine/positive/nonzero... puramente funcionais) e parcialmente COMO FACE (assume→intg/eval) | A7 lasca ":ask + proven + predicados" | tratado como bridge de transporte (argv-slot pattern já probado), NÃO como máquina nova; UserAssumed jamais promove a prova (invariant do header proof_origin.hpp respeitado) |
| K4 | **ProofOrigin append-only + default Unverified; "ausência de prova alegada como ausência"** (core/proof_origin.hpp) | A8/A7 querem `<proven>` visível | `<proven>unknown` ≡ Unverified publicado honestamente; provedores novos ACRESCENTAM enum, nunca renumeram |
| K5 | **Política de strings: lib sem strings espalhadas; literais canônicos numa borda única de diagnóstico** (politica_strings.md) | A1/A8/A11 acrescentam MUITO texto público | todo texto novo vive nas bordas declaradas (session.c/adaptador/renderers/format.hpp); internos só IDs; literals ASCII snake_case estáveis; help/laudo = data tables |
| K6 | **"Tudo é expressão" + guard universal test_universal_expr (verde 131/0)** | A5(replay)/A9(\|>)/A6(f(x)=expr) introduzem formas que NÃO são expressões puras | replay/declarações/`:cmd`s vivem na camada de SESSÃO (dispatch), nunca engolem expressões; `|>` expande para expressões existentes; guard continua cobrindo TODAS as novas ops-de-cálculo |
| K7 | **interface_contract.md: sm_op espelha SOMENTE o catálogo confirmado; regras de fidelidade invioláveis** | A2(:inspect) quer porta nova de engine | amendment APPEND-ONLY com RED + revisão coordenada; nenhuma porta existente muda de contrato |
| K8 | **Idempotência/determinismo medido (duas execuções idênticas); goldens byte-a-byte; push só com autorização** | A4(:precision)/A10(perfis) criam estado de sessão mutável | defaults congelados; settings afetam só chamadas POSTERIORES na MESMA sessão; scripts pinados auto-contidos; nenhum timestamp/seed novo em lugar nenhum |
| K9 | **ROM embed: peso só após link (ROM-04/[MEDIR-DEPOIS]; size_ledger.md)** | A1/A8/A11 acrescentam rodata substancial | cada onda fecha com delta de ledger Medido, não estimado; features cujo valor não paga ROM ficam opt-in por perfil (A10) |
| K10 | **Faixas de corpus disjuntas por agente (regra de merge da casa); uiB já usou 241–253; irmãos 209–280** | Todas as áreas pinam corpus | §4 reserva 301–499 organizado por área; NENHUM pin fora dessa faixa nesta spec |
| K11 | **Precedência/lex: lex append-after é o único caminho permitido (M6/fato léxico)** | A9 (\|>) e possível A4 (N[ ]) | tokens append-after no fim da tabela; tabelas de precedência versionada; regressão lexical completa obrigatória |
| K12 | **Session cmds casam por prefixo+fronteira de palavra; reserved_name protege catálogo** | Novos comandos de sessão (A1–A12) | cada nome novo entra em session_cmds[] + tabela commands[] de UMA vez (guard lê a tabela real — accessor sm_command_* já existe para isso) |

---

<a id="3-plano-de-ondas"></a>
## §3 Plano de ondas sequenciais pós-uiA/uiB (critérios de done por onda)

Alinhado com `repl_roadmap.md` (sprints 0–5 aprovados): as ondas R abaixo SÃO os sprints 0–3
refinados + filas P2, na ordem de priorização do dono (P0→P2). Execução sequencial (uma frente por
território; merges coordenados). uiA/uiB continuam PARALELOS antes disto — nada aqui toca as faixas
deles (§2-K10).

| Onda | Conteúdo (áreas) | Roadmap ref | Critério de DONE (mensurável) |
|---|---|---|---|
| **R0 — Fundamentos de confiança (P0)** | A11(i) literais p/ 5 recusas cruas + A11(ii) tabela-taxonomia 7 classes; defectos #1/#2 do audit (n_integrate borda π; iterated-dependency diagnosticado) | Sprint 0 | Zero `entrada invalida` cru na amostra de 24 malformadas do audit (re-executada); corpus 301–319 verde; guard universal verde; ledger ROM medido |
| **R1 — Descoberta+inspeção+formas (P1)** | A1 (:help tópico/:examples) + A2 fase-1 (:inspect sobre canais existentes) + A3 (aliases+latex) + A4 (:precision+N-decision) + A12 docs-iniciais | Sprints 1–2 (costuras de UI; cálculo-multivariável/matricial seguem no roadmap pelos irmãos) | `:help <cada-op>` responde p/ TODAS as ops da tabela; `:inspect` sobre 5 tipos de resultado; 5 formatos nomeados aceitas; dígitos numv integrados da face uiA; corpus 320–359 verde |
| **R2 — Result Model (P1 arquitetural)** | A7 pontes (predicados+slots+pinch `:ask`) + A8 blocos laudo em verbosity≥detailed + ProofOrigin wiring (c14) + A2 fase-2 (porta INSPECT se aprovada) | Arquiteturais do dono | Matriz verbosity×op pinada (K1 verde); sqrt-canônico WL-parity GREEN ou recusado-nomeado honesto (nunca mudo); `<proven>` nunca promotes; corpus 400–431 verde |
| **R3 — Ergonomia de sessão (P2)** | A5 (hist smart+___+replay) + A9 (\|> lex) + A10 (:config/perfis consomem R1/R2) | fila P2 | replay re-avalia no contexto atual pinado; chaining \|> green com regressão lexical full; perfis = presets reproduzíveis; corpus 380–399,440–469 verdes |
| **R4 — Declarações maduras (P2, pós-decisão dono)** | A6 (f(x)=expr + :functions/:unset/:reset) | fila P2 | dupla grafia decidida e pinada; lambda/apply consumo da lib verde; dsolve/map/apply intactos; corpus 390–399 verde |
| **R5 — Consolidação** | A12 finale (sessões maduras cross-linked) + sweep de docs (grammar/help regenerados das tabelas reais) | — | Todo trecho digitável do doc roda no corpus runner com saída idêntica; tamanho de superfície documentado fecha o ciclo |

Regra transversal de done (herdada do roadmap, aplicada a TODA onda): as 10 critérios obrigatórios
(biblioteca pública + forma-expressão + guard + goldens + erros + exatidão + domínio + literais +
memória + determinismo) valem por operação nova; além deles, cada onda fecha com `ctest` completo da
casa + re-execução das sondas desta spec provando que nada anterior regrediu.

---

<a id="4-planos-de-teste-corpus"></a>
## §4 Planos de teste REPL — faixas de corpus por área

Faixas RESERVADAS por esta spec (disjuntas dos irmãos: 143–149 pinados, 209–280 uiA/família,
241–253 uiB já usados na branch): **livre a partir de 301**.

| Faixa | Área | Conteúdo-pin |
|---|---|---|
| 301–319 | A11 (P0) | Um pin POR CLASSE da taxonomia × porta: sintaxe/args/tipo/não-impl/mat-limit/compute-limit/indeterminado; malformadas pinadas por categoria (as 5 crus viram named; `diff(x,x,x)`, `solve([...],[..])` não-linear, `intg` ranges, argc dsolve, relation-em-eq) |
| 320–329 | A1 | `:help` por família/op; desconhecido+sugestão; `:examples`; golden help-nu intacto |
| 330–339 | A12 | Trechos digitáveis dos docs espelhados in→out |
| 340–349 | A2 | inspect/tree/explain por tipo (polinômio/racional/transcendente/aproximado/recusado) + pin "expressão continua expressão" |
| 350–359 | A3 | 5 formatos × representatividade + recusa nomeando ALL aliases |
| 360–367 | A4 | numv dígitos (face uiA), :precision, alias N (se aprovado), pin "aproximado≠exato" |
| 380–389 | A5 | \_ \_\_ \_\_\_ shift/reset; replay presentes/removidos/morto; search/delete |
| 390–399 | A6 | declare/apply/arity/unset/reset + não-sequestro de dsolve/map/apply |
| 400–415 | A7 | predicados × ports; sqrt-canônico RED; :ask; proven-unknown≠false; zero-contaminação |
| 416–431 | A8 | matriz verbosity×op; verbose-on≡normal bytes; laudo nunca-promove |
| 440–449 | A9 | chains, precedência, malformados lex, regressão lexical |
| 460–469 | A10 | profiles snapshots; :config listing; defaults congelados |

Convenções: cada caso com `.in.txt` + `.expect.txt` (golden) e, onde houver oracle externo, `.gt.wl`
(WL aquecido) — a WL medida nesta missão (N/50dígitos, Precision, Simplify/Refine/Assuming com x>0,
Resolve-shape) alimenta os GTs das faixas 360+/400+.

---

<a id="5-discordo-e-alternativas"></a>
## §5 Onde discordo / alternativas argumentadas

1. **`N[pi]` (A4) — discordo parcialmente do "aceitar ambas".** Motivos: (i) `N` de um caractere
   colide com o espaço de nombres de binds/símbolos simples da sessão e enfraquece a política de
   catálogo FECHADO; (ii) a WL própria trata `N` como built-in protegido — copiar a forma copia o
   problema de namespace; (iii) `numv` já é canônico, documentado e Carrega laudo superior ao da WL
   (método+erro_acotado). Proposta: manter `numv` como forma oficial, adicionar alias LONGO
   `numeric(pi,50)` via padrão [LN-ALIAS], e tratar `N[...]` como recusa NOMEADA orientativa
   ("use numv(pi,50)") — guidance medível, zero colisões. Se o dono insistir em `N[...]`, o custo
   adicional é S (token append-after) mas exige a regra de namespace antes.

2. **`:precision` global muda comportamento futuro (A4) — risco de flake silencioso.** Discordo da
   forma "setting que silently altera numv subsequente". Alternativa: `:precision` seta o setting mas
   IMPRIME confirmação + cada saída numv continua rotulando `precisao:solicitada=N(fonte:session|
   explicita)` — a procedência vira dado visível, preservando auditoria e goldensauto-contidos.

3. **`:format standard` (A3) — nome ambíguo.** A casa já tem `canonical`(fn-style), `linear`, `2d`,
   `pretty`. Mapear `standard`→`pretty` como default cria dois nomes pro mesmo formato. Proposta:
   `standard` como alias EXPLÍCITO de `linear` (o formato "estándar determinístico" re-parseável),
   `pretty` permanece o bonito default — decisão final do dono, mas o mapeamento deve ser um-para-um,
   jamais muitos-para-um silencioso.

4. **`f(x)=expr` (A6) — a segunda grafia de atribuição é o maior risco de confusão da spec inteira.**
   `=` já vincula, `==` equivalence, `function(v)` declara. Alternativa mínima que evita gramática
   nova: `f = function(x, x^2)` (lista literal existente como tupla-de-classe) — zero token novo,
   zero ambigüidade com binding/equivalência. A grafia `f(x)=expr` é mais bonita mas DISAMBIGUA só
   por forma (parêntese no LHS) e cria expectativa deVLScope/closures que a casa ainda não tem.
   Recomendo a alternativa mínima para R4 e `f(x)=expr` só se o dono preferir UX sobre mínima-change;
   NUNCA ambas simultaneamente (dupla verdade).

5. **`|>` precedência (A9).** Precisa estar ACIMA de qualquer debate: `|>` deve ter a MENOR
   precedência e associatividade à DIREITA (WL-consistente: `a|>f|>g ≡ g(f(a))`); qualquer outra
   escolha (ex.: mesma faixa que `+`) tornaria `x+1|>f` ambíguo e quebraria a leitura incremental.
   Placeholders `#1..#n` ficam FORA (açúcar de composição ≠Sugar de lambdas) — anotar como extensão
   futura cara se needed.

6. **Priorização interna: A2+A8+ProofOrigin formam UM bloco (Result Model), não dois P1s paralelos.**
   O dono lista inspeção e laudos em P1 separados, mas ambos modificam o MESMO contrato
   (`sm_result`/canais de apresentação) — fazer A8 primeiro (estrutura de laudo) e A2 depois
   (inspect consome a mesma estrutura) evita dois amends coordenados no contract doc. Proposta
   registrada; a ordem final é do dono.

7. **`:ask` (A7) — discordo de virar COMANDO separado.** Comandos de sessão são surface fechada e
   `assume` nu já lista hipóteses ativas; `:ask expr` pediria inferência ("o que a sessão sabe sobre
   X?") — máquina nova. Alternativa: `assume` sem argumento (já existe, medido) + `:help assume`
   mostrando o que cada port consome (A1 resolve!). Custo S vs M-L, mismo valor prático.

---

<a id="6-artefatos-de-medição"></a>
## §6 Artefatos de medição

Tudo em `evidence/spec_read/`: `probe_areas.txt` (cobertura 12 áreas — round 1), `probe_areas2.txt`
(canonical/format/decls/recusas-crucas/verbose-trails), `probe_areas3.txt` (decl f(x)),
`probe_areas4.txt` (assume×intg, numv laudo, relações, nomes inexistentes), `wl_probe.wl` +
`wl_probe2.wl` (WL aquecido: N/Precision/Simplify/Refine/Assuming/TeXForm/Messages). Execução via
`ui/build-adapter/smu_adapter.exe --script` nesta HEAD. Nenhum arquivo fora de `docs/design/` e
`evidence/spec_read/` foi alterado; nenhum push executado; zero edição de código/testes/docs existentes.

*Gerado pela missão "SPEC DE EVOLUÇÃO DEFINITIVA DO REPL"; consumo previsto: dono (arbitera os 7
pontos de §5) e fila de implementação (§3).*