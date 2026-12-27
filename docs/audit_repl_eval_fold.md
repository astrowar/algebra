# Auditoria REPL — avaliação de linha avulsa / expoente negativo / bindings (dez/2026)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: G2/G3 seguem abertos (L-G2G3); G1/G5 são pinados por decisão.

Data: 19/dez/2026 · Base: `9b1fecb` · Alvo: `ui/build-adapter/smu_adapter.exe`
(doc única desta rodada; segue `docs/audit_repl_bateria.md`, que cobriu E1–E5).
Escopo final: F1 fold de constantes, F2 expoentes negativos, F3 decisão de `==`,
F4 bindings × designadores + identidades de `solve`.

## Contexto e método

Sonda dirigida a `smu_adapter.exe` (stdin, uma sessão por lote): aritmética básica,
menos unário/expoentes negativos, identidades simbólicas, funções elementares,
comparações, bindings de sessão, `diff`/`intg`/`lim`/`solve`/`det`. Critério: o
resultado publicado deve ser matematicamente correto; forma não avaliada é aceitável
somente quando pinada como caracterização ou quando a casa trata o caso como
ausência honesta (recusa nomeada / forma crua preservada).

## Achados corrigidos

### F1 — Linha avulsa / `eval(...)` não dobrava constantes (ALTO)

Reprodução (pré-correção):

```
> 1+1[exato] 1 + 1
> 2*3[exato] 2 * 3
> 2^10[exato] 2^10
> 1/2+1/3[exato] 1 * 2^(-1) + 1 * 3^(-1)
> eval(2+3)[exato] 2 + 3
```

**Causa raiz:** `op_eval` (`ui/adapter/symmath_adapter.cpp`) fazia parse via
`text_to_expr` + redução de desigualdade e imprimia a AST crua — nunca dobrava.
Comandos explícitos (`simplify(1+1)`, `expand(1+1)`) funcionavam porque chamam a
lib; a linha avulsa não tinha esse passo. Doze pins de corpus fixavam o defeito
(`1+1` → `1 + 1`, `eval(2+3)` → `2 + 3`, `3*3`, `7*6`, `1+lim(sin(x)/x,x,0)` …).

**Correção:** `fold_numeric_subtrees()` aplicado em `op_eval` após a redução de
desigualdades — dobra recursivamente (bottom-up) **só subárvores puramente
numéricas** (folhas `Rational`/`Numeric`/`Constant` sob `Add`/`Mul`/`Pow`/`Complex`,
sem `Symbol` e sem `Fn`) via `full_simplify`, o mesmo portão de
`fold_if_pure_numeric` (precedente `dot`). Pós-correção:

```
> 1+1[exato] 2        > 2^10[exato] 1024     > (1+1)*x[exato] 2 * x
> 1/2+1/3[exato] 5/6  > sin(1+1)[exato] sin(2)
```

Guardas: `Mul(-1, folha)` e `Pow(·, -1)` não dobram — são a forma de sinal que o
formatador imprime como `- u` / `u^(-1)`; dobrar gerava `+ -1` e `1/2` em goldens
(88, 305). Formas simbólicas (`x+1`, `sin(1)`, `pi+1`, relações) ficam byte-a-byte.

**Limite deliberado:** `x+1+1` continua `x + 1 + 1` — soma mista não é subárvore
fechada; combinar só os termos numéricos de um `Add` fica para uma rodada futura.

**Pins regenerados** (12, via `corpus_runner --record`, diffs revisados um a um; mais o pin 85 na Fase 0 do refactor, quando o fold foi estendido a `op_eval_at`):
`03_eval_estrutura`, `52_linhas_em_branco`, `54_binding_slot_menor`,
`83_lim_aninhado_expr`, `90_numera_island_aninhada`, `144_borda_tokens_orfaos`,
`148_borda_unicode_descarte`, `149_borda_quit_colon_form`,
`250_aninhamento_livre`, `254_alias_sqrt_definicional`,
`380_ultima_linha_sem_newline`, `381_ultima_linha_valida_sem_newline`.
Todos os diffs são folds corretos (`sqrt(2)-2^(1/2)` → `0`,
`det(...)+0` → `-2`, `7*6` → `42` e `_ + 1` → `43`).

### F2 — Expoente negativo / menos unário nunca canonicalizava (MÉDIO)

Reprodução (pré-correção):

```
> 2^-2[exato] 2^(-1 * 2)          > simplify(3^-1)[exato] 3^(-1 * 1)
> -(2+3)[exato] -(2 + 3)          > -2^2[exato] -2^2
```

