# Falhas de design — registro

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: D1/D2/D3/D7 seguem abertos (L-LIMITS/L-TRANSC); **D5 (porta de IC em `dsolve`) fechou em `ff120989` (26/dez)** — texto abaixo é histórico.

Data: 19/dez/2026 · Escopo: REPL (`ui/`) e borda do adaptador, com
referências à lib quando a causa mora nela. Distinção desta casa:
**falha de design** ≠ bug de resultado errado e ≠ lacuna de capacidade.
Uma falha de design é uma escolha estrutural que faz um workflow legítimo
falhar ou contornar, mesmo com comportamento honesto (recusa nomeada, nunca
palpite). Bugs de resultado foram corrigidos (F1–F4, W1, W5, G5); lacunas
de capacidade (sistemas não-lineares, `find_root` trigonométrico,
digitação de `erf`) são features pendentes — não constam aqui.

---

## D1 — Motor de limites mono-variável

**Severidade:** ALTO · **Status:** aberto (feature de lib)

Detalhe completo em `docs/design_falha_limites_mono_variavel.md`.
`CanonPoly` tem coeficientes `Rational`; `eval_at` rejeita qualquer
símbolo que não seja a variável do limite. Consequência: derivada pela
definição (`lim(((x+h)²−x²)/h, h, 0)`) e limites em ±∞ são inalcançáveis.
Generalizar para coeficientes simbólicos é redesenho do motor.

## D2 — Sem constructo de iteração

**Severidade:** MÉDIO · **Status:** aberto (feature de sessão)

Algoritmos iterativos (descida do gradiente, Newton manual, Euler) são
desenrolados à mão com bindings (`x1`, `y1`, …) — ver workflow 391. E
`optimize` só é univariada (`not-supported` em 2 variáveis). Um laço
mínimo ou um comando `gd`/`iterate` é a maior lacuna de usabilidade para
workflows de engenharia; é decisão de sessão (escopo, terminação,
bindings por iteração), não de motor.

## D3 — Expansão de bindings textual (e teto de 8)

**Severidade:** MÉDIO · **Status:** parcialmente mitigado (lib): `rational_tree_value`
colapsa `Pow(Pow(a,b),c)` e `fold_product` combina potências de mesma base,
de modo que `norm`/`project_onto` de vetores normalizados dobram sem
estourar `text_capacity`. Restam: expansão textual de bindings (W7) e o
teto de 8.

Bindings expandem como **texto** e a linha expandida é reparseada. Dois
efeitos medidos nos workflows encadeados:

- **Profundidade**: `simplify(H−g·T²/8)` com `H`/`T` expandindo para
  `vx`/`vy`/`v0`/`g` dá `nesting too deep` (W7). A expansão não simplifica
  antes de reparsear.
- **Teto de 8** (`SYM_UI_MAX_VARS`): o projétil com `c`/`s` separados
  estourava (`too many session bindings`) (W6).

A correção estrutural é expansão em AST com escopo lexical — o sombreamento
de designadores (Fase 2/refino `exp_scope.parent`) já é lexical; a expansão
de valores ainda é textual. O teto de 8 é uma escolha de buffer fixo
(`sm_session.vars[]`), não um invariante matemático.

## D4 — Registro de declarações process-global

**Severidade:** MÉDIO · **Status:** decisão documentada (Fase 5), dívida aberta

`y = function(x)` vive em globais do adaptador (`g_declared_*`), não em
`sm_session` — enquanto bindings de valor são por sessão. Duas sessões no
mesmo processo compartilham declarações silenciosamente. Manter foi decisão
da Fase 5 (mover exigiria heap em `engine_init` + `destroy` que nenhum host
chama); o escopo correto é a sessão. Registro e evidência em
`docs/adapter_estado_global.md`.

## D5 — `dsolve` sem porta de condições iniciais

**Severidade:** MÉDIO · **Status:** **fechado em 2026-12-26 (`ff120989`)** —
`dsolve` aceita condições iniciais e fixa as constantes (corpus 472
`dsolve_ivp`); descrição abaixo é histórica.

`dsolve` devolve a família com `C1`/`C2` soltos; a condição inicial é
fixada à mão pelo usuário via `substitute`/`numv` (workflows 394/395).
Para problemas de engenharia, a IC é metade do problema. Uma porta
`dsolve(eq, y, x, y(0)=a, y'(0)=b)` (ou `at` sobre a família) fecharia o
workflow sem sair do REPL.

## D6 — Literais decimais limitados a `long`

**Severidade:** BAIXO · **Status:** decisão registrada (SHC-174/DEC-49-Q3)

`number_from_text` acumula dígitos em `long` (32 bits nesta build): π com
9 casas decimais (`3.141592653`) recusa `integer_fora_do_alcance`, embora
o valor caiba em `long long`. A decisão do dono ("sem big decimal nesta
camada") é honesta, mas fricciona workflows numéricos que querem digitar
constantes. Migrar o acúmulo para `long long` é um patch de uma linha —
restava só a decisão de teto (2³¹−1 vs 2⁶³−1).

## D7 — Digitação de transcendentes só para π/e brutos

**Severidade:** MÉDIO · **Status:** adiado por decisão (transcendent.hpp)

`numv` digita apenas π/e isolados. `numv(cos(pi/4))`, `numv(erf(1))`,
`numv(2*pi*sqrt(5)/7)` e compostos (`pi*pi`) recusam
`transcendent_not_digitized` / `non_integer_exponent`. É a maior fricção
numérica dos workflows (W4/W8): o contorno é sempre a forma racional.
O adiamento é documentado na própria header da lib ("compor exigiria
reabrir a borda numeric_from_expression"), mas a fricção é real e crescente.

## D8 — Dualidade CMD × expressão

**Severidade:** BAIXO · **Status:** deliberada (Fase 4), dívida de ergonomia

Dois paths de dispatch com semânticas diferentes: `run_call` quebra
argumentos como texto; `eval_expression_op` parseia AST. Sintoma visível:
`diff(cos(2*t),t,2)+4*cos(2*t)` avulso dá `trailing input after call` —
precisa de `eval(...)` ou de envolver o comando. Os metadados foram
unificados na Fase 4 (tabela designadora única com aridade), mas a
dualidade de paths permanece por design.
