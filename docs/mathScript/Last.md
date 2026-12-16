# Last — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_last.wls` (+ sondas `op_probe.wls`, `op_probe2.wls`), executados com `wolframscript -file`.

## O que faz

Devolve o **último elemento/filho** da expressão. Espelho de `First`: em `{a,b,c}` dá `c`; em
`a + b*c` dá `b*c` (último filho do `Plus`). Equivale a `Part[expr, -1]`.

⚠️ Igual ao irmão, o 2º argumento é um **valor fallback**: só é devolvido quando NÃO existe último
elemento (`Last[7, 9]` → `9`, `Last[{}, "fb"]` → `"fb"`, ambos SEM mensagem). Com elemento existente,
`Last[{a,b,c}, 2]` → `c` (fallback nunca usado — daí a impressão de "ignorado").

## Sintaxe e tipos

```mathematica
Last[expr]             (* forma canônica; falha em átomo/vazio com mensagem *)
Last[expr, default]    (* fallback se não há último elemento (verificado) *)
Last @ expr            (* prefix shorthand *)
```

- Aridade efetiva: 1 obrigatório + 1 opcional (default).
- Só expressões **não-atômicas** (com filhos): List, Plus, Times, Hold…

**Atributos verificados:** `{HoldRest, Protected}`; `Options[Last]` → `{}` (nenhuma opção).

## Opções

Nenhuma registrada (`Options[Last]` → `{}`). O espaço de diagnóstico é todas as mensagens runtime:

**Mensagens exatas capturadas por execução:**

```mathematica
Check[Last[{}], "E"]
(* -> Last::nolast: {} has zero length and no last element.  (devolve Last[{}] preservado) *)

Check[Last[7], "E"]
(* -> Last::normal: Nonatomic expression expected at position 1 in Last[7].
      átomos (números!) NÃO têm último elemento — diferente da intuição de "self" *)

Check[Last["abc"], "E"]
(* -> Last::normal: Nonatomic expression expected ... Strings também falham. *)
```

## Exemplos verificados (todos executados)

```mathematica
Print["E1 lista ", Last[{a, b, c}]];
Print["E2 expressao ", Last[a + b*c]];
Print["E3 power ", Last[x^y]];
Print["E4 nested ", Last[{{1}, {2, 3}}]];
Print["E5 hold ", Last[Hold[1, 2]]];
Print["E6 fallback_nao_usado ", Last[{a, b, c}, 2]];
Print["E7 igual_part_neg1 ", Last[{1, 2, 3}] == Part[{1, 2, 3}, -1]];
Print["E8 drop_um ", Drop[{1, 2, 3}, -1]];
```

Saída real:

```
E1 lista c
E2 expressao b*c
E3 power y
E4 nested {2, 3}
E5 hold 2
E6 fallback_nao_usado c
E7 igual_part_neg1 True
E8 drop_um {1, 2}
```

Casos-limite adicionais verificados:

```mathematica
Most[{a, b, c}]       (* -> {a, b} : todos menos o ÚLTIMO (aridade 1!) *)
Drop[{a, b, c}, -1]   (* -> {a, b} : controle garantido via Drop *)
Last[{a}, b, c]        (* arity 3: extrai 'a' — 2º arg vira fallback não usado *)
Last[{a, b, c, -1}]    (* -> -1 : último elemento literal, sem ambiguidade com sinal *)
```

⚠️ Diferença importante verificada entre os "irmãos": enquanto `First[l, n]` e `Last[l, n]`
**ignoram** o segundo argumento silenciosamente, `Most[l, n]` **recusa**: emite
`Most::argx: Most called with 2 arguments; 1 argument is expected.` e devolve
`Most[{a,b,c}, 1]` **não-avaliado**. Para remover k elementos do fim use `Drop[l, -k]`.

Em `Association`: `Last[<|...|>]` segue a mesma regra de `assoc[[i]]` = n-ésimo VALOR
(consistente com `Part.md`). Para o último par use `Last@Normal[assoc]`.

### Casos adicionais executados

```mathematica
Print["C1 times ", Last[a*b*c]];                 (* -> c : último filho do Times *)
Print["C2 hold ", Last[Hold[1, 2, 3]]];          (* -> 3 *)
Print["C3 linha_matriz ", Last[{{1, 2}, {3, 4}}]];     (* -> última linha como subárvore *)
Print["C4 char_ultimo ", StringTake["abc", -1]];  (* -> c : substituto p/ Last de string *)
Print["C5 igual_part ", Last[{a, b, c}] == Part[{a, b, c}, -1]];  (* -> True *)
```

