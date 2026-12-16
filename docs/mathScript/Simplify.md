# Simplify — Referência profunda verificada no kernel

Ambiente: **WolframScript**, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Metodologia: tudo abaixo saiu de scripts `.wls` rodados com `wolframscript -file`, usando **colchetes** em
todas as chamadas (`f[x]`, nunca `f(x)`); saídas em `InputForm`; mensagens lidas do log (`$MessageList` é
`Protected` nesta build); truncagem com `StringTake[s, {m, n}]` (`m..n` vira `Span`); existência por
`MemberQ[Names["System`*"], ...]`, nunca `ValueQ`; opções de vizinhos via
`ReleaseHold[Hold[Options[f]]]`; tempos com `Timing`.

---

## O que faz

`Simplify[expr]` não é um algoritmo único de "deixar bonito": é um **buscador orientado por avaliação de
custo**, com pipeline de três estágios — *geração*, *pontuação* e *seleção* — demonstrados empiricamente
aqui. Na geração o kernel aplica repetida e recursivamente (bottom-up) um conjunto de transformações
(`TransformationFunctions`, padrão `Automatic`) sobre a expressão e suas subexpressões, acumulando
candidatos; na pontuação cada candidato passa por uma função de custo (`ComplexityFunction`, padrão interna
próxima de `LeafCount` ajustado); na seleção vence o de menor pontuação **entre os candidatos que o kernel
reconheça como preservadores de equivalência**. Tudo condicionado às hipóteses lógicas (`Assumptions`,
explícitas ou pela global `$Assumptions`) e limitado por um orçamento temporal (`TimeConstraint`: 300 s,
`Infinity` no `FullSimplify`).

A consequência prática — razão pela qual este é o doc mais importante da biblioteca — é que **`Simplify` é
nondeterminístico do ponto de vista do usuário**: devolve o que a métrica interna julgou melhor.
Instrumentando a cf com um logger (`AppendTo[$log, e]; LeafCount[e]`) contou-se **49 invocações** para
`(x + y)*(x - y)`, com cinco candidatos distintos: `(x - y)*(x + y)`, `x^2 - y^2`, `x - y`, `-y`, `x + y`.
O vencedor foi `(x - y)*(x + y)`, apesar de o log conter fragmentos de custo 3 contra o custo 9 do vencedor.
Um teste fecha o raciocínio: uma cf que dá custo **zero** a `-y` (`If[# === -y, 0, 100] &`) **não** fez
`Simplify[x - y]` devolver `-y`. O usuário pode reordenar candidatos legítimos, mas não forçar resultado
matematicamente inválido — esse é o filtro de sanidade do buscador.

O segundo eixo: `Simplify` é **conservador sem hipóteses**. Símbolos são complexos genéricos e identidades
válidas só sob restrições de ramo/sinal **não** são aplicadas: `Sqrt[x^2]` permanece `Sqrt[x^2]`,
`Log[a b]` permanece `Log[a*b]`, `Sqrt[a b]` permanece inalterado mesmo com `{a >= 0, b >= 0}`. Isso é
matematicamente correto e é a principal fonte de "surpresa" em scripts — o usuário acha que `Simplify`
falhou, quando na verdade ele se recusou a assumir algo. Quando só domínio/sinal importa, `Refine` é muito
mais barato e, curiosamente, **mais agressivo em `Abs`**.

Hierarquia: `FullSimplify` é o mesmo motor com biblioteca ampliada e sem teto de tempo; `Refine` ignora a
busca e aplica só hipóteses; `ExpandAll`/`Together` são determinísticas de família única. Nenhuma contém a
outra: `FullSimplify` denesta radicais aninhados (`Sqrt[3 + 2 Sqrt[2]]` → `1 + Sqrt[2]`) onde `Simplify` não
faz nem com `TimeConstraint -> Infinity`, e há entradas que só `Together` resolve.

---

## Sintaxe e formas

Formas testadas, todas funcionais: `Simplify[expr]`; `Simplify[expr, cons]` (hipótese posicional);
`Simplify[expr, Assumptions -> cons]` (idêntica); `Simplify[expr, {c1, c2}]` (lista vira `&&`);
`Simplify[expr, cond, opt -> val]` (opções após a hipótese); listas/tensores a qualquer profundidade;
heads arbitrários (`f[...]`, com caveat da armadilha 18);
`Hold`/`Quote` passam direto; `[Null]`, `[None]`, `["abc"]`,
`[x_Integer :> x^2]` devolvem a entrada. Zero argumentos → desavaliado silenciosamente.

```mathematica
Simplify[{(x + y)*(x - y), Sin[x]^2 + Cos[x]^2}]   (* {(x - y)*(x + y), 1} *)
Simplify[{{a + b, 2 + 3}, {Sqrt[4]}}]              (* {{a + b, 5}, {2}} *)
Simplify[Sqrt[x^2], {x > 0, Element[y, Reals]}]    (* x *)
Simplify[Hold[x + y]]                             (* Hold[x + y] *)
```

`Attributes[Simplify]` → `{Protected}`; `Attributes[FullSimplify]` → `{Protected}`. Nenhum tem `HoldAll`,
logo os argumentos chegam avaliados: `Simplify[Sum[k^2, {k, 1, n}]]` recebe `(n*(1 + n)*(1 + 2*n))/6`.

---

## Opcoes

`Options[Simplify]`, literalmente:

```mathematica
{Assumptions :> $Assumptions, ComplexityFunction -> Automatic, ExcludedForms -> {},
 TimeConstraint -> 300, TransformationFunctions -> Automatic, Trig -> True}
```

