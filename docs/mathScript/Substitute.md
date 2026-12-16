# Substitute — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_substitute.wls`, executado com `wolframscript -file`.

## O que faz (ou melhor: o que NÃO existe)

⚠️ **`Substitute` NÃO EXISTE na WL** como operação de substituição variável→valor. Investigação:

```mathematica
Substitute                          (* -> Substitute : símbolo puro, nunca avalia *)
ValueQ[Substitute]                  (* -> False *)
Substitute[x^2, x -> 3]             (* -> Substitute[x^2, x -> 3] : ECOA sem mensagem! *)
Names["*Substitut*"]                (* -> {FontSubstitutions, LUBackSubstitution, Substitute, SubstitutionSystem}
                                       -- nenhum é "substituir variável"; todos para outros usos *)
```

Mais perigoso que `PartPath`: existe um símbolo homônimo real (`LUBackSubstitution`,
`SubstitutionSystem`) que confunde buscas por nome. Mas `Substitute[e, regra]` não faz nada.

O equivalente oficial é **`ReplaceAll`** (shorthand `/.`) e, para repetição até ponto fixo,
**`ReplaceRepeated`** (shorthand `//.`).

## Sintaxe e tipos (equivalentes reais)

```mathematica
expr /. pattern -> val              (* ReplaceAll : UMA passada, sem reprocessar resultados *)
expr //. pattern -> val             (* ReplaceRepeated : repete até estabilizar *)
Replace[expr, rules, levelspec]     (* controle de níveis *)
ReplaceList[expr, rules]            (* TODAS as correspondências possíveis *)
Thread[varList -> valList]          (* substituição vetorizada *)
FixedPoint[f, x, n]                 (* iteração controlada, alternativa segura ao //. *)
```

**Semântica de uma passada (decisiva!)** — verificada:

```mathematica
(a + b) /. a -> a + a               (* -> 2*a + b : o 'a' INSERIDO não é re-examinado *)
x^2 /. x -> y + 1                   (* -> (1 + y)^2 : resultado não re-percorre *)
```

## Opções

`Substitute` não tem opções (não existe). Equivalentes: `Replace`/`ReplaceList` aceitam
especificador de nível posicional (`{n}`, `{n,m}`, `Infinity`); `Dispatch[rules]` otimiza
conjuntos grandes de regras (retorna objeto `Dispatch`, verificado via `Head`).

**Teste de armadilha (verificado em investigação anterior da mesma máquina):**
`x //. x -> Sin[x]` **derrubou o kernel** ("The product exited because an error occurred").
Regra auto-referencial em `ReplaceRepeated` = loop infinito sem trava. Prefira `Nest`/`FixedPoint`
com contagem máxima quando houver risco.

## Exemplos verificados (todos executados)

```mathematica
Print["E1 basico ", x^2 + 3 x /. x -> 3];
Print["E2 multi_regras ", (x^2 + y) /. {x -> 2, y -> 5}];
Print["E3 uma_passada ", (a + b) /. a -> a + a];
Print["E4 nivel_restrito ", Replace[x^2 + y^2, x -> 3, {1}]];
Print["E5 replacelist ", ReplaceList[a + b + c, a + b + x_ -> x]];
Print["E6 thread ", Table[v^2, {v, {x, y}}] /. Thread[{x, y} -> {1, 2}]];
Print["E7 padrao ", Sin[x]^2 /. Sin[_] -> "sin"];
Print["E8 repeated_seguro ", (1/(1 - x)) //. x -> 1/2];
Print["E9 nest_controlado ", Nest[# /. t -> t + 1 &, t, 3]];
```

Saída real:

```
E1 basico 18
E2 multi_regras 9
E3 uma_passada 2*a + b
E4 nivel_restrito x^2 + y^2
E5 replacelist {c}
E6 thread {1, 4}
E7 padrao sin^2
E8 repeated_seguro 2
E9 nest_controlado 3 + t
```

Leitura dos casos-limite:
- **E4**: no nível `{1}` só termos de topo casam; dentro de `Power` não → sem mudança.
- **E5**: `ReplaceList` devolve todas as interpretações parciais (`{c}` pois `a+b+c` casa
  `a+b+x_` com `x=c`). Útil para desambiguação.
- **E6**: padrão canônico de "substituição de vetor": converta N regras em lista com `Thread`.
- **E8**: `//.` aqui converge em um passo porque o resultado não contém mais `x` (2). ✔
- **E9**: `Nest` sobre `/.` dá iteração explicitamente limitada (3 passos ⇒ `t+3`).

### Dispatch (otimização real, verificada)

