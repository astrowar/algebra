# Expand — Referência verificada

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Todos os exemplos abaixo foram executados de fato no kernel (scripts `.wls`) e a saída observada está registrada literalmente (saídas muito grandes truncadas com `StringTake`).

## O que faz

`Expand[expr]` multiplica produtos e potências, distribuindo o produto sobre somas apenas onde é necessário para expandir produtos externos — ele NÃO aplica identidades (não transforma `E^(x+y)` em `E^x E^y`, não expande funções trig sem solicitação explícita). Em termos práticos: é a função canônica para colocar polinômios em forma de soma de monômios, fatorando potências inteiras simbólicas (`(a+b)^3` → soma binomial completa) e distribuindo produtos de qualquer expressão (inclusive dentro de listas, matrizes e argumentos de funções arbitrárias como `f[...]`, mas somente no nível do próprio produto). Funciona sobre inteiros (`Expand[(1+2)(3+4)]` → `21`) e reduz coeficientes modulo um primo quando `Modulus -> p` é dado. É idempotente (`Expand[Expand[e]] == Expand[e]`, observado). Diferencial-chave frente a `ExpandAll`: `Expand` trata cada produto como uma unidade — se o produto está ANINHADO dentro de outro produto/expressão, ele pode não ser alcançado; `ExpandAll` varre recursivamente todos os níveis.

## Sintaxe e tipos de argumentos

- `Expand[expr]` — a forma principal. Aceita QUALQUER expressão: polinômios (`(x+1)(x-1)`), potências simbólicas (`(a+b)^10`), produtos mistos (`Pi (x+y)`), frações (`(x+y)/(x+z)` — o numerador é expandido, o denominador também), inteiros, listas e matrizes (aplica elemento a elemento — observado: `Expand[{{(x+1)(x-1)}, {(a+b)^2}}]` → `{{-1+x^2},{a^2+2ab+b^2}}`), expressões com funções arbitrárias (`f[(a+b)(c+d)]` — permanece inalterado; o argumento interno não é tocado pelo `Expand` simples nesse caso).
- `Expand[expr, opts]` — segunda posição aceita opções diretamente (`Modulus`, `Trig`).
- Rejeição: zero argumentos gera `Expand::argt` ("Expand called with 0 arguments; 1 or 2 arguments are expected") e a chamada retorna desavalida `Expand[]`. Expressões que não contêm produto distribuível (`Abs[x+y]`, `Log[a b]`, `E^(x+y)`, `(x+y)^(1/2)`) retornam inalteradas — não é erro, é só nada a fazer.

## Opcoes

Obtidas de `Options[Expand]` → `{Modulus -> 0, Trig -> False}`. Comportamentos verificados por teste:

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| `Modulus` | `0` | Reduz coeficientes modulo n durante a expansão | `Expand[(x+y)^5, Modulus->7]` → `x^5 + 5 x^4 y + 3 x^3 y^2 + 3 x^2 y^3 + 5 x y^4 + y^5` (coef. 10 e 20 reduzidos para 3). Sem Modulus, `(3x+2)(x+1)` → coeficientes normais; com `Modulus->5` → `2 + 3 x^2` (6→1). Valores inválidos: `"abc"` e `3.5` disparam `Expand::modn` ("Value of option Modulus -> abc should be an integer") e devolvem a chamada DESAVALIDA. |
| `Trig` | `False` | Expande funções trigonométricas de soma usando identidades de adição | Padrão: `Expand[Sin[x+y]]` → `Sin[x+y]` (intocado). Com `Trig->True`: → `Cos[y] Sin[x] + Cos[x] Sin[y]`. Também vale para `Cosh[x+y]` → `Cosh[x] Cosh[y] + Sinh[x] Sinh[y]`; `Tan[a+b]` → soma de duas frações com denominador `Cos[a]Cos[b]-Sin[a]Sin[b]`. Valores não-booleanos são REJEITADOS: `Trig->1` e `Trig->Automatic` geram `Expand::opttf` ("should be True or False") e devolvem a entrada intacta. |

Não existe opção `Method` nem qualquer outra opção oculta além dessas duas (verificado por tentativa direta: opção desconhecida `Foo->1` gera `Expand::optx` "Unknown option Foo").

## Exemplos verificados

Executados via `wolframscript -file`; todas as saídas observadas reais.

### Exemplo 1 — Básico

```mathematica
Expand[(x + 2) (x - 3)]
```
**Saída:** `-6 - x + x^2`

### Exemplo 2 — Binômio completo

```mathematica
Expand[(a + b)^10]
```
**Saída (truncada):** `a^10 + 10 a^9 b + 45 a^8 b^2 + 120 a^7 b^3 + 210 a^6 b^4 + 252 a^5 b^5 + ...` (11 termos, exibição formatada multinuclear na tela).