**Causa raiz:** `operator-` da lib (`src/core/expression.cpp:456`) sempre constrói
`mul({number(-1), a})`. O expoente `-2` chegava como `Mul(-1, 2)`: imprimia
`2^(-1 * 2)` e `2^-2` nunca dobrava — nem via `simplify`, porque a conversão é
compartilhada. Corrigir na lib era inviável sem churn massivo: goldens de `diff`
dependem da forma `Mul(-1, ·)` (`sin(x) * -1 * sin(x)`).

**Correção** (só na borda, `ui/adapter/symmath_adapter.cpp`):

- Conversão `SYM_N_POW`: `Mul(-1, racional)` no expoente vira racional negativo.
  Só aqui — fora do expoente, `Mul(-1, ·)` é a forma de sinal que o formatador
  imprime como subtração (`x - 2`); racional negado direto imprimiria `x + -2`.
- Fold: `Mul(-1, composto)` dobra **fora de `Add`** (`-(2+3)` → `-5`,
  `-(2*3)` → `-6`, `-2^2` → `-4`); dentro de `Add` o guard `in_add` preserva
  `x - (2 + 3)` e `x - 2`.

Pós-correção: `2^-2` → `1/4`, `simplify(3^-1)` → `1/3`, `2^-1` → `2^(-1)`
(guard `Pow(·,-1)` — forma de inverso preservada, como antes).

### F3 — `==` / `eq()` decidia `falso` sem prova (ALTO)

Reprodução (pré-correção):

```
> x*x==0[exato] <decidido> falso     > x==0[exato] <decidido> falso
> eq(x*x,0)[exato] <decidido> falso  > eq(D(y,x),0)[exato] <decidido> falso
```

O `solve` em si estava correto (`solve(x*x==0,x)` → `<complete> x=0`); o defeito
era a decisão de igualdade. **Causa raiz:** `op_equivalent` mapeava todo `false`
de `equivalent()` para `<decidido> falso`, mas o contrato da lib
(`include/symmath/core/equivalence.hpp`) é `false` = *não provado* — ausência de
prova nunca é palpite. Publicar `falso` para `x*x==0` afirmava `x*x != 0` para
todo `x`: errado.

**Correção** (`op_equivalent`): `verdadeiro` só sob prova de `equivalent`; `falso`
só quando `simplify(expand(l - r))` canonicaliza para racional **não nulo**
(`1==2`); caso contrário preserva a equação não decidida (`x * x==0`,
`sin(x)==cos(x)`), como as desigualdades. Único pin afetado: 196
(`eq(D(y,x),0)` → `derivative(y,list(1))==0`, forma canônica já usada pelo
`expand(D(y,x))` no mesmo caso).

## F4 — binding de sessão destruía designadores (ALTO)

Reprodução (pré-correção, sessão com `x=0`):

```
> solve(x*x==0,x)recusado: entrada invalida para esta operacao   (sem qualificador)
> diff(x^2,x)[exato] 0            > intg(x,x)[exato] <closed> 0 + C
> lim(x^2,x,0)recusado: <unknown>  > series(exp(x),x,0,3)[exato] 1
> grad(x^2+y^2,[x,y])recusado: <vars_not_symbols>
> analyze_rational(1/x,x)recusado: <not_a_rational_ratio>
```

Causa: `expand_bindings` (`ui/src/session.c`) expandia a linha inteira antes do
dispatch, substituindo o binding também na posição **designadora**
(`solve(eq,x)`, `diff(f,x)`, `D(f,x)`, `substitute(f,x,v)`), que denota a
variável, não um valor — `solve((0)*(0)==0,(0))`. Sem binding, os mesmos comandos
funcionavam; `clear` restaurava o comportamento — sinal clássico de expansão
prematura, não de defeito no motor.

**Correção**: em `expand_walk`, chamadas da tabela designadora (2º argumento:
`diff`/`intg`/`lim`/`series`/`taylor`/`roots`/`find_root`/`n_sum`/
`n_product`/`n_integrate`/`optimize`/`substitute`/`analyze_rational`/`grad`/
`jac`/`hess`/`divergence`/`curl`/`scalar_curl`/`classify_critical_point`/
`parity`/`classify_continuity_at`/`D`/`dsolve` (só na forma de 2 args);
último: `solve`) copiam o designador verbatim e **sombreiam** seus nomes nos
demais argumentos — ocorrências da variável ali são locais, não bindings
(`diff(x^2,x)` com `x=3` → `2 * x`). Declarações de função (`kind 1`) ficam
isentas do sombreamento (DECL-FIRST `y(x)` → `y` preservado). Sem mudança de
golden: o corpus não cobria binding + designador.