Vizinhos medidos no mesmo kernel:

```mathematica
ReleaseHold[Hold[Options[FullSimplify]]]  (* {..., TimeConstraint -> Infinity, ...} *)
ReleaseHold[Hold[Options[Refine]]]        (* {Assumptions :> $Assumptions, TimeConstraint -> 30} *)
ReleaseHold[Hold[Options[Expand]]]        (* {Modulus -> 0, Trig -> False} *)
ReleaseHold[Hold[Options[ExpandAll]]]     (* {Modulus -> 0, Trig -> False} *)
ReleaseHold[Hold[Options[Together]]]      (* {Extension -> None, Modulus -> 0, Trig -> False} *)
```

Estrutura: `Assumptions` usa `:>` (`RuleDelayed`), logo `$Assumptions` é lido **no momento do uso** — é
isso que torna o vazamento global pegajoso. E `Method` **não existe**: `MemberQ[Options[Simplify], Method]`
é `False`.

### Assumptions — padrão `:> $Assumptions`

Cinco portas testadas, todas funcionais:

```mathematica
Simplify[Sqrt[x^2]]                            (* Sqrt[x^2] <- NAO assume nada! *)
Simplify[Sqrt[x^2], x > 0]                     (* x *)
Simplify[Sqrt[x^2], Assumptions -> x > 0]      (* x *)
Simplify[Sqrt[x^2], Element[x, Reals]]         (* Abs[x] <- resposta correta *)
($Assumptions = x > 0); Simplify[Sqrt[x^2]]    (* x *)
Assuming[x > 0, Simplify[Sqrt[x^2]]]           (* x *)
```

Valor **inválido**, mensagem exata:

```mathematica
Simplify[Sqrt[x^2], {x > 0, 3}]
(* Simplify::bass: 3 is not a well-formed assumption.  ==> devolve a entrada *)
Simplify[Sqrt[x^2], x + y]
(* SEM mensagem: devolve Sqrt[x^2]. Silencio absoluto. *)
```

Casos-limite: `-> False` emite `Simplify::fas` mas devolve o valor (`Simplify[1, False]` → `1`);
hipóteses contraditórias emitem `::cas` e devolvem a entrada **inalterada**; `-> None`, `-> {}`, `-> True`
são aceitos em silêncio. Conflito entre portas: `Simplify[Sqrt[x^2], x > 0, Assumptions -> x < 0]` emite
`::cas` mas devolve `x` (posicional prevalece). Condição solta **depois** das opções:

```mathematica
Simplify[Sqrt[x^2], Assumptions -> x < 0, x > 0]
(* Simplify::nonopt: Options expected (instead of x > 0) beyond position 2 in
   Simplify[Sqrt[x^2], Assumptions -> x < 0, x > 0]. An option must be a rule or a
   list of rules.   ==> DESAVALIADO *)
```

### ComplexityFunction — padrão `Automatic`

Aplicada a **cada** candidato: **reordena** candidatos gerados, **não cria** formas novas. Lado A — muda o
resultado quando o alternativo já está no pool; punindo cabeças `Times`:

```mathematica
cfPenTimes[e_] := LeafCount[e] + If[Head[e] === Times, 100, 0];
Simplify[(1 + x)*(2 + y)]                              (* (1 + x)*(2 + y) *)
Simplify[(1 + x)*(2 + y), ComplexityFunction -> cfPenTimes]
(* 2 + 2*x + y + x*y  <- EXPANDIU! *)
```

Como `Automatic` já produz a forma expandida, basta punir a cabeça `Times` para ela vencer — a cf não é
cosmética. Lado B — não inventa formas: premiar `Plus` pesadamente não muda `(1 + x)*(2 + y)`, e nenhuma cf
força candidato inválido:

```mathematica
Simplify[x - y, ComplexityFunction -> If[# === -y, 0, 100] &]   (* x - y; "-y" custa 0 e nao venceu *)
```

Valor **inválido**, mensagem exata:

```mathematica
Simplify[x + y, ComplexityFunction -> 5]
(* Simplify::cfn: The cost function 5 does not evaluate to a real number at x + y. *)
(* ==> devolve x + y (fallback seguro, sem excecao) *)
```

`-> Nothing` e `-> ("abc")` dão a mesma mensagem e fallback. Se a cf falha só em *alguns* candidatos, a
mensagem repete e `General::stop` corta — envolva com `Quiet` em batch. Padrão prático: premiar
`LeafCount` sozinho não altera nada; **punir uma cabeça específica** funciona.

### ExcludedForms — padrão `{}`

Padrões que **proíbem** resultados; interruptor mais direto e mais subutilizado da API:

```mathematica
Simplify[(x + y)*(x - y), ExcludedForms -> _Times]                      (* (x - y)*(x + y) *)
Simplify[Cos[x]^2 - Sin[x]^2, ExcludedForms -> _Cos]                    (* Cos[x]^2 - Sin[x]^2 <- bloqueio total *)
Simplify[Sin[x]^2 + Cos[x]^2, ExcludedForms -> (_Plus | _Power | _Integer)]
(* Cos[x]^2 + Sin[x]^2  <- o vencedor "1" caseja com _Integer e foi INTERDITADO *)
Simplify[(x^3 - x)/(x^2 - 1), ExcludedForms -> _Symbol]                 (* x  <- proibicao ignorada aqui *)
```

