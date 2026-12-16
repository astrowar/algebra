# FactorTerms — Referência verificada

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Exemplos executados via `.wls`; saídas observadas literalmente no kernel.

## O que faz

`FactorTerms[expr]` extrai para fora do polinômio apenas o seu **conteúdo numérico**: o máximo divisor comum dos coeficientes (racional positivo por padrão) — nada mais. Ele NÃO extrai fatores simbólicos/simbolicamente comuns: `FactorTerms[x^2 y + x y^2]` retorna a entrada intacta, mesmo que `x y` seja claramente factor comum. É exatamente a operação "coloca o gcd numérico para fora" usada como pré-processamento de fatoração; sua irmã estruturada é `FactorTermsList`, que devolve o par `{conteúdo, resto}` em vez de já reaninhar. O conteúdo pode ser racional (observe `(3*(3x+2x^2))/5` para coeficientes 6/5 e 9/5), negativo-sentinela (para líder negativo, o sinal fica NO conteúdo: `-3*(3x+2x^2)`), ou até uma constante transcendental (`Pi*(1+2x)`). Sob `Modulus`, o conceito de conteúdo muda completamente — e os resultados ficam curiosos (ver armadilhas).

## Sintaxe e tipos de argumentos

- `FactorTerms[poly]` — aceita qualquer expressão polinomial em um ou mais símbolos; expressões não-polinomiais simplemente passam por normalization (`6*x` → `6*x`).
- `FactorTerms[poly, opts]` — opções diretas. Formas testadas sem erro: `Modulus -> n`. Zero argumentos → `FactorTerms::argt` ("called with 0 arguments; 1 or 2 arguments are expected") e a chamada retorna desavaliada `FactorTerms[]`.
- Constantes algébricas IRRACIONAIS NÃO são tratadas como conteúdo: `FactorTerms[Sqrt[2] x + Sqrt[2]]` → `Sqrt[2] + Sqrt[2]*x` (inalterado! o `Sqrt[2]` comum não sai — comportamento confirmado por teste).

## Opcoes

`Options[FactorTerms]` → `{Modulus -> 0, Trig -> False}` (diferente de `Factor`: NÃO tem `Extension` nem `GaussianIntegers`). Testes de valores:

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| `Modulus` | `0` | Calcula o conteúdo modulo n | Com `Modulus->5`, `FactorTerms[6x^2+9x]` → `4*x + x^2` (coeficientes reduzidos; conteúdo 3≡3 mas… na prática o resultado sai PRIMITIVO, sem fator extraído). Caso extremo observado: `FactorTerms[5x+10, Modulus->5]` → `0` — todos os coeficientes viram 0 mod 5 e o "polinômio" colapsa! Análogo em `FactorTermsList[5x+10, Modulus->5]` → `{1, 0}`. Ou seja: modulo, o conceito de conteúdo degenera; use com cautela. `Modulus->7` mantém comportamento normal: `2*(x + 3 x^2)` (conteúdo 2 = gcd(6,9) mod 7). |
| `Trig` | `False` | Reescreve trig antes de extrair conteúdo | Existe na tabela de opções; neste lote não foi exercitado com valor True sobre expressão trigonométrica — documentado como existente mas não verificado (transparência). |

Não há opção oculta além dessas duas (não testamos nomes aleatórios aqui, diferentemente de `Expand`, onde `Foo->1` produziu `::optx`).

## Exemplos verificados

### Exemplo 1 — Conteúdo inteiro clássico

```mathematica
FactorTerms[6 x^2 + 9 x]
```
**Saída:** `3*(3*x + 2*x^2)` — gcd(6,9)=3 extraído; o resto é primitivo (gcd interno 1).

### Exemplo 2 — Fator simbólico NÃO é extraído

```mathematica
FactorTerms[x^2 y + x y^2]
```
**Saída:** `x^2*y + x*y^2` — IDÊNTICA à entrada. Confirmação experimental de que só o conteúdo NUMÉRICO sai. (Para puxar `x y` use `Factor`.)

### Exemplo 3 — Conteúdo racional

