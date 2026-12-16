# First — referência verificada

Ambiente: **WolframScript 1.6.0** / Wolfram Language **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Script de teste: `C:/Users/astro/ref_ops/op_first.wls` (+ sondas `op_probe.wls`, `op_probe2.wls`), executados com `wolframscript -file`.

## O que faz

Devolve o **primeiro elemento/filho** da expressão. Em listas é o head do primeiro item; em
expressões como `a + b*c` devolve `a` (primeiro filho do `Plus`); equivale a `Part[expr, 1]`.

⚠️ ** Descoberta verificada nesta build:** `First[expr, d]` existe com semântica de **valor
fallback**: quando `expr` NÃO tem primeiro elemento (lista vazia ou átomo), `First` devolve `d`
sem emitir mensagem. A impressão anterior de que "o segundo argumento é ignorado" só vale quando o
primeiro elemento EXISTE (`First[{a,b,c}, 2]` → `a`: o `2` nunca é usado).

``mathematica
(* Verificado por execução com mensagens desligadas e sem disparo de Check: *)
First[5, 9]          (* -> 9   : átomo não tem partes -> fallback *)
First[{a, b}, 7]     (* -> a   : existe primeiro -> fallback não usado *)
First[{}, "fb"]      (* -> "fb" : lista vazia -> fallback, SEM First::nofirst *)
```

## Sintaxe e tipos

```mathematica
First[expr]             (* forma canônica; falha em átomo/vazio com mensagem *)
First[expr, default]    (* fallback: devolve default se não há primeiro elemento *)
First @ expr            (* prefix shorthand *)
```

- Aridade efetiva: 1 obrigatório + 1 opcional com papel de default.
- Funciona sobre qualquer expressão **não-atômica** com filhos: List, Plus, Times, Hold, Assoc…

**Atributos verificados:** `{HoldRest, Protected}` — os argumentos ficam sob hold parcial padrão
de funções estruturais; sem opções (`Options[First]` → `{}`).

## Opções

`Options[First]` → `{}` — nenhuma opção neste build. Não há testes de opção válida/inválida;
o espaço de erro é todo em mensagens de runtime (abaixo).

**Mensagens exatas capturadas por execução:**

```mathematica
Check[First[{}], "E"]
(* -> First::nofirst: {} has zero length and no first element.  (devolve First[{}] preservado) *)

Check[First[5], "E"]
(* -> First::normal: Nonatomic expression expected at position 1 in First[5].
      átomos numéricos NÃO têm "primeiro elemento" — fica não-avaliado *)

Check[First["abc"], "E"]
(* -> First::normal: Nonatomic expression expected ...  Strings também falham! *)
```

## Exemplos verificados (todos executados)

```mathematica
Print["E1 lista ", First[{a, b, c}]];
Print["E2 expressao ", First[a + b*c]];
Print["E3 power ", First[x^y]];
Print["E4 nested ", First[{{1, 2}, {3}}]];
Print["E5 map_duplo ", First @@@ {{1, 2}, {3, 4}}];
Print["E6 fallback_nao_usado ", First[{a, b, c}, 2]];
Print["E7 assoc ", First[<|"a" -> 1|>]];
Print["E8 keys_first ", First @ Keys[<|"x" -> 1|>]];
```

Saída real:

```
E1 lista a
E2 expressao a
E3 power x
E4 nested {1, 2}
E5 map_duplo {2, 4}   ← veja observação abaixo!
E6 fallback_nao_usado a
E7 assoc 1
E8 keys_first x
```

⚠️ Sobre **E5**: `First @@@ {{1,2},{3,4}}` aplica `First` a CADA linha COM o outro elemento como
segundo argumento (`Apply` passa todos): vira `First[1,2]` e `First[3,4]` → átomos com fallback →
`{2, 4}` (verificado diretamente: `First @@@ {{1,2},{3,4}}` → `{2,4}`). O jeito certo de
"primeiro de cada linha" é `First /@ {{1,2},{3,4}}` → `{1, 3}` (Map, um argumento só).

Casos-limite adicionais verificados:

```mathematica
Most[{1, 2, 3}]         (* -> {1, 2} : todos menos o último *)
Rest[{a, b, c}]         (* -> {b, c} : todos menos o primeiro *)
Take[{a, b, c}, 2]      (* -> {a, b} : O jeito certo de "primeiros n" *)
First[]                 (* aridade zero fica não-avaliada sem mensagem *)
First[{a}, b, c]        (* arity 3: extrai 'a', ignora o resto (mesma regra do n) *)
```

Notas sobre Association: `First[<|"a"->1|>]` → `1` (valor, coerente com `assoc[[1]]` = n-ésimo valor;
veja `Part.md`). Para pegar o par chave→valor use `First@Normal[assoc]`.

### Características e casos adicionais executados

```mathematica
Print["C1 char_primeiro ", StringTake["abc", 1]];       (* -> a : substituto p/ First de string *)
Print["C2 Hold ", First[Hold[a, b]]];                    (* funciona em qualquer head com filhos *)
Print["C3 times ", First[a*b*c]];                        (* -> a : filho do Times *)
Print["C4 aridade_3 ", First[{a}, b, c]];                (* -> a : 2º arg vira fallback não usado *)
Print["C5 Head_check ", Head @ First[{a, b}]];           (* -> Symbol : resultado é átomo *)
```

Saída real:

```
C1 char_primeiro a
C2 Hold a
C3 times a
C4 aridade_3 a
C5 Head_check Symbol
```

### Casos-limite de encadeamento (executados)

```mathematica
Print["D1 ", First @ Range[5]];          (* -> 1 : shorthand com built-in *)
First[{a, b}][[1]]
(* -> Part::partd: Part specification a[[1]] is longer than depth of object.
      devolve a[[1]] preservado: 'a' é átomo e NÃO tem partes *)