Mecanismo: filtro `MatchQ` sobre o candidato; quem caseja é descartado antes da pontuação. Valor
**inválido**: `ExcludedForms -> 5` **não gera mensagem** — aceito em silêncio como `Automatic`; idem
`{5, "a"}` (cf. armadilha 4).

### TimeConstraint — padrão `300`

Orçamento em segundos, aplicado **por transformação**. Aceita número de máquina positivo ou `Infinity`.
Três valores inválidos, mensagens distintas:

```mathematica
Simplify[x + y, TimeConstraint -> 0]
(* Simplify::timc: Number of seconds 0 is not a positive machine-sized number or Infinity. *)
(* ==> DESAVALIDO *)
Simplify[x + y, TimeConstraint -> "ten"]
(* Simplify::timl: Number of seconds ten is too large.   ==> DESAVALIDO (nota ironica) *)
Simplify[x + y, TimeConstraint -> -5]
(* SEM mensagem: aceito, devolve x + y. Negativo nao e rejeitado. *)
```

Estouro no meio do trabalho:

```mathematica
big = Integrate[(x^2 + 1)^20/(x^4 + 1)^5, x];   (* LeafCount 223 *)
Simplify[big, TimeConstraint -> 0.001]
(* Simplify::time: Time spent on a transformation exceeded 0.001 seconds, and the
   transformation was aborted. Increasing the value of TimeConstraint option may
   improve the result of simplification. *)
```

Interpretação honesta mediada: `::time` marca transformações abortadas, mas o buscador devolve **o melhor
candidato completo até então**. Mediu-se que `-> 0.00001` e `-> Infinity` dão saída idêntica em seis expressões difíceis (`Integrate[1/(1 + x^10), x]`, `Expand[(x + Sqrt[2])^30]`, `Series[Sin[Tan[x]], {x, 0, 8}]`). Use-o como **trava anti-hang**, não como controle de resultado; para congelar use `TransformationFunctions -> {Identity}`.

### TransformationFunctions — padrão `Automatic`

O gerador de candidatos:

```mathematica
tfConst[_] := 42;
Simplify[x + y, TransformationFunctions -> {tfConst}]   (* ==> 42 (!!!) *)
```

Com `42` como único candidato a pontuação interna o escolheu sobre `x + y`: pipeline confirmado. E
`Automatic` é **substituído**, não acrescido:

```mathematica
Simplify[(x + y)*(x - y), TransformationFunctions -> {Expand}]    (* x^2 - y^2       *)
Simplify[(x + y)*(x - y), TransformationFunctions -> {Identity}]  (* (x - y)*(x + y) *)
Simplify[(x + y)*(x - y), TransformationFunctions -> {}]          (* (x - y)*(x + y) *)
```

Leitura atenta: com `{}` (nenhuma transformação!) a saída ainda vem **reordenada** — existe uma
**canonicalização embutida** independente das transformações fornecidas. Geração e pontuação são estágios
independentes (experimento mais elegante do lote):

```mathematica
tfLogSplit[e_] := e /. Log[a_*b_] :> Log[a] + Log[b];
Simplify[Log[a b], TransformationFunctions -> {Automatic, tfLogSplit}]
(* Log[a*b]  <- a regra GENEROU Log[a]+Log[b], mas a cf default REJEITOU *)
Simplify[Log[a b], TransformationFunctions -> {Automatic, tfLogSplit},
   ComplexityFunction -> (LeafCount[#] - 4 Count[#, _Plus, {0, Infinity}] &)]
(* Log[a] + Log[b]  <- com cf premiando Plus, o candidato vence *)
```

Transformações customizadas acrescentam candidatos reais; quem decide é a cf. Vale também para regras
"matematicamente falsas" fora de ramo — sozinhas não espalham, como desejável. Recursão em heads
arbitrários verificada: `f[(x + y)*(x - y)]` → `f[x^2 - y^2]` (atenção: **dentro** de um head arbitrário o
padrão expande, diferente do caso top-level, que mantém o produto). Valores **inválidos**: `"abc"`,
`{5}`, `{}`, `True`, `False` são **aceitos silenciosamente** e não acrescentam nada ao pool; a forma
escalar sem lista (`-> Expand`) também funciona.

### Trig — padrão `True`

Controla as transformações trigonométricas do pool; caso em que `Simplify` tem saída **realmente
diferente** conforme o booleano:

```mathematica
Simplify[Cos[x]^2 - Sin[x]^2]                       (* Cos[2*x] *)
Simplify[Cos[x]^2 - Sin[x]^2, Trig -> False]        (* Cos[x]^2 - Sin[x]^2  <- BLOQUEADO *)
Simplify[(1 - Cos[2 x])/Sin[x]^2]                   (* 2 *)
Simplify[(1 - Cos[2 x])/Sin[x]^2, Trig -> False]    (* -((-1 + Cos[2*x])*Csc[x]^2) *)
Simplify[Sin[x]^2 + Cos[x]^2 == 1, Trig -> False]   (* Cos[x]^2 + Sin[x]^2 == 1  <- NAO vira True! *)
Simplify[Cosh[x]^2 + Sinh[x]^2]                     (* Cosh[2*x] *)
```

O penúltimo é a armadilha clássica: com `Trig -> False` a identidade pitagórica não fecha e a equação
lógica volta não decidida — um `SetOptions[Simplify, Trig -> False]` global quebra provas `== 1`
silenciosamente. Valores **inválidos**:

