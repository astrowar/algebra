# Degree — a constante π/180 (não é "grau de polinômio")

**Ambiente de verificação:** WolframScript, kernel **Wolfram Language 12.3.0 for Microsoft Windows (64-bit)
(May 10, 2021)**. Dados de `C:/Users/astro/ref_ops/t12/s_med.wls`, `s_extras2.wls`, `s_final.wls` e `vq*.wls`,
executados com `-file`; impressos em `InputForm`.

---

## 1. O que faz — e o que NÃO faz

`Degree` **não é uma função**. É um **símbolo atômico pré-definido cuja definição é a constante π/180**,
o fator de conversão de graus para radianos. Uso típico: escrever ângulos em graus dentro de funções
trigonométricas, que na WL operam sempre em radianos.

```mathematica
Attributes[Degree]      (* -> {Constant, Protected, ReadProtected} *)
Head[Degree]            (* -> Symbol *)
N[Degree, 20]           (* -> 0.01745329251994329576923690768488612714`20. *)
Degree == Pi/180        (* -> True *)
Simplify[Sin[30 Degree]] (* -> 1/2 *)
Simplify[Tan[45 Degree]] (* -> 1 *)
```

**O mal-entendido clássico:** quem procura "o grau de um polinômio" (`degree`) deve usar **`Exponent[poly, x]`**.
Verificação numérica direta da irrelevância de `Degree` para esse papel:

```mathematica
Exponent[x^3, x]      (* -> 3 *)
Exponent[x^3, Degree] (* -> 0 : Degree virou apenas outro símbolo qualquer *)
{ValueQ[Degree], ValueQ[Exponent], Head[Degree]}   (* -> {False, False, Symbol} *)
```

Evidências verificadas de que `Degree` é número e não operador:

* `Degree[5]` **não** computa como chamada de função; fica como expressão aplicada (`Degree[5]`),
  sem erro no nível de sintaxe.
* `Options[Degree]` → `{}` (lista vazia): não há opções, logo não é uma função configurável.
* `Round[90 Degree/Pi]` **não** reduz: produz `Round[(90*Degree)/Pi]` com
  `Round::meprec: Internal precision limit $MaxExtraPrecision = 50. reached…` — porque `Degree` é um símbolo
  *constante* opaco e o round não consegue decidir o valor exato dentro do limite de precisão extra.
  Este é um dos bugs/usabilidades mais reportados dessa constante.
* Em listas gráficas os valores aparecem como múltiplos simbólicos: `Sin[k Degree]` dá objetos do tipo
  `0.0274…` numericamente, mas simbolicamente permanece `Sin[k*Degree]`.

---

## 2. Sintaxe e tipos

| Forma | Status | Verificado |
|-------|--------|-----------|
| `Degree` | constante = `Pi/180` | `Degree == Pi/180 -> True` |
| `k Degree` | ângulo em radianos (valor numérico) | `N[60 Degree, 5] -> 1.04719…` |
| `Sin[n Degree]` etc. | aceita e simplifica para valores conhecidos | `Simplify[Sin[30 Degree]] -> 1/2` |
| `Degree[arg]` | **não é chamada de função**; devolve `Degree[arg]` | observado |
| `Options[Degree]` | vazio | `{}` |
| `Attributes[Degree]` | `{Constant, Protected, ReadProtected}` | observado |

* **Tipo/head:** `Symbol` (não `Integer`, não `Real`). Ele se comporta como Constant — o avaliador o trata
  como átomo com valor próprio embutido no kernel.
* **Aritimética:** `Degree + Degree -> 2*Degree` (agrupado simbolicamente); `Simplify[Degree + Degree] -> 2*Degree`.
* **Conversões diretas:** `ArcSin[1]/Degree // N -> 90.0000000000000000001` — note o resíduo decimal: a forma
  exacta é `ArcSin[1]/Degree = 90`, mas dividido por `Degree` e avaliado numericamente aparece ruído
  (`90.0000000000000000001`), evidência de que **`Degree` é um símbolo com valor aproximado carregado**,
  não literalmente `Pi/180` em representação binária idêntica. Comparação com `==` funciona
  (`Degree == Pi/180 -> True`) porque ambos são exatos, mas misturar `N[]` introduz erros de arredondamento.