```mathematica
FactorTerms[(6/5) x^2 + (9/5) x]
```
**Saída:** `(3*(3*x + 2*x^2))/5` — note: o "3" Sai mas o denominador 5 PERMANECE externo ao parêntese como divisor global; o conteúdo efetivo exibido é 3/5 × (primitivo)... observe que `FactorTermsList` dá explicitamente `{3/5, 3x+2x^2}`.

### Exemplo 4 — Polinômio negativo

```mathematica
FactorTerms[-6 x^2 - 9 x]
```
**Saída:** `-3*(3*x + 2*x^2)` — o SINAL negativo é carregado pelo conteúdo (convenção: líder do resto fica positivo quando possível).

### Exemplo 5 — Produto já fatored passa direto

```mathematica
FactorTerms[2 (a + b)]
```
**Saída:** `2*(a + b)` — inalterado (já estava na forma desejada).

### Exemplo 6 — Expressão composta: conteúdo GLOBAL calculado após expandir

```mathematica
FactorTerms[12 (x + y)^2 + 18 (x + y)]
```
**Saída:** `6*(3*x + 2*x^2 + 3*y + 4*x*y + 2*y^2)` — o fator comum SIMBÓLICO `(x+y)` NÃO é extraído; apenas o conteúdo numérico 6, e o resto vem expandido/coletado. Compare com `Factor`, que daria `6(x+y)(2x+3y... )` na forma correta.

### Exemplo 7 — Constante transcendental como conteúdo

```mathematica
FactorTerms[2 Pi x + Pi]
```
**Saída:** `Pi*(1 + 2*x)` — `Pi` conta como "conteúdo" extraível! Surpreendente para quem pensa só em racionais.

### Exemplo 8 — Irracionais NÃO contam

```mathematica
FactorTerms[Sqrt[2] x + Sqrt[2]]
```
**Saída:** `Sqrt[2] + Sqrt[2]*x` — nada extraído, embora `Sqrt[2]` seja factor comum óbvio. Contraste direto com o exemplo 7.

### Exemplo 9 — Erro real

```mathematica
FactorTerms[]
(* FactorTerms::argt: FactorTerms called with 0 arguments; 1 or 2 arguments are expected. *)
(* devolve FactorTerms[] desavaliado *)
```

## Peculiaridades e armadilhas

1. **A assimetria racional/pi vs sqrt:** `Pi` é extraído como conteúdo (ex. 7) mas `Sqrt[2]` não (ex. 8) — comportamento observado, não documentado abertamente. Não confie em constantes irracionais genéricas saírem.
2. **Com `Modulus->5` o conteúdo COLAPSA:** `5x+10` → `0`. O gcd modular degenera quando todos os coeficientes são ≡0. Isso contamina pipelines que usam FactorTerms + Modulus.
3. **O denominador pode ficar DE FORA do parêntese** (ex. 3): `(3*(...))/5`. Se quiser o par canônico `{gcd_racional, primitivo}`, use `FactorTermsList`.
4. **Sempre normaliza a ordem interna** mesmo sem extração (`6*x` vira `6*x`; frações simplest).
5. **Zero args é erro, não identidade.** Diferente de `Simplify[...]` que reclama de outra forma.
6. **Não confunda com `Factor`:** `Factor[6x^2+9x]` → `3*x*(3+2x)` (extrai também o `x`); `FactorTerms` para no conteúdo.
7. **Resto é DEVOLVIDO EXPANDIDO?** No exemplo 6 sim: o resto `3x+2x^2+3y+4xy+2y^2` está em forma expandida/coletada por grau, não em `(x+y)(...)`.

## Funcoes relacionadas (existência verificada via `Names["System`*"]` MemberQ — todas True)

- `FactorTermsList` — devolve `{conteudo, resto}` explicitamente (mesma lógica, formato parseável).
- `Factor` — fatora completa incluindo fatores simbólicos.
- `FactorList` — lista `{{base,expo},...}` incluindo o par do conteúdo.
- `PolynomialGCD` — existe: o conteúdo é essencialmente gcd dos coeficientes; para gcd simbólico esta é a ferramenta.
- `Collect` — organiza o resto por potências de um símbolo.
- `Expand` — para desfazer o produto gerado.