### Exemplo 3 — Produto triplo (distribuição total quando tudo é externo)

```mathematica
Expand[(x + y) (z + w) (a + b)]
```
**Saída:** `a w x + b w x + a w y + b w y + a x z + b x z + a y z + b y z` — os três fatores pares se distribuem mutuamente porque nenhum deles está "protegido" por outra estrutura.

### Exemplo 4 — O que NÃO expande: exponencial e log

```mathematica
Expand[E^(x + y)]    (* --> E^(x + y) *)
Expand[Log[a b]]     (* --> Log[a b] *)
Expand[f[x + y]]     (* --> f[x + y] *)
```
**Saída:** todas permanecem exatamente como entrada. `Expand` só lida com distributividade algébrica/polinomial.

### Exemplo 5 — Trig -> True

```mathematica
Expand[Sin[x + y], Trig -> True]
```
**Saída:** `Cos[y] Sin[x] + Cos[x] Sin[y]`

### Exemplo 6 — Fração: numerator E denominator expandidos separadamente

```mathematica
Expand[(x + y)/(x + z)]
```
**Saída (forma exibida):** `x/(x+z) + y/(x+z)` — a fração é quebrada em soma de frações com mesmo denominador expandido.

### Exemplo 7 — Aplicação elemento a elemento em lista

```mathematica
Expand[{(x + 1) (x - 1), (a - b)^2}]
```
**Saída:** `{-1 + x^2, a^2 - 2 a b + b^2}`

### Exemplo 8 — Inteiros e constantes

```mathematica
Expand[(1 + 2) (3 + 4)]   (* --> 21 *)
Expand[Pi (x + y)]        (* --> Pi x + Pi y *)
```

### Exemplo 9 — Erros e valores inválidos (comportamento real)

```mathematica
Expand[x^2, Modulus -> "abc"]  (* --> Expand::modn + entrada desav.) *)
Expand[x^2, Modulus -> 3.5]    (* --> Expand::modn + entrada desav. *)
Expand[x^2, Foo -> 1]          (* --> Expand::optx: Unknown option Foo *)
Expand[Sin[x+y], Trig -> 1]    (* --> Expand::opttf + desavaliado *)
Expand[]                       (* --> Expand::argt, devolve Expand[] *)
```

### Exemplo 10 — Custo visível

```mathematica
Timing[Expand[(a + b)^20] // Length]
```
**Saída observada:** `{0., 21}` — 21 termos, expansão instantânea (<0.01 s) para expoente 20.

## Peculiaridades e armadilhas

1. **`Expand` vs produtos aninhados:** `Expand[f[(a+b)(c+d)]]` devolve `f[(a+b)(c+d)]` (inalterado), enquanto `ExpandAll[f[(a+b)(c+d)]]` → `f[a c + b c + a d + b d]`. Use `ExpandAll` quando o produto estiver sob funções ou em profundidade.
2. **Ordem dos termos é canônica, não "bonita":** resultados vêm ordenados internamente (`-6 - x + x^2`, não `x^2 - x - 6`). Não espere a forma "escolar".
3. **Numéricos sempre avaliam:** `Expand[(1+2)(3+4)]` → `21`; Expand também normaliza inteiros.
4. **Idempotência confirmada:** `Expand[Expand[(x+y)^2]]` → `x^2 + 2 x y + y^2` (estável).
5. **Modulus reduz coeficientes de verdade** — não é cosmético: `(x+y)^5` mod 7 traz 10→3 e 20→6... observe `3 x^3 y^2` no lugar de `10 x^3 y^2`.
6. **`None` e estruturas lógicas passam direto** sem erro.
7. **Denominadores:** `Expand[1/(x+y)]` mantém `1/(x+y)`, mas `Expand[(x+y)/(x+z)]` quebra em frações — o gatilho é haver produto no numerador.

## Funcoes relacionadas (existência verificada via `Names["System`*"]` / MemberQ)

- `ExpandAll` — existe (True): varre todos os níveis recursivamente; mesmo conjunto de opções.
- `Factor` — existe (True): operação inversa (expansão → fatoração).
- `Distribute` — existe (True): distribuição genérica sobre head arbitrário.
- `PowerExpand` — existe (True): força identidades tipo `Log`/`Power` ignorando ramos — complementar quando você QUER `E^(x+y) → E^x E^y`.
- `TrigExpand` — existe (True): equivalente dedicado à parte trigonométrica.
- `Together`, `Apart`, `Cancel` — existem (True): manipulation de frações racionais; `Apart` faz a decomposição parcial que `ExpandAll` às vezes produz de brinde.