```mathematica
Simplify[Sin[x], Trig -> "yes"]
(* Simplify::opttf: Value of option Trig -> yes should be True or False.  ==> DESAVALIDO *)
Simplify[Sin[x], Trig -> 1]
(* Simplify::opttf: Value of option Trig -> 1 should be True or False.  ==> DESAVALIDO *)
Simplify[x + y, Trig -> Automatic]
(* Simplify::opttf: Value of option Trig -> Automatic should be True or False. *)
```

Note que `1` é rejeitado embora truthy em muitos contextos: exige-se `True`/`False` literal.

### Tabela consolidada das mensagens (textos copiados do kernel)

| tag | texto exato | gatilho |
|---|---|---|
| `::optx` | `Unknown option Foo in Simplify[x + y, Foo -> 1].` | `Foo -> 1`; `Method -> "MonteCarlo"` |
| `::nonopt` | `Options expected (instead of x > 0) beyond position 2 in ... An option must be a rule or a list of rules.` | condição solta após opção |
| `::timc` | `Number of seconds 0 is not a positive machine-sized number or Infinity.` | `TimeConstraint -> 0` |
| `::timl` | `Number of seconds ten is too large.` | `TimeConstraint -> "ten"` |
| `::time` | `Time spent on a transformation exceeded 0.001 seconds, and the transformation was aborted. Increasing the value of TimeConstraint option may improve the result of simplification.` | orçamento estourado |
| `::opttf` | `Value of option Trig -> yes should be True or False.` | `Trig -> "yes"`, `-> 1`, `-> Automatic` |
| `::cfn` | `The cost function 5 does not evaluate to a real number at x + y.` | cf não-numérica |
| `::bass` | `3 is not a well-formed assumption.` | elemento não-boleano em lista |
| `::fas` | `Warning: one or more assumptions evaluated to False.` | hipótese avaliou `False` |
| `::cas` | `Warning: contradictory assumption(s) x > 0 && x < 0 encountered.` | hipóteses inconsistentes |

Silenciosos: `ExcludedForms` mal tipado, `TransformationFunctions` mal tipado, `TimeConstraint` negativo,
hipótese não-reconhecível (`x + y`).

---

## Mecanismo interno

### Estágio 1 — geração

```mathematica
$clog = {};
cfLog[e_] := (AppendTo[$clog, e]; LeafCount[e]);
$clog = {};
res = Simplify[(x + y)*(x - y), ComplexityFunction -> cfLog];
Length[$clog]     (* 49 invocações *)
DeleteDuplicates[Map[ToString[#, InputForm] &, $clog]]
(* {"(x - y)*(x + y)", "x^2 - y^2", "x - y", "-y", "x + y"} *)
$clog = {}; Simplify[Sin[x]^2 + Cos[x]^2, ComplexityFunction -> cfLog]  (* 9 invocações -> 1 *)
```

Detalhe forense: entre os 49 registros há fragmentos **não equivalentes** à expressão original (`-y`, `x`),
refleto da normalização interna termo-a-termo, não de planos de reescrita top-level. Com
`TransformationFunctions -> {Identity}` o logger ainda registra `x`, `-y`, `-1`, `y` para `x - y`.

### Estágio 2 — pontuação

| experimento | padrão | cf custom | conclusão |
|---|---|---|---|
| `(1 + x)*(2 + y)` | `(1 + x)*(2 + y)` | punir `Times` → `2 + 2*x + y + x*y` | cf escolhe entre formas já existentes |
| `Log[a b]` + `tfLogSplit` | `Log[a*b]` | premiar `Plus` → `Log[a] + Log[b]` | cf decide sobre TF custom |
| `x - y` + cf premia `-y` | `x - y` | `x - y` | cf não força resultado inválido |
| `ComplexityFunction -> 5` | — | `x + y` + `::cfn` | fallback seguro |

Corolário: **para mudar o resultado, puna a cabeça da forma indesejada**, pois a alternativa provavelmente
já está no pool.

### Estágio 3 — seleção, canonicalização e orçamento

O vencedor minimiza a pontuação **entre candidatos top-level legítimos**: nenhuma cf testada fez
`Simplify[x - y]` devolver `-y`, `x` ou `1`, mesmo com custo zero nesses fragmentos — é isso que torna
`Simplify` utilizável em produção. Antes e depois da busca há normalização canônica irreversível pelo
usuário: mesmo com `TransformationFunctions -> {}`, `(x + y)*(x - y)` sai como `(x - y)*(x + y)`; preserve
a forma literal com `HoldForm`/`Inactive`. Quanto ao orçamento: `TimeConstraint` vale **por
transformação**, logo (a) estourar emite `::time` e aborta só aquela transformação, (b) o processo continua
e devolve o melhor candidato completo, (c) expressões cujo trabalho total cabe no orçamento terminam
idênticas com `Infinity`. Medição: `Simplify[Integrate[(x^2+1)^20/(x^4+1)^5, x]]` leva ~0,16 s e devolve
`LeafCount` 223; com `TimeConstraint -> 0.001` o mesmo 223 é devolvido apesar de vários avisos `::time`.

---

## Exemplos verificados

Todos executados no kernel 12.3.0; saídas em `InputForm`.

### 1 — Cancelamento racional / prefere forma fatoreda / fatoração inversa
```mathematica
Simplify[(x^3 - x)/(x^2 - 1)]     (* x *)
Simplify[(x + y)*(x - y)]         (* (x - y)*(x + y) — permanece PRODUTO, reordenado *)
Simplify[x^2 + 2*x + 1]           (* (1 + x)^2 — Simplify FATORA polinômios *)
```