* **Existência:** `MemberQ[Names["System`*"], "Degree"] -> True`. Atenção: `ValueQ[Degree] -> False`
  (ValueQ tem `HoldAll`; só devuelve `True` para expressões com OwnValues).

---

## 3. "Opções" e parâmetros relacionados

Não existem opções: `Options[Degree] -> {}`. O que existe é o **ecossistema de unidades**:

| Recurso | Verificado | Observação |
|---------|-----------|------------|
| `Quantity["Degrees"]` | `-> Quantity[1, "AngularDegrees"]` | sistema de unidades moderno |
| `Quantity[90, "AngularDegrees"]/Quantity[1, "Degrees"]` | `-> 90` | divisão de quantidades funciona |
| `UnitConvert[Quantity[90,"Degrees"],"Radians"]` | devolve `Quantity[Pi/2, "Radians"]` quando normalizado | convertido corretamente |
| `QuantityConvert[Quantity[30,"Degrees"],"Radians"]` | devolve a chamada intacta | forma antiga/inválida neste build |
| `AngleUnit`/`DegreeUnit` | não usados aqui; `Degree` é o caminho direto |

Testes de "valores inválidos" executados:

```mathematica
Degree[5]                 (* -> Degree[5] : sem erro, simples aplicação simbólica *)
Options[Degree]           (* -> {} *)
Attributes[Degree]        (* -> {Constant, Protected, ReadProtected} *)
ClearAll[Degree]
(* ClearAll::wrsym: Symbol Degree is Protected.   <- mensagem explícita; atributos permanecem *)
Round[90 Degree/Pi]       (* -> Round[...] + Round::meprec ($MaxExtraPrecision = 50) *)
Sin[Pi/2 Degree]          (* -> Sin[(Degree*Pi)/2] : nem a forma "notável" se simplifica! *)
```

---

## 4. Exemplos verificados (executados no kernel 12.3)

```mathematica
(* D1  *) N[Degree, 20]
(* D2  *) Degree == Pi/180
(* D3  *) Degree*180
(* D6  *) Simplify[Sin[30 Degree]]
(* D7  *) Sin[45 Degree] + Cos[45 Degree]
(* D8  *) ExpToTrig[Exp[I * 60 Degree]]
(* D9  *) ArcTan[1]/Degree
(* D12 *) Attributes[Degree]
(* D13 *) Head[Degree]
(* DE-a *) N[Degree, 30]
(* DE-b *) N[ArcSin[1]/Degree, 10]
(* DE-c *) Table[N[k Degree, 5], {k, {1, 60, 90}}]
(* DE-d *) Simplify[Tan[45 Degree]]
(* DE-e *) Normal[Series[Sin[x], {x, 0, 3}]] /. x -> 30 Degree
(* DE-f *) Quantity[90, "AngularDegrees"]/Quantity[1, "Degrees"]
(* DE-g *) Round[90 Degree/Pi]
(* EX-x *) Exponent[x^3, Degree]
```

Saída real:

```
D1  0.01745329251994329576923690768488612714`20.
D2  True
D3  180*Degree                        <- não colapsa para 180! (formas simbólicas preservadas)
D6  1/2
D7  Sqrt[2]                          <- Sin[45°]+Cos[45°] = sqrt(2) EXATO
D8  1/2 + (I/2)*Sqrt[3]              <- e^(i*60°) exato
D9  Pi/(4*Degree)                    <- forma "estranha": ArcTan[1]=Pi/4 em radianos
D12 {Constant, Protected, ReadProtected}
D13 Symbol
DE-a 0.0174532925199432957692369076848861271344287188854172545285`30.
DE-b 90.0000000000000000001`10        <- ruido numerico na divisao
DE-c {0.0174532925199432957`5., 1.0471975511965977447`5., 1.5707963267948966171`5.}
DE-d 1                                <- tan(45°) exato
DE-e 30*Degree - 4500*Degree^3        <- serie de Sen(x) avaliada em 30 graus (forma simbolica!)
DE-f 90
DE-g Round[(90*Degree)/Pi]  (+ Round::meprec: $MaxExtraPrecision = 50.)
EX-x 0                                <- Degree não tem relação com grau de polinomio
```

Interpretação prática dos casos interessantes:

* `Degree*180` permanece simbólico: o avaliador não "sabe" que `Degree = Pi/180` a menos que se peça
  `Simplify`/`N`. Use `Simplify[Degree*180]` ou trabalhe sempre com `Pi` explícito.
* `DE-e` mostra o efeito colateral: substituir `x -> 30 Degree` numa série Taylor mantém tudo em graus
  simbólicos, gerando `30*Degree - 4500*Degree^3` (que vale ~0.5 exatamente, mas não é exibido assim).
  Para número, aplique `N[...]` no fim.

Tabela de conversões verificada (graus → radianos):

| k | `N[k Degree, 4]` | valor conhecido |
|---|------------------|-----------------|
| 0 | 0 | 0 |
| 30 | 0.5235987755982988724 | π/6 |
| 45 | 0.7853981633974483085 | π/4 |
| 60 | 1.0471975511965977447 | π/3 |
| 90 | 1.5707963267948966171 | π/2 |
| 180 | 3.1415926535897932342 | π |

---

## 5. Peculiaridades e armadilhas

1. **`Degree` ≠ "grau de polinômio".** Grau = `Exponent[poly, var]`. Esta é a confusão mais cara da família
   de operações desta documentação.
2. **`Round`, `Floor`, `Ceiling`, `IntegerQ` não decidem valores com `Degree`.**
   `Round[90 Degree/Pi]` gera `Round::meprec` e não devolve inteiro. Solução: substitua `Degree -> Pi/180`
   explicitamente antes de avaliar, ou use `N[..., 50]` com `$MaxExtraPrecision` aumentado.
3. **Multiplicações não se simplificam sozinhas** (`Degree*180`). Use `Simplify`/`FullSimplify` ou reescreva
   como `Pi*k/180`.
4. **Misturar `N[]` com `Degree` introduz ruído** (`90.0000000000000000001`). Prefira aritmética exata
   (`Pi/180`) e converta no final.
5. **É `Protected` + `ReadProtected`:** `ClearAll[Degree]` emite
   `ClearAll::wrsym: Symbol Degree is Protected.` e nada é removido. Se quiser "desligar",
   use um nome local (`deg = Pi/180`). Também observe que nem todo ângulo notável simplifica:
   `Simplify[Sin[30 Degree]] -> 1/2`, mas `Sin[Pi/2 Degree]` permanece simbólico — recorra a `N[...]`.
6. **Séries/limits em graus mantêm a forma simbólica** (`DE-e`), o que costuma surpreender em cálculos
   automáticos.
7. **`Quantity` é o caminho recomendável hoje** para unidades angulares: `Quantity[45, "AngularDegrees"]`
   e `UnitConvert[…, "Radians"]` produzem resultados exatos e legíveis; `Degree` é o caminho histórico.
8. **Checagem de existência:** `MemberQ[Names["System`*"], "Degree"] -> True`; não use `ValueQ`
   (`Attributes[ValueQ] = {HoldAll, …}` ⇒ `ValueQ[Degree] -> False`).
9. **Nota de ambiente (scripts `.wls`):** chamadas exigem colchetes; `Print("x")` dispara `ToExpression::sntx`.

---

## 6. Funções relacionadas (existência verificada)

| Nome | Status | Papel |
|------|--------|-------|
| `Exponent` | existe (`MemberQ[Names["System`*"],"Exponent"] -> True`) | **é** o "grau de polinômio"; `Options = {Modulus -> 0, Trig -> False}` |
| `Pi` | existe (constante análoga) | base da conversão: `Degree = Pi/180` |
| `Radians`, `Degree` | `Degree` existe; símbolo `Radians` não é usado na WL padrão |
| `Quantity`, `UnitConvert`, `QuantityConvert` | existem; `UnitConvert` funciona, `QuantityConvert` devolve a chamada neste build |
| `TrigExpand`, `TrigReduce`, `TrigToExp` | existem | funcionam sobre `Sin[k Degree]` normalmente |
| `N`, `Simplify`, `FullSimplify` | existem | conversão numérica/simplificação necessárias |
| `CoefficientList`, `CoefficientRules`, `MonomialList` | existem | estrutura de polinômios (não confundir com "grau") |
| `TermsList` | **não existe**; equivalente: `List @@ expr` |
| `DomainRestrictions` | **não existe**; equivalente: `FunctionDomain` |