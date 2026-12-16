# BestCandidate — NÃO EXISTE no Wolfram Language 12.3 (documento definitivo)

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Este documento documenta a inexistência da função `BestCandidate` e mapeia, com experimentos executados no kernel, onde reside a funcionalidade correspondente ("escolher o melhor candidato entre formas alternativas") — isto é, o seletor interno de `Simplify`/`FullSimplify` operado via `ComplexityFunction`.

## O que faz

NADA — não há função `BestCandidate` no núcleo nem em pacotes carregados por padrão. Evidências executadas:

- `ValueQ[BestCandidate]` → **False**.
- `MemberQ[Names["System`*"], "BestCandidate"]` → **False** (varredura completa do namespace do núcleo).
- Ao referenciar o símbolo, ele nasce vazio no contexto do usuário: `Context[BestCandidate]` → `"Global`"`; `Attributes` → `{}`; `Messages`, `DownValues` → `{}` tudo vazio.
- Armadilha observada: um `Names["*Candidate*"]` executado APÓS qualquer referência ao nome reporta `{BestCandidate, CandidateForms}` — mas são apenas cascas Globais criadas pelas próprias referências do script. O teste honesto permanece `MemberQ[Names["System`*"], ...]`.

A operação que o nome sugere — "dada uma expressão, devolver a melhor forma entre um conjunto de candidatas" — existe DENTRO de `Simplify`: ele gera candidatos via `TransformationFunctions`, pontua cada um com a `ComplexityFunction` e retorna o argmin. Foi isso que provamos empiricamente (ver seção abaixo), incluindo o experimento em que uma transformação customizada devolvendo a constante `42` fez `Simplify[x+y]` retornar `42`.

## Sintaxe e tipos de argumentos

n/a. `BestCandidate[qualquer-coisa]` simplesmente ecoa a aplicação simbólica (`BestCandidate[x]` → `BestCandidate[x]`) sem erro algum — comportamento silencioso típico de símbolo fantasma. Se encontrar este nome em código legado, verifique a existência real antes de confiar.

## Opcoes

N/A (símbolo sem definições; `Options` trivialmente vazio).

## Evidencias executadas no kernel (log real)

```mathematica
ValueQ[BestCandidate]                          (* ==> False *)
MemberQ[Names["System`*"], "BestCandidate"]    (* ==> False *)
Context[BestCandidate]                         (* ==> "Global`"  (criado pela referência!) *)
Head[BestCandidate]                            (* ==> Symbol *)
Information[BestCandidate]
(* InformationData[<|ObjectType -> Symbol, Usage -> Global`BestCandidate,
   Documentation -> None, OwnValues -> None, DownValues -> None, ...,
   Attributes -> {}, FullName -> Global`BestCandidate|>] *)
Definition[BestCandidate]                      (* ==> Null (sem definições) *)
Messages[BestCandidate]                        (* ==> {} *)
```

O `InformationData` acima é a prova formal: símbolo do tipo Symbol, SEM documentação associada (`Documentation -> None`), sem valores, sem atributos. Não é built-in; é nada.

## Onde está a funcionalidade real: o seletor de Simplify (verificado)

Reconstrução empírica do pipeline "gerar → pontuar → escolher":

### 1. Geração de candidatos via TransformationFunctions

```mathematica
tfConst[_] := 42;
Simplify[x + y, TransformationFunctions -> {tfConst}]
(* ==> 42 *)
```

Interpretação inevitável: o único candidato produzido foi `42`; ele venceu a disputa porque a complexidade interna o julgou menor que `x + y`. Ou seja, "BestCandidate" == argmin sob a cf.

### 2. Pontuação via ComplexityFunction

```mathematica
Simplify[(x + y) (x - y), ComplexityFunction -> (LeafCount[#] &)]
(* ==> (x - y)*(x + y) *)
```

Se a cf falha em avaliar para algum candidato, mensagem REAL observada:

```
Simplify::cfn: The cost function ... does not evaluate to a real number at ...
```

e aquele candidato é abandonado sem derrubar a chamada.

### 3. Limites do mecanismo (testados)

- A cf NÃO cria formas novas: com penalização pesada de `Times`, `(1+x)(2+y)` permaneceu fatoredado. Para outras formas é preciso injetá-las como transformações: `TransformationFunctions -> {Automatic, Expand}` etc.
- `ExcludedForms -> _Times` manteve o produto intacto (padrão vetado na saída).
- `TimeConstraint -> 0` é rejeitado (`Simplify::timc`), não usado como "freeze"; freeze real = `TransformationFunctions -> {Identity}` (observado: resultado inalterado).

### Receita "BestCandidate" caseira (tijolos todos verificados como existentes)

```mathematica
bestForm[expr_] := MinimalBy[
  Union@Flatten[{expr, TrigExpand[expr], TrigReduce[expr],
     Expand[expr], Together[expr], Apart[expr]}],
  LeafCount]
```
Todas as funções usadas existem (`MemberQ[Names["System`*"], ...]` → True para cada uma). Para critérios pessoais, troque `LeafCount` pela sua medida (contagens de operadores, aparições de certos heads, etc.) — lembrando a lição do passo 2: a medida precisa devolver número REAL para toda candidata.

## Peculiaridades e armadilhas

1. **Função inexistente não alerta:** WL executa `BestCandidate[...]` como aplicação simbérica paciente. Erros de digitação/API errada só aparecem quando o resultado "não simplifica nada".
2. **ValueQ vs existência:** dois modos de engano demonstrados neste lote — `ValueQ[FactorComplete]` = False embora exista; `Names["*X*"]` encontra shells Globais embora não haja built-in. Só `MemberQ[Names["System`*"],...]` resolve de forma confiável.
3. **O "melhor" de Simplify é heurístico:** default prefere produtos fatoredados a somas expandidas ((x+y)(x-y) sobrevive como produto); "best" depende da métrica, não do bom gosto humano.
4. **cf deve ser total** (devolver número real sempre): candidatos onde ela falha geram `::cfn` e somem do concurso — resultados podem parecer arbitrários se sua cf tem buracos.

## Funcoes relacionadas (existência verificada via Names["System`*"])

- `Simplify`, `FullSimplify` → True; donos do pipeline de seleção.
- `Refine` → True; sem seleção de candidatos (só refinamento por hipóteses).
- `MinimalBy`, `MaximalBy`, `Ordering`, `LeafCount`, `ByteCount` → True; ferramentas de ranking para implementação própria.
- `TrigExpand`, `TrigReduce`, `Expand`, `Together`, `Apart`, `PowerExpand` → True; geradores manuais de candidaturas.
- `CandidateForms` → FALSE (inexistente; ver doc próprio).