### 2 — Identidade pitagórica e relações fundamentais
```mathematica
Simplify[Sin[x]^2 + Cos[x]^2]     (* 1 *)
Simplify[Sec[x]^2 - Tan[x]^2]     (* 1 *)
Simplify[Sin[x]/Cos[x]]           (* Tan[x] *)
```

### 3 — Arco duplo a partir de quadrados (com e sem Trig)
```mathematica
Simplify[Cos[x]^2 - Sin[x]^2]                     (* Cos[2*x] *)
Simplify[Cos[x]^2 - Sin[x]^2, Trig -> False]      (* Cos[x]^2 - Sin[x]^2 *)
```

### 4 — Identity trig que só fecha com Trig -> True
```mathematica
Simplify[(1 - Cos[2 x])/Sin[x]^2]                 (* 2 *)
Simplify[(1 - Cos[2 x])/Sin[x]^2, Trig -> False]  (* -((-1 + Cos[2*x])*Csc[x]^2) *)
Simplify[Cosh[x]^2 + Sinh[x]^2]                   (* Cosh[2*x] *)
```

### 5 — As portas das hipóteses
```mathematica
Simplify[Sqrt[x^2]]                       (* Sqrt[x^2] *)
Simplify[Sqrt[x^2], x > 0]                (* x *)
Simplify[Sqrt[x^2], Element[x, Reals]]    (* Abs[x] *)
Simplify[Sqrt[x^2], x < 0]                (* -x *)
```

### 6 — Abs sob hipóteses: onde Refine ganha de Simplify
```mathematica
Simplify[Abs[x], x < 0]     (* Abs[x]   <- INALTERADO! *)
FullSimplify[Abs[x], x < 0] (* Abs[x]   <- idem *)
Refine[Abs[x], x < 0]       (* -x       <- CORRETO *)
```

### 7 — Proposições lógicas viram True
```mathematica
Simplify[Sin[x]/Cos[x] == Tan[x]]                 (* True *)
Simplify[Abs[x]^2 == x^2, Element[x, Reals]]      (* True *)
Simplify[Min[x, y] == (x + y - Abs[x - y])/2]     (* True *)
Simplify[x/y > 0, {x > 0, y > 0}]                 (* True *)
Simplify[(x^2 - 1)/(x - 1) == x + 1]              (* True *)
```

### 8 — Exponencial e Log conservador
```mathematica
Simplify[E^(a + b)/E^a]                     (* E^b *)
Simplify[Log[a b]/Log[a]]                   (* Log[a*b]/Log[a] *)
Simplify[Log[a b], {a > 0, b > 0}]          (* Log[a*b] — continua! *)
Simplify[Log[Sqrt[x^2]], Element[x, Reals]] (* Log[x^2]/2 *)
Simplify[Log[E^x], Element[x, Reals]]       (* x *)
```

### 9 — Raízes e produtos sob positividade
```mathematica
Simplify[Sqrt[x^2], x >= 0]                       (* x *)
Simplify[Sqrt[x^2*y^2], {x >= 0, y >= 0}]         (* x*y *)
Simplify[Sqrt[a b], {a >= 0, b >= 0}]             (* Sqrt[a*b] — nao splita! *)
```

### 10 — Constantes famosas por serem difíceis: Zeta e Gamma
```mathematica
Simplify[Zeta[2]]        (* Pi^2/6 *)
Simplify[Zeta[0]]        (* -(1/2) *)
Simplify[Zeta[-1]]       (* -(1/12) *)
Simplify[Gamma[1/2]]     (* Sqrt[Pi] *)
Simplify[Gamma[-(1/2)]]  (* -2*Sqrt[Pi] *)
Simplify[Gamma[n + 1]]   (* Gamma[1 + n] — NAO vira n!, nem com FullSimplify *)
```

### 11 — BesselJ: valores especiais fecham, identidades paramétricas não
```mathematica
Simplify[BesselJ[1/2, x]]    (* (Sqrt[2/Pi]*Sin[x])/Sqrt[x] — radiciais *)
Simplify[BesselJ[-1/2, x]]   (* (Sqrt[2/Pi]*Cos[x])/Sqrt[x] *)
Simplify[BesselJ[-n, x] - (-1)^n BesselJ[n, x], Element[n, Integers]]
(* BesselJ[-n, x] + (-1)^(1 + n)*BesselJ[n, x] — NAO zerou; FullSimplify tambem nao *)
```
Workaround: usar a identidade como `TransformationFunction` ou aplicar `FunctionExpand`.

### 12 — BesselJ vs forma radical: a hipótese faz toda a diferença
```mathematica
Simplify[BesselJ[1/2, x] - Sqrt[2/(Pi x)]*Sin[x]]
(* (Sqrt[2/Pi]*(1 - Sqrt[x^(-1)]*Sqrt[x])*Sin[x])/Sqrt[x]  — PIOR que a entrada! *)
Simplify[BesselJ[1/2, x] - Sqrt[2/(Pi x)]*Sin[x], x > 0]   (* 0 *)
```
`Element[x, Positive]` **não** funcionou (devolveu forma não-zero): use `x > 0` explícito.

### 13 — Estruturas recursivas e numérica
```mathematica
Simplify[{(x + y)*(x - y), Sin[x]^2 + Cos[x]^2}]   (* {(x - y)*(x + y), 1} *)
Simplify[{{a + b, 2 + 3}, {Sqrt[4]}}]              (* {{a + b, 5}, {2}} *)
Simplify[f[(x + y)*(x - y)]]                       (* f[x^2 - y^2] — dentro de head o padrão EXPANDE! *)
Simplify[0.30000000000000004 + 0.1]                (* 0.4 *)
Simplify[(1 + I)^8]                               (* 16 *)
Simplify[Sqrt[-4]]                                (* 2*I *)
Simplify[Exp[I Pi]]                               (* -1 *)
```

### 14 — Saídas de cálculo já vêm simplificadas
```mathematica
Simplify[Integrate[Sin[x]^2, {x, 0, Pi}]]        (* Pi/2 *)
Simplify[Limit[(1 + 1/n)^n, n -> Infinity]]      (* E *)
Simplify[Sum[k^2, {k, 1, n}]]                    (* (n*(1 + n)*(1 + 2*n))/6 *)
Simplify[Sum[1/(k*(k + 1)), {k, 1, n}]]          (* 1 - (1 + n)^(-1) *)
Simplify[Product[k, {k, 1, n}]]                  (* n! *)
Simplify[Solve[x^2 - 5 x + 6 == 0, x]]           (* {{x -> 2}, {x -> 3}} *)
Simplify[D[Sin[x^2], x]]                         (* 2*x*Cos[x^2] *)
```

### 15 — Quantificadores NÃO são tratados pelo Simplify
```mathematica
Simplify[ForAll[{x}, Element[x, Reals], x^2 >= 0]]  (* ForAll[...] — inalterado *)
Simplify[Exists[{x}, x^2 == 2]]                     (* Exists[...] — inalterado *)
Simplify[Element[n, Integers], Element[n, Integers]]  (* True — corpo atomico sim *)
```
Use `Resolve`/`Reduce`.

### 16 — Piecewise / If resolvidos por hipóteses
```mathematica
Simplify[If[x > 0, 1, -1], x < 0]                      (* -1 *)
Simplify[Piecewise[{{1, x > 0}}, -1], x < 0]           (* -1 *)
Simplify[Floor[x] + Ceiling[x], Element[x, Integers]]  (* 2*x *)
Simplify[Mod[n + 2, 2], Element[n, Integers]]          (* Mod[n, 2] *)
Simplify[Reduce[x^2 == 1 && x > 0, x]]                 (* x == 1 *)
```

### 17 — O experimento-chave do mecanismo
```mathematica
tfConst[_] := 42;
Simplify[x + y, TransformationFunctions -> {tfConst}]   (* ==> 42 *)
```

### 18 — Partes real e imaginária sob Reals
```mathematica
Simplify[Conjugate[x + I y], Element[{x, y}, Reals]]  (* x - I*y *)
Simplify[Re[x + I y], Element[{x, y}, Reals]]         (* x *)
Simplify[Abs[z]^2, Element[z, Reals]]                 (* z^2 *)
```

---

## Simplify vs FullSimplify vs Refine vs ExpandAll vs Together

As **cinco** funções foram executadas sobre os **mesmos inputs** num único script e comparadas com `===`.
"inalt." = devolve a entrada.

| # | input | Simplify | FullSimp. | Refine | ExpandAll | Together |
|---|---|---|---|---|---|---|
| 1 | `(x - y)*(x + y)` | inalt. | inalt. | inalt. | **`x^2 - y^2`** | inalt. |
| 2 | `(x^3 - x)/(x^2 - 1)` | **`x`** | **`x`** | inalt. | `-(x/(-1+x^2)) + x^3/(-1+x^2)` | **`x`** |
| 3 | `Cos[x]^2 + Sin[x]^2` | **`1`** | **`1`** | inalt. | inalt. | inalt. |
| 4 | `Sqrt[x^2]` | inalt. | inalt. | inalt. | inalt. | inalt. |
| 5 | `Log[a*b]/Log[a]` | inalt. | inalt. | inalt. | inalt. | inalt. |
| 6 | `E^(a + b)/E^a` | **`E^b`** | **`E^b`** | **`E^b`** | **`E^b`** | **`E^b`** |
| 7 | `1/x + 1/y` | inalt. | inalt. | inalt. | inalt. | **`(x + y)/(x*y)`** |
| 8 | `Sin[3 x]/Sin[x]` | `Csc[x]*Sin[3*x]` | idem | idem | idem | idem |
| 9 | `Gamma[1/2]` | **`Sqrt[Pi]`** | **`Sqrt[Pi]`** | **`Sqrt[Pi]`** | **`Sqrt[Pi]`** | **`Sqrt[Pi]`** |
| 10 | `Zeta[2]` | **`Pi^2/6`** | idem | idem | idem | idem |
| 11 | `BesselJ[1/2, x]` | `(Sqrt[2/Pi]*Sin[x])/Sqrt[x]` | idem | idem | idem | idem |
| 12 | `Integrate[x/(1+x^2)^2, x]` | `-1/2*1/(1+x^2)` | idem | idem | `-(2 + 2*x^2)^(-1)` | `-1/2*1/(1+x^2)` |
| 13 | `Sum[k, {k, 1, n}]` | `(n*(1+n))/2` | idem | idem | `n/2 + n^2/2` | `(n*(1+n))/2` |
| 14 | `Limit[(1+1/n)^n, n->Inf.]` | **`E`** | **`E`** | **`E`** | **`E`** | **`E`** |
| 15 | `(1+x)^5/(1+x)^3` | **`(1+x)^2`** | idem | inalt. | `1 + 2*x + x^2` | `(1+x)^2` |
| 16 | `Cos[x]^2 - Sin[x]^2` | **`Cos[2*x]`** | **`Cos[2*x]`** | inalt. | inalt. | inalt. |
| 17 | `(1-Cos[2 x])/Sin[x]^2` | **`2`** | **`2`** | inalt. | `Csc[x]^2 - Cos[2*x]*Csc[x]^2` | `-((-1+Cos[2*x])*Csc[x]^2)` |
| 18 | `ArcTan[x] + ArcCot[x]`, `Abs[x]`, `Surd[x^6, 6]` | inalt. | inalt. | inalt. | inalt. | inalt. |

Leitura: **`ExpandAll` é o único** que expande produto (#1) e distribui sobre fração (#2, #12, #15);
**`Together` é o único** que coloca #7 sobre denominador comum; **`Refine` sem hipóteses é quase sempre
identidade** (só atua com conditions); **`Simplify` e `FullSimplify` coincidem em todas as linhas**. As
diferenças reais existem, mas são raras e específicas:

| input | Simplify | FullSimplify |
|---|---|---|
| `Sqrt[3 + 2*Sqrt[2]]` | `Sqrt[3 + 2*Sqrt[2]]` | **`1 + Sqrt[2]`** |
| `Sqrt[9 - 4*Sqrt[5]]` | `Sqrt[9 - 4*Sqrt[5]]` | **`-2 + Sqrt[5]`** |
| `Sqrt[7 + 2*Sqrt[6]]` | `Sqrt[7 + 2*Sqrt[6]]` | **`1 + Sqrt[6]`** |
| `Surd[x^3, 3]` + `Element[x, Reals]` | `Surd[x^3, 3]` | **`x`** |
| `Integrate[(x^2+1)^20/(x^4+1)^5, x]` | `LeafCount` 223 | `LeafCount` **205** |

Regra prática: radicais aninhados ou `Surd` com domínio real → `FullSimplify`. Nos demais casos os dois
coincidem e `Simplify` é mais barato — o que importa dentro de `Table`/`Map` em malhas grandes.

### Onde Refine vence Simplify (e vice-versa)

| input + hipóteses | Simplify | Refine |
|---|---|---|
| `Abs[x]`, `x < 0` | `Abs[x]` | **`-x`** |
| `Abs[x] + Abs[y]`, `{x < 0, y > 0}` | **`y + Abs[x]`** (incompleto) | **`-x + y`** |
| `Sqrt[x^2]`, `x < 0` | `-x` | `-x` |
| `Surd[x^3, 3]`, `Element[x, Reals]` | `Surd[x^3, 3]` | `Surd[x^3, 3]` (FS daria `x`) |
| `Log[a b]`, `{a > 0, b > 0}` | `Log[a*b]` | `Log[a*b]` |

`Refine` tem `TimeConstraint -> 30` (contra 300) e mensagem análoga própria:
`Refine[Sqrt[x^2], TimeConstraint -> 0]` → `Refine::timc: Number of seconds 0 is not a positive
machine-sized number or Infinity.`

---

## Peculiaridades e armadilhas

1. **`Abs` com hipótese negativa é ENGOLIDO.** `Simplify[Abs[x], x < 0]` → `Abs[x]`, e `FullSimplify` faz
   o mesmo; só `Refine` devolve `-x`. Pior, composto: `Simplify[Abs[x] + Abs[y], {x < 0, y > 0}]` →
   `y + Abs[x]`. Inconsistência específica de `Abs`: `Simplify[Sqrt[x^2], x < 0]` → `-x` funciona. Use
   `Refine` ou `TransformationFunctions`.

2. **"Simplificado" ≠ "expandido".** O padrão mantém/produz formas fatoredas (exemplos 1 e 3). Expansão
   determinística: `Expand`/`ExpandAll`; via `Simplify`, puna a cabeça com
   `ComplexityFunction -> (LeafCount[#] + If[Head[#] === Times, 100, 0] &)`.

3. **`Method` não existe.** Qualquer `Method -> ...` cai em `Simplify::optx` e desavalia. O controle fino é
   só pelas seis opções tabeladas.

4. **Três famílias de valores inválidos, três gravidades.** (a) *Desavalizam*: `Trig` não-boleano
   (`::opttf`), `TimeConstraint -> 0` (`::timc`), `TimeConstraint` não-numérico (`::timl`), nome de opção
   errado (`::optx`), condição solta após opção (`::nonopt`). (b) *Engolidas em silêncio*:
   `ExcludedForms -> 5`, `TransformationFunctions -> "abc"` ou `-> {5}`, `TimeConstraint -> -5`, hipótese
   não-reconhecível. (c) *Degradam com aviso*: cf não-numérica (`::cfn`).

5. **`$Assumptions` vaza e contamina.** Lida com `:>` no momento do uso; `$Assumptions = x > 0;` altera
   TODAS as chamadas subsequentes de `Simplify`, `FullSimplify`, `Refine`, `Integrate`, `Limit`. Restaure
   com `$Assumptions = True;` (verificado: depois disso `Simplify[Sqrt[x^2]]` volta a `Sqrt[x^2]`) ou use
   `Assuming[...]`/hipótese posicional.

6. **`ExcludedForms` pode bloquear o resultado inteiro.** `ExcludedForms -> (_Plus | _Power | _Integer)`
   sobre `Sin[x]^2 + Cos[x]^2` devolve a entrada, pois o vencedor `1` caseja com `_Integer`.

7. **Duas escritas de domínio têm poder diferente.** Em BesselJ: `Element[x, Positive]` **não** fecha a
   igualdade, enquanto `x > 0` fecha em `0`. Prefira desigualdades explícitas.

8. **Listas de valores ≠ intervalo.** `Element[x, {-Pi/2, Pi/2}]` = "x pertence ao conjunto de dois
   pontos"; por isso `Simplify[ArcSin[Sin[x]], Element[x, {-Pi/2, Pi/2}]]` fica inalterado e
   `Simplify[Cos[ArcSin[x]], Element[x, {-1, 1}]]` → `Sqrt[1 - x^2]`. Escreva `-Pi/2 <= x <= Pi/2`, aí
   devolve `x`.

9. **Quantificadores são território de `Resolve`.** `ForAll`/`Exists` passam intactos; só o corpo atômico é
   avaliado.

10. **Canonicalização embutida é irreversível.** Mesmo `TransformationFunctions -> {}` reordena
    `(x + y)*(x - y)` → `(x - y)*(x + y)`.

11. **Identidades paramétricas de funções especiais podem ser impassáveis.**
    `Simplify[BesselJ[-n, x] - (-1)^n BesselJ[n, x], Element[n, Integers]]` não zero, nem `FullSimplify`;
    idem `BesselY`.

12. **`Simplify` pode PIORAR superficialmente.** O caso BesselJ do exemplo 12 devolve expressão com
    `LeafCount` maior que a entrada. Compare `LeafCount` antes/depois em código automático; nunca assuma
    monotonicidade.

13. **Logs poluídos em batch.** Cf defeituosa emite `::cfn` por candidato e `General::stop` suprime o resto
    — você vê 3–5 avisos e acha que acabou. Use `Quiet` ou garde `NumericQ` na cf.

14. **`TimeConstraint` não controla resultado** (saída idêntica com `0.00001` e `Infinity` em seis
    expressões difíceis). Use como trava anti-hang.

15. **Hipóteses contraditórias desativam a busca na prática** (`::cas`):
    `Simplify[Sqrt[x^2], {x > 0, x < 0}]` → `Sqrt[x^2]`. Sintoma típico: "nada simplifica".

16. **Equações lógicas são decididas, não reescritas.** `Sin[x]^2 + Cos[x]^2 == 1` → `True`, mas com
    `Trig -> False` volta como `Cos[x]^2 + Sin[x]^2 == 1`.

17. **Sintaxe: colchetes sempre.** Em `wolframscript -file`, chamadas com parênteses e tuplas `(a, b)` são
    rejeitadas com `ToExpression::sntx`; use `f[x]` e listas `{...}`. Idem `StringTake[s, {m, n}]`.

18. **Profundidade muda o resultado.** O mesmo produto interno é tratado de formas diferentes conforme o
    head: `Simplify[f[(x + y)*(x - y)]]` → `f[x^2 - y^2]` (**expandido**), mas
    `Simplify[Sin[(x + y)*(x - y)]]` → `Sin[(x - y)*(x + y)]` e
    `Simplify[{(x + y)*(x - y)}]` → `{(x - y)*(x + y)}` (preservado). Não assuma política uniforme nos
    ramos da árvore.

---

## Funcoes relacionadas

Existência confirmada por `MemberQ[Names["System`*"], "<nome>"]` (todos `True` neste kernel): `FullSimplify`,
`Refine`, `Expand`, `ExpandAll`, `Together`, `Apart`, `Cancel`, `Collect`, `Factor`, `TrigExpand`,
`TrigReduce`, `TrigToExp`, `PowerExpand`, `ComplexExpand`, `FunctionExpand`, `RootReduce`, `Normal`,
`PossibleZeroQ`.

- **`FullSimplify`** — mesmo motor, biblioteca ampliada, `TimeConstraint -> Infinity`; estritamente mais
  capaz (denesting de radicais, `Surd` sob reals). Use quando `Simplify` falhar.
- **`Refine`** — só hipóteses, sem busca; `{Assumptions :> $Assumptions, TimeConstraint -> 30}`. Mais barato
  e, para `Abs` condicionado, MAIS correto que `Simplify`.
- **`Expand` / `ExpandAll`** — `{Modulus -> 0, Trig -> False}`; únicas que garantem forma expandida.
  **`Together`** — `{Extension -> None, Modulus -> 0, Trig -> False}`; denominador comum.
- **`Apart`, `Cancel`, `Collect`, `Factor`, `FactorTerms`, `FactorList`** — decomposições algébricas
  controladas, sem heurística de custo.
- **`TrigExpand`, `TrigReduce`, `TrigToExp`, `ExpToTrig`** — porta de entrada para o que `Trig -> True/False`
  controla dentro de `Simplify`. **`PowerExpand`** assume ramos principais sem discussão (oposto filosófico
  de `Simplify`). **`ComplexExpand`, `FunctionExpand`** separam partes real/imaginária e expandem funções
  especiais — úteis como `TransformationFunctions`.
- **`RootReduce`, `ToNumberField`, `MinimalPolynomial`** — caminho correto para números algébricos aninhados.
  **`Resolve`, `Reduce`, `FindInstance`, `GenericProve`** — território dos quantificadores.
- **`PossibleZeroQ`** — responda "isso é zero?" numericamente quando `Simplify` não decide. **`Assuming`** —
  escopo léxico para hipóteses, preferível a setar `$Assumptions` globalmente.
- **`Internal`*Simplif*`** — quatro símbolos internos correspondem em `Names`, mas não são API pública.