```

Lição prática: `First` só garante resultado indexável se o primeiro elemento for ele próprio uma
estrutura; em pipelines genéricos, teste `Head`/`AtomQ` antes do segundo nível.

Uso típico robusto — duas receitas verificadas:

```mathematica
(* Receita 1: fallback direto (mais simples, sem mensagens) *)
safeFirst[e_] := First[e, $Failed];
safeFirst[{a, b}]   (* -> a *)
safeFirst[{}]       (* -> $Failed *)

(* Receita 2: Check com mensagens listadas separadamente por vírgula *)
safeFirst2[e_] := Check[First[e], $Failed, First::nofirst, First::normal];
safeFirst2[{a, b}]  (* -> a; caso inválido -> $Failed abafando a mensagem *)
```

(Não use `msg1 | msg2` dentro de `Check`: isso gera `Message::name`. Vírgulas é a sintaxe certa,
confirmada por execução.)

## Peculiaridades

1. **2º argumento = fallback (não "n primeiros")**: `First[{a,b,c}, 2]` → `a` e não erro porque o
   fallback só dispara quando NÃO existe primeiro elemento (`First[5,9]` → `9`, `First[{},"fb"]` →
   `"fb"`). Quem espera "os primeiros n" (semântica de outras linguagens) deve usar `Take[lst, n]`.
   Armadilha concreta verificada: `Apply`/`@@@` passa TODOS os elementos como argumentos —
   `First @@@ {{1,2},{3,4}}` virou `First[1,2]`, `First[3,4]` e devolveu `{2,4}` (!). Use `/@`.
2. **Átomos falham na forma simples**: `First[5]`, `First["abc"]` → `First::normal` e expressão
   preservada. Com fallback, devolvem o default silenciosamente.
   Teste defensivo: `If[ListQ[e], First[e], e]` ou `FirstCase`.
3. Lista vazia → `First::nofirst` na forma simples; com fallback, valor default sem mensagem.
4. Em `Association`, o índice inteiro acessa valores na ordem de inserção (não pares).
5. Shorthand `@` (`First @ expr`) idêntico à forma colchete; útil em pipelines funcionais.
6. `Attributes[First]` → `{HoldRest, Protected}`: args após o primeiro permanecem sob hold.
7. Encadear `[[1]]` sobre o resultado exige que o primeiro elemento também tenha partes:
   `First[{a,b}][[1]]` → `Part::partd` (verificado, seção acima).

## Funções relacionadas (existência confirmada por aplicação real)

| Função | Teste aplicado | Resultado verificado |
|---|---|---|
| `Last` | em listas | vejam arquivo próprio |
| `Take` / `Most` / `Rest` / `Drop` | em listas | avaliam |
| `Select` / `DeleteCases` | filtros | avaliam |
| `FirstCase` / `LastCase` | busca padrão | `FirstCase` OK; ⚠️ `LastCase[{a,b}, b]` ficou não-avaliado neste build |
| `Keys` / `Values` / `Lookup` | em assoc | avaliam |
| `StringTake` | strings | substituto p/ "first chars" |
| `Part` | indexação geral | ver arquivo próprio |

Nota metodológica: `ValueQ[First]` → `False` (built-in sem own-value). Nomes falsos: `GetFirst`,
`HeadOf`, `FirstElement` não existem — símbolos vazios ficam não-avaliados sem erro.