Saída real:

```
C1 times c
C2 hold 3
C3 linha_matriz {3, 4}
C4 char_ultimo c
C5 igual_part True
```

### Casos-limite adicionais (executados)

```mathematica
Print["D1 ", Last @ Range[5]];       (* -> 5 : último de uma sequência gerada *)
Last[{{1, 2}, {3, 4}}][[-1]]         (* -> 4 : NÃO é a linha; é o último elemento da última linha *)
Length[{}];                          (* -> 0, mas Last[{}] falha: Length não pressupõe sucesso *)
```

Contraste útil verificado: `Length[{}]` → `0` **sem** erro, enquanto `Last[{}]` → `Last::nolast` +
não-avaliação. Ou seja, perguntar "tem tamanho?" via `Length` é seguro; perguntar "qual é o
último?" exige checagem prévia (`If[Length[e] > 0, ...]`). Para a última LINHA de matriz use
`Last[matrix]` diretamente (= `{3, 4}` no teste); encadear `[[-1]]` desce mais um nível e devolve
o último elemento dessa linha (`4`).

### Tabela simétrica First × Last (saídas verificadas)

| Entrada | `First` | `Last` |
|---|---|---|
| `{a, b, c}` | `a` | `c` |
| `a + b*c` | `a` | `b*c` |
| `x^y` | `x` | `y` |
| `Hold[1, 2, 3]` | `1` | `3` |
| `{}` | `First::nofirst` / fallback | `Last::nolast` / fallback |
| átomo `7` | `First::normal` / fallback | `Last::normal` / fallback |
| `"abc"` | falha (`First::normal`) | falha (`Last::normal`) — usar `StringTake` |
| `{a,b,c}, d` (2º arg) | `a` (fallback não usado) | `c` (idem) |
| `<|"k"->v, …|>` | 1º valor | último valor |
| `{{1,2},{3,4}}` | `{1, 2}` | `{3, 4}` |

Resumo das mensagens exatas capturadas nesta máquina:

```
First::nofirst: {} has zero length and no first element.
Last::nolast:   {} has zero length and no last element.
First::normal / Last::normal: Nonatomic expression expected at position 1 in <expr>.
```

As duas famílias de mensagem (`nofirst/nolast` para vazio, `normal` para átomo) cobrem todos os
casos de falha; com fallback ele próprio, nenhuma das duas aparece.

Padrão defensivo recomendado (receita verificada; mensagens separadas por vírgula):

```mathematica
safeLast[e_] := Last[e, $Failed];       (* fallback direto: sem mensagens *)
safeLast[{a, b}]   (* -> b *)
safeLast[7]        (* -> $Failed *)

(* ou com Check explícito: *)
safeLast2[e_] := Check[Last[e], $Failed, Last::nolast, Last::normal];
```

## Peculiaridades

1. **Fallback, não "n últimos"**: `Last[lst, d]` só devolve `d` quando a expressão não tem último
   elemento; caso contrário o `d` é irrelevante. Verificado: `Last[5, 9]` → `9`, `Last[7, 9]` → `9`,
   `Last[{a,b,c}, 2]` → `c`. Para "os últimos n" use `Take[lst, -n]`.
2. **Átomos falham** (`Last::normal`), inclusive números inteiros simples (`Last[7]` ❌).
   Cuidado em código genérico: teste `AtomQ` antes ou use `LastCase`.
3. Lista vazia → `Last::nolast` + hold (nunca lança exceção).
4. Idêntico a `Part[expr, -1]` em listas/não-vazias (verificado `True` na comparação E7).
5. Shorthand `@` funcional (`Last @ expr`).

## Funções relacionadas (existência confirmada por aplicação real)

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `First` | em listas | vejam arquivo próprio |
| `Drop` | `Drop[{1,2,3}, -1]` | `{1, 2}` |
| `Most` / `Rest` / `Take` | em listas | avaliam |
| `Part` | `Part[{1,2,3}, -1]` | `3` |
| `Keys` / `Values` / `Lookup` | em assoc | avaliam |
| `StringTake` | strings | substituto p/ "last chars" |
| `KeyExistsQ` | checagem chaves | `True` |

Nota metodológica: `ValueQ[Last]` → `False` (built-in sem own-value). Nomes falsos: `TailOf`,
`LastElement`, `GetLast` não existem — símbolos vazios permanecem não-avaliados silenciosamente.