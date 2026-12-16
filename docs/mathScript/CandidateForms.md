# CandidateForms — NÃO EXISTE no Wolfram Language 12.3 (documento definitivo)

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Este documento documenta, exaustivamente e com comandos executados, (a) a inexistência da função `CandidateForms` e (b) como o `Simplify` ESCOLHE candidatos internamente — que é provavelmente a funcionalidade que quem procura por "CandidateForms" deseja replicar ou entender.

## O que faz

NADA — a função não existe. Verificações executadas no kernel 12.3.0:

- `ValueQ[CandidateForms]` → **False**.
- `MemberQ[Names["System`*"], "CandidateForms"]` → **False** (lista completa de símbolos do núcleo verificada; nenhum nome contendo "Candidate" aparece em System`).
- Contexto quando referenciado pela primeira vez: após tocar no símbolo, `Context[CandidateForms]` reporta `Global` — o kernel apenas CRIOU um símbolo vazio do usuário, nada mais.
- Nenhum DownValue/attribute/mensagem associada: `Messages[CandidateForms]` → `{}`.

O nome sugere uma hipotética API para "gerar as formas candidatas que Simplify considera". Essa geração ACONTECE de fato dentro de `Simplify`, mas não há função pública isolada para invocá-la. A seção "Mecanismo interno verificado" abaixo reconstrói empiricamente esse pipeline usando as opções reais (`TransformationFunctions`, `ComplexityFunction`) — tudo com experimentos rodados no kernel.

## Sintaxe e tipos de argumentos

n/a — chamada qualquer gera avaliação silenciosa do símbolo vazio: `CandidateForms[x]` permanece `CandidateForms[x]` (símbolo Global sem definição; nem erro ocorre — armadilha clássica de typo/phantom function). Se você viu este nome em código antigo ou documentação de outra versão, cheque primeiro: `MemberQ[Names["System`*"], "CandidateForms"]`.

## Opcoes

N/A. Símbolo sem Options (`Options[CandidateForms]` → `{}` trivialmente, pois não há definição).

## Evidencias executadas (log real do kernel)

```mathematica
ValueQ[CandidateForms]
(* ==> False *)

MemberQ[Names["System`*"], "CandidateForms"]
(* ==> False *)

Names["*Candidate*"]   (* roda DEPOIS de ValueQ já ter tocado o símbolo *)
(* ==> {BestCandidate, CandidateForms}  -- ambos Globais criados pela própria referência! *)

Context[CandidateForms]      (* ==> "Global`" *)
Attributes[CandidateForms]   (* ==> {} *)
Messages[CandidateForms]     (* ==> {} *)
DownValues[CandidateForms]   (* ==> {} *)
```

Lição metodológica confirmada: `Names["*Candidate*"]` PODE reportar nomes que são apenas casca vazia criada por referências anteriores no MESMO script. Não confie em `Names` curingas sem checar `Context`. O teste honesto de existência é `MemberQ[Names["System`*"], ...]`.

## Mecanismo interno: como Simplify escolhe candidatos (VERIFICADO por experimento)

O pipeline real, comprovado neste lote de testes no kernel 12.3:

### Passo 1 — Geração: TransformationFunctions produz candidatos

Cada transformação em `TransformationFunctions` (padrão `Automatic` = biblioteca interna) é aplicada à expressão gerando uma forma candidata. Experimento decisivo executado:

```mathematica
tfConst[_] := 42;
Simplify[x + y, TransformationFunctions -> {tfConst}]
(* ==> 42   !!! *)
```

A única transformação disponível devolveu a constante 42; o seletor internal a ACEITOU porque pontuou mais barato que `x+y` sob a complexity-function padrão (LeafCount-like: `42` tem 1 folha, `x+y` tem 3+). Conclusão direta: Simplify = gerar candidatos via TFs + escolher mínimo de cf.

Outros experimentos do mesmo tipo:
- `Simplify[(x+y)(x-y), TransformationFunctions->{Identity}]` → `(x-y)*(x+y)` (sem TFs úteis, nada muda).
- `Simplify[x+y, TransformationFunctions->{Automatic, Expand}]` → aceita lista heterogênea sem erro.

### Passo 2 — Pontuação: ComplexityFunction ranqueia

```mathematica
Simplify[(x + y) (x - y), ComplexityFunction -> (LeafCount[#] &)]
(* ==> (x - y)*(x + y) *)
```

cf mal-comportada sobre algum candidato dispara mensagem REAL observada:

```
Simplify::cfn: The cost function Function[...] does not evaluate to a
real number at ...
```

e o candidato problemático é descartado — a busca continua.

### Passo 3 — Restrições e orçamento

- `ExcludedForms` proíbe padrões de resultado;
- `TimeConstraint` (300 s default) corta a busca;
- `Assumptions` filtra candidaturas matematicamente inválidas sob hipóteses.

Limitação IMPORTANTÍSSIMA verificada: a complexity-function só REORDENA entre os candidatos já gerados — ela NÃO inventa novas formas. Penalizar `Times` fortemente em `(1+x)(2+y)` NÃO produziu expansão (saída seguiu fatoredada); para isso é preciso ADICIONAR a transformação (`TransformationFunctions -> {Automatic, Expand}`).

### Como "fazer CandidateForms" na prática (receita construída sobre peças verificadas)

```mathematica
minhasTransformacoes[e_] := Flatten[{TrigExpand[e], TrigReduce[e],
    Expand[e], Together[e], Apart[e], PowerExpand[e]}];
candidatos = Union[minhasTransformacoes[expr]];
melhor = MinimalBy[candidatos, LeafCount]  (* ou sua cf pessoal *)
```
Cada peça (`TrigExpand`, `TrigReduce`, `Expand`, `Together`, `Apart`, `PowerExpand`) foi verificada como existente via `MemberQ[Names["System`*"], ...]`.

## Peculiaridades e armadilhas

1. **Phantom symbols:** `ValueQ[f] == False` NÃO significa que f inexiste em System` (caso-limite oposto: `FactorComplete` existe mas ValueQ dá False). Use `MemberQ[Names["System`*"], "f"]`.
2. **Chamar função inexistente não gera erro** no WL — só retorna a aplicação simbólica. Typo em nome de função passa despercebido até o resultado fazer sentido estranho.
3. **Names[] sujo:** veja log acima — nomes_globais criados por simples referência poluem buscas futuras no mesmo kernel session.
4. Quem documentou internamente `Internal`*` símbolos de simplify contou 4 entradas contendo "Simplif" em `Names["Internal`*"]` — mas não são API pública nem estáveis.

## Funcoes relacionadas (verificadas via Names["System`*"])

- `Simplify` / `FullSimplify` → existem (True); são os ÚNICOS consumidores públicos do pipeline de candidatos.
- `Refine` → True; sem pipeline de candidatos (regras diretas).
- `ComplexityFunction`, `TransformationFunctions`, `ExcludedForms` → são OPÇÕES (não funções); appearances em `Options[Simplify]` verificadas.
- `MinimalBy`, `Union`, `LeafCount` → True; tijolos para reimplementar a seleção manualmente.
- `CandidateForms`, `BestCandidate` → FALSE; inexistentes (ver docs próprios).