PÓS-CORREÇÃO (F4) — evidência:

```
# x=0
> solve(x*x==0,x)[exato] <complete> x=0     > solve(x==1,x)[exato] <complete> sem solucoes (conjunto vazio provado)
> diff(x^2,x)[exato] 2 * x                  > intg(x,x)[exato] <closed> 1/2 * x^2 + C
> series(exp(x),x,0,3)[exato] 1 + x + 1/2 * x^2
> x+1[exato] 1                              (binding de valor intacto fora de designadores)
# x=3
> diff(x^2,x)[exato] 2 * x                  > substitute(x+1,x,5)[exato] 6
> grad(x^2+y^2,[x,y])[exato] list(2 * x,2 * y)
> analyze_rational(1/x,x)[exato] list(list(pole,0,1,+infinity,-infinity),list(horizontal_asymptote,0))
> y = function(x) / dsolve(D(y(x),x)+1==0,y)[exato] <direct> -x + C1   (DECL-FIRST preservado)
```

Semântica: o designador escopa a variável; o resultado sai simbólico
(`diff` → `2 * x`, não `6` com `x=3`) — o binding de valor continua valendo
fora de designadores (`x+1` → `4`). Em `solve(x==1,x)` com `x=0`, a equação
vira constante contraditória `0==1`: o `sem solucoes` provado é a leitura
consistente do modelo de expansão de valores.

**Verificação intermediária:** a primeira versão do sombreamento quebrou 4 pins
(191/194/197/198) — sombrear `y` em `dsolve(D(y(x),x),y)` impedia a
normalização DECL-FIRST `y(x)` → `y`. A isenção de `kind 1` do sombreamento
restaurou os 4 sem tocar nos goldens.

**Gap de cobertura:** fechado na Fase 1 do refactor (`docs/archive/refactor_repl_plan.md`):
pins 382–385 do corpus fixam os casos acima e `guard_designators_match_expected`
em `test_universal_expr` trava a tabela designadora nos dois sentidos.

**Correção correlata** (fecha G4): `solve(x==x,x)`, `solve(1==1,x)` →
`<unknown>`. Em `op_solve`, equação única com `equivalent(l, r)` sob prova
publica `<complete> x: qualquer valor` (identidade = todos os valores).

## Verificação

- `ctest` em `ui/build-adapter`: **329/329** (após F1, F2, F3 e F4; F2 e F4 não
  exigiram mudança de golden; F3 alterou 1 pin; F4 quebrou 4 pins
  intermediariamente — 191/194/197/198 — e os restaurou sem tocar nos goldens).
- Arquivos alterados: `ui/adapter/symmath_adapter.cpp`, `ui/src/session.c`
  + 13 `.expect.txt` do corpus (14º pin, 85, na Fase 0 do refactor —
  `op_eval_at` ganhou o mesmo fold de `op_eval`, restaurando comando ≡ expressão).
  Na mesma fase, 3 expectativas de `test_universal_expr` que pinavam a política
  pré-F1 foram atualizadas (`add(1,1)`→`2`, `add(-2,2)`→`0`, `add(1,1/8)`→`9/8`).

## Achados NÃO corrigidos (lacunas conhecidas)

| # | Caso | Comportamento | Natureza |
|---|------|---------------|----------|
| G1 | `abs(-3)`, `sin(pi/2)`, `cos(0)` (linha avulsa), `sqrt(4)`, `i*i`, `i^2` | forma crua | **Pinado por design**: corpus 121 fixa `eval(i*i)` → `i * i` e `numv` recusa; corpus 254 fixa `sqrt(2)` como alias definicional; `i` é símbolo na casa. `simplify` fecha `cos(0)`/`exp(0)`/`log(e)` mas não `abs(-3)`/`sin(pi/2)`/`sqrt(4)` |
| G5 | `solve(x^3==8, x)` | `x=-1+mul(-1,pow(3,1/2))i` | **Corrigido** no formatador da lib (`dump_complex_node`): im com fator `-1` explícito e resto provadamente positivo colapsa para `-pow(3,1/2)i` (D28 intacto para símbolos). Pin 80 regenerado; teste em `core_format_test` |
| G6 | `x+1+1` | `x + 1 + 1` | Limite deliberado do fold F1 (só subárvores fechadas) |

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L (L-G2G3).