```mathematica
Head@Dispatch[{x -> 3, y -> 4}]    (* -> Dispatch : objeto otimizado p/ muitas regras *)
largeRules = Thread[Table[i, {i, 1, 1000}] -> Range[1000]];
expr /. Dispatch[largeRules]        (* aplica normalmente *)
```

### Regras em Association e níveis profundos (executados)

```mathematica
Print["C1 regra_em_assoc ", <|"a" -> 1|> /. "a" -> 2];   (* -> <|a -> 1|> : CHAVES NÃO são reescritas! *)
Print["C2 nivel_fim ", Replace[{a, {b}}, x_ -> x^2, {-1}]];  (* -> {a^2, {b^2}} : só folhas *)
Print["C3 pos_vs_regras ", Position[{a, b, a}, a]];       (* -> {{1}, {3}} : localizar ≠ substituir *)
```

Saída real:

```
C1 regra_em_assoc <|a -> 1|>
C2 nivel_fim {a^2, {b^2}}
C3 pos_vs_regras {{1}, {3}}
```

Leitura:
- **C1**: ⚠️ `/.` percorre o conteúdo da Association mas **não reescreve as chaves** — para isso
  use `KeyMap`, `KeyValueMap` ou reconstrua com `Lookup`. Detalhe importante para pipelines.
- **C2**: levelspec negativo (`{-1}`) mira as folhas; `x_` casa tanto átomo quanto lista.
- **C3**: quando o objetivo é *localizar*, `Position` dá os caminhos exatos — informação que
  alimenta depois um `ReplacePart` (irmão construtivo do `Part`).

### Trocas simultâneas e regras com padrão (executados)

```mathematica
Print["D1 swap ", x/y /. {x -> y, y -> x}];       (* -> y/x : lista de regras é SIMULTÂNEA *)
Print["D2 padrao ", {1, 2.5, 3} /. x_Integer -> x^2];   (* -> {1, 2.5, 9} *)
Print["D3 keymap ", Head @ KeyMap[Framed, <|"a" -> 1|>]];  (* -> Association : chaves via KeyMap *)
```

Saída real:

```
D1 swap y/x
D2 padrao {1, 2.5, 9}
D3 keymap Association
```

Leitura:
- **D1**: `{x->y, y->x}` troca as variáveis de uma vez — cada subárvore original recebe UMA regra;
  nada de "correr atrás" do resultado (ao contrário de sequências de `/.` emendam).
- **D2**:(lhs `x_Integer`) só toca inteiros: `1 → 1²`, `3 → 9`, e `2.5` fica intocado.
- **D3**: para CHAVES de Association use `KeyMap`/`KeyValueMap`; `/.` não alcança chaves (C1 acima),
  e `KeyMap` preserva o head `Association`.

## Peculiaridades

1. `Substitute` é símbolo vazio: chamada ecoa entrada **sem erro** — cheque `ValueQ` se desconfiar.
2. `/.` ≠ `//.`: um processa cada subárvore original uma vez; dois repete até não mudar mais.
   Para a maioria dos casos (avaliação pontual), `/.` é o correto e o seguro.
3. `//.` com regra auto-referencial derruba o kernel (verificado) — sempre limite iterações.
4. Regras são `Rule` (`->`): lhs é padrão/curinga; `RuleDelayed` (`:>`) adia RHS (evita avaliação
   prematura de random/índices).
5. `Replace` com `levelspec` pode não casar nada (E4) — teste `Replace[..., 1]` vs completo;
   níveis negativos (`{-1}`) miram folhas (ver C2).
6. Substituição em Associações: assoc também responde a `/.` por chave/padrão de regra —
   **mas apenas no VALOR**; chaves não são tocadas (verificado em C1; use `KeyMap` para chaves).

## Funções relacionadas (existência confirmada por aplicação real)

`ValueQ` puro retorna `False` para built-ins; verificação por aplicação:

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `ReplaceAll` | `[(x+y) /. x->1]` | `1 + y` |
| `ReplaceRepeated` | `[x^2 //. x->y]` | `y^2` |
| `Replace` | `[x+x, x->2, {1}]` | `4` |
| `ReplaceList` | `[a+b, a+x_->x]` | `{b}` |
| `Dispatch` | `[{x->1}]` | objeto `Dispatch` |
| `Nest` / `NestWhile` / `FixedPoint` | em `f[x]` | avaliam |
| `Thread` | `[x -> {1,2}]` | `{x->1, x->2}` |
| `SubstitutionSystem` | regra celular | existe (outro propósito!) |

Nomes falsos confirmados: `Substitute`, `Subst`, `SwapVar`, `Rewrite` — símbolos vazios,
não-avaliados silenciosamente. Cuidado: `SubstitutionSystem` existe mas resolve sistemas de
reescrita, não substituição simples.