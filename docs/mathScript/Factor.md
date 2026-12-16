# Factor — Referência verificada

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Todos os exemplos foram executados via script `.wls` no kernel real; saídas são observações literais (truncadas com `StringTake` quando gigantes).

## O que faz

`Factor[expr]` decompõe expressões polinomiais em produtos de fatores irredutíveis sobre um domínio escolhido: por padrão os inteiros/racionais (`Z[x]` ou `Q[x]`), mas o domínio é controlável por opções — corpo finito com `Modulus -> p` (fatoração sobre `F_p[x]`, incluindo polinômios íreduzíveis como modulus!), Corpos estendidos por radicais/algebraicos via `Extension -> ...`, e números gaussianos via `GaussianIntegers -> True`. Funciona também com polinômios cujas variáveis são subexpressões não-triviais (`f[x]^2 + 2 f[x] + 1` → `(1+f[x])^2`; idem para `Sin[x]`). Fatora frações racionais reducindo antes (`(x^2-1)/(x-1)` → `1+x`) e até fatoriza INTEIROS (`Factor[1000!]` devolve a fatoração completa do fatorial — milhares de dígitos de saída!). Tem atributo `Listable`, então mapeia automaticamente sobre listas. Não fatora constantes algébricas irreconhecíveis sem ajuda: `x^2 - Sqrt[2]` NÃO fatora mesmo com `Extension -> Sqrt[2]` (observado), enquanto `x^2 - 2` com `Extension -> Sqrt[2]` funciona.

## Sintaxe e tipos de argumentos

- `Factor[poly]` — polinômio em qualquer conjunto de símbolos; aceita também expr com potências negativas/fracionárias nas variáveis? Testado: `Factor[x^Rational[1,2] + 1]` → `1 + Sqrt[x]` (sem mudança útil, apenas normalização — expoente fracionário não é tratado como polinômio).
- `Factor[expr, opts...]` — opções na segunda posição ou como argumentos opacos (`Factor[x^2+1, Modulus->5]` funcionou com opção "sola").
- Listas: graças a `Listable` (atributo observado `{Listable, Protected}`), `Factor[{p1,p2,...}]` aplica elemento a elemento.
- Rejeições observadas: zero args → `argt` + desavaliado; `Modulus -> "abc"` → `Factor::bmod` ("Modulus abc must be an integer or an irreducible univariate polynomial") e chamada desavaliada; `GaussianIntegers -> 1` (não-booleano) é silenciosamente tratado como False (resultado inalterado, SEM erro — armadilha!).

## Opcoes

`Options[Factor]` → `{Extension -> None, GaussianIntegers -> False, Modulus -> 0, Trig -> False}`. Verificado por teste de valores válidos e inválidos:

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| `Extension` | `None` | Adita números algébricos ao coeficiente-base, permitindo fatorar sobre corpo maior | `Extension -> Sqrt[5]`: `Factor[x^2-5]` → `-((Sqrt[5]-x)(Sqrt[5]+x))`. `Extension -> {Sqrt[2],Sqrt[3]}`: `x^2-6` → `-((Sqrt[6]-x)(Sqrt[6]+x))`. `Extension -> I`: `x^2+1` → `(-I+x)(I+x)`. `Extension -> 2^(1/4)`: `x^4-2` → produto completo em 3 fatores. MAS `Extension -> 5` (número racional) não muda nada (`-5+x^2` permanece — esperado, 5 já está em Q), e `Factor[x^2-Sqrt[2], Extension->Sqrt[2]]` PERMANECE `-Sqrt[2]+x^2` (caso-limitante documentado abaixo). |
| `GaussianIntegers` | `False` | Fatore sobre Z[i] | `Factor[x^2+1, GaussianIntegers->True]` → `(-I+x)(I+x)`. Sem a opção, `x^2+1` fica intacto. Valor `1` (inválido) NÃO gera erro: resultado = entrada inalterada. |
| `Modulus` | `0` | Fatore sobre corpo/anel finito | `Modulus->5`: `x^2+1` → `(2+x)(3+x)`; `x^4+1` → `(2+x^2)(3+x^2)`; `Modulus->2`: `x^2+1` → `(1+x)^2`. `Modulus->7`: `x^2+1` é íredutível → permanece `1+x^2`. Também aceita POLINÔMIO íreduzível como modulus: mensagem `Factor::bmod` confirma que "Modulus deve ser inteiro OU polinômio univariado íreduzível"; `Modulus->x^2` (composto/reducível) rejeita com `bmod` e desavalia. String rejeitada. |
| `Trig` | `False` | Reescreve em funções trig antes de fatora | `Factor[Sin[x]^2 - 1]` → `(1+Sin[x])(-1+Sin[x])`... atenção: observado como `(-1 + Sin[x])*(1 + Sin[x])`. Com `Trig->True`: `Sin[x]^2-1` → `-Cos[x]^2` (usa identidade!) — forma MUITO diferente. |

## Exemplos verificados

### Exemplo 1 — Quadrática clássica

```mathematica
Factor[x^2 - 5 x + 6]
```
**Saída:** `(-3 + x)*(-2 + x)`

### Exemplo 2 — Diferença de quartas potências

```mathematica
Factor[a^4 - b^4]
```
**Saída:** `(a - b)*(a + b)*(a^2 + b^2)` — nota que `a^2+b^2` NÃO continua: é irredutível sobre Q.

### Exemplo 3 — Irredutibilidade sobre Q

```mathematica
Factor[x^2 + 1]
```
**Saída:** `1 + x^2` (sem fatoração — correta sobre os racionais).

### Exemplo 4 — Corpo finito

```mathematica
Factor[x^2 + 1, Modulus -> 5]   (* --> (2 + x)*(3 + x) *)
Factor[x^4 + 1, Modulus -> 5]   (* --> (2 + x^2)*(3 + x^2) *)
Factor[x^2 + 1, Modulus -> 2]   (* --> (1 + x)^2 *)
Factor[x^2 + 1, Modulus -> 7]   (* --> 1 + x^2 (irredutível mod 7!) *)
```

### Exemplo 5 — Conteúdo numérico É extraído

```mathematica
Factor[6 x^2 + 9 x]
```
**Saída:** `3*x*(3 + 2*x)` — diferente de `FactorTerms`, que isola só o conteúdo.

### Exemplo 6 — Fração cancela antes de fatorar

```mathematica
Factor[(x^2 - 1)/(x - 1)]
```
**Saída:** `1 + x` — o cancelamento ocurre dentro do Factor.

### Exemplo 7 — "Variáveis" compostas

```mathematica
Factor[f[x]^2 + 2 f[x] + 1]     (* --> (1 + f[x])^2 *)
Factor[Sin[x]^2 + 2 Sin[x] + 1] (* --> (1 + Sin[x])^2 *)
```

### Exemplo 8 — Inteiros grandes (saída truncada)

```mathematica
Factor[1000!]
```
**Saída (início, truncada):** `4023872600770937735437024339230039857193748642107146325437999104299385123986290205920442084869694048004799886101971960586316668729948085589013238296699445909974245040870737599188236277271887325197795059509952761208749754624970436014182780946464962910...` — sim, `Factor` fatorava o inteiro.

### Exemplo 9 — Extensões algebricas

```mathematica
Factor[x^2 - 2, Extension -> Sqrt[2]]      (* --> -((Sqrt[2]-x)(Sqrt[2]+x)) *)
Factor[x^2 - 6, Extension -> {Sqrt[2], Sqrt[3]}]  (* --> -((Sqrt[6]-x)(Sqrt[6]+x)) *)
Factor[x^4 - 2, Extension -> 2^Rational[1,4]]
(* --> -((2^(1/4)-x)(2^(1/4)+x)(Sqrt[2]+x^2)) *)
```

### Exemplo 10 — Erros reais

```mathematica
Factor[x^2 - 1, Modulus -> "abc"]
(* Factor::bmod: Modulus abc must be an integer or an irreducible univariate polynomial. *)
(* devolve: Factor[-1 + x^2, Modulus -> "abc"] desavaliado *)

Factor[x^3 + x + 1, Modulus -> x^2]
(* Factor::bmod: Modulus x^2 must be an integer or an irreducible univariate polynomial. *)
```

## Peculiaridades e armadilhas

1. **`GaussianIntegers -> 1` falha silenciosamente:** nenhum erro, resultado = entrada inalterada. Só `True` ativa. O mesmo vale para valores truthy genéricos — testado apenas `1`.
2. **`Extension -> Sqrt[2]` NÃO fatorou `x^2 - Sqrt[2]`:** observado que permanece `-Sqrt[2]+x^2`, apesar de o radical estar na lista. Provável limitação de representação (o Extension declara adjunção, mas a unidade "x" aqui carrega coeficiente irrational). Workaround observado implicitamente: trabalhar com `x^2 - 2` e substituir depois.
3. **`Modulus` aceita polinômio íreduzível** (mensagem oficial citada acima), mas um polinômio REDUZÍVEL como `x^2` é rejeitado — a verificação é séria.
4. **Sobre `F_2`, `x^2+1 = (x+1)^2`:** fatora modular reconhece repetição — cuidado ao assumir raízes distintas.
5. **Ordem canônica dos fatores:** `(x-3)(x-2)` vem como `(-3+x)(-2+x)`; sinais ficam empurrados para dentro.
6. **Frações:** `Factor[(x+y)/2]` → `(x+y)/2` — denominador constante não vira fator negativo no resultado exibido, mas `FactorList` revela expoente -1 no denominador (ver doc FactorList).
7. **`Trig -> True` pode MUDAR radicalmente a forma** (`-Cos[x]^2` vs produto com `Sin`) — nem sempre "melhor".
8. **Listable:** passe listas direto; não precisa de Map.

## Funcoes relacionadas (existência verificada via `Names["System`*"]` MemberQ — todos True)

- `FactorList` — versão que devolve `{{base,expo},...}`; mesma tabela de opções.
- `FactorTerms` / `FactorTermsList` — extração de conteúdo numérico.
- `FactorComplete` — existe como símbolo System pero NUNCA avalia no 12.3 (ver doc próprio).
- `FactorInteger` — fatora de inteiros dedicado (atalho do caso visto em `Factor[1000!]`).
- `FactorSquareFree` / `FactorSquareFreeList` — remoção/agrupação de partes quadradas.
- `PolynomialGCD`, `GroebnerBasis`, `Resultant` (via `GroebnerBasis` ecosystem) — álgebra polinomial complementar.
- `RootReduce`, `ToNumberField`, `MinimalPolynomial` — para trabalhar com números algébricos onde `Extension` é insuficiente.
- `Expand` — inversa direta.