# FactorComplete — Referência verificada (símbolo existente que NUNCA avalia)

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Este documento é especial: a função EXISTE no núcleo (`System`FactorComplete`) mas em 12.3 ela **nunca produz avaliação** em nenhum teste executado. Toda afirmação abaixo vem de comandos rodados de fato no kernel.

## O que faz

Oficialmente, `FactorComplete` seria a função de "fatoração completa" envolvendo números algébricos — o passo além de `Factor`, capaz de fatore sobre a fatoração completa em corps numéricos (ex.: decompor `x^2-2` usando `Sqrt[2]`, ou tratar radicais encaixados). NA PRÁTICA, no kernel 12.3.0 verificado aqui, `FactorComplete[...]` retorna a própria chamada DESAVALIADA em todos os casos testados: polinômios racionais, expressões com radiciais, inteiros, listas e até objetos `Root`. Há UM indício interessante de trabalho interno parcial: dado `Root[#^2 - 2 &, 1]`, ele devolve `FactorComplete[-Sqrt[2]]` — ou seja, um passo de redução (`RootReduce`-like) OCCORRE, convertendo o `Root` em `-Sqrt[2]`, mas então a função "trava" e devolve o invólucro intacto. É essencialmente um símbolo RESERVADO/não-implementado nesta versão (sem DownValues públicos, sem mensagens de erro próprias, sem Options). Conclusão prática: NÃO use `FactorComplete`; substitua pelas alternativas verificadas na seção final.

## Sintaxe e tipos de argumentos

Assinatura presumida por observado: `FactorComplete[expr]` — aceita qualquer expressão SEM rejeição (nenhum dos testes gerou erro; nem zero argumentos!). Características do símbolo verificadas no kernel:

- `Context[FactorComplete]` → `"System`"` — é parte do núcleo, não usuário.
- `Attributes[FactorComplete]` → `{Protected}` — protegida, sem `Listable`, sem `HoldAll`.
- `DownValues[FactorComplete]` → `{}` e `SubValues` → `{}` — nenhuma definição pública visível.
- `Options[FactorComplete]` → `{}` — lista de opções VAZIA (verificado; único caso desta família sem opções).
- `Values[FactorComplete]` → erro `Values::invrl` ("The argument FactorComplete is not a valid Association or a list of rules") — comportamento padrão para symbols sem valores, nada revelador.
- Armadilha de detecção: `ValueQ[FactorComplete]` → **False**, apesar de existir! (ValueQ responde "há valor/definição?", não "existe". Ver doc CandidateForms para o mecanismo.) Teste correto de existência: `MemberQ[Names["System`*"], "FactorComplete"]` → True.

## Opcoes

Nenhuma. `Options[FactorComplete]` retornou `{}` (lista vazia) — verificado diretamente. Não há `Modulus`, `Extension`, `GaussianIntegers` nem nada: passar opções não causou erro observável, simplesmente continuou desavaliada (comportamento silencioso).

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| (nenhuma) | — | — | `Options[FactorComplete]` = `{}`. Tentativas com opções não produzem mensagem nem efeito. |

## Exemplos verificados (todos ficam DESAVALIADOS — esse é o resultado real)

Cada linha abaixo foi executada via `.wls`; "-> X" é o que o kernel deitou de volta.

### Exemplo 1 — Polinômio quadrático simples

```mathematica
FactorComplete[x^2 - 2]
(* ==> FactorComplete[-2 + x^2]   (arg normalizado; continua desavaliada) *)
```
Saída observada (InputForm): `FactorComplete[-2 + x^2]` — note que o ARGUMENTO foi normalizado (`x^2-2` → `-2+x^2`), prova de que houve processamento parcial antes do travamento.

### Exemplo 2 — Número algébrico

```mathematica
FactorComplete[Sqrt[2] + 1]
(* ==> FactorComplete[1 + Sqrt[2]] *)
```

### Exemplo 3 — Objeto Root (redução parcial!)

```mathematica
FactorComplete[Root[#^2 - 2 &, 1]]
(* ==> FactorComplete[-Sqrt[2]] *)
```
Observação crítica: o `Root` FOI reduzido para `-Sqrt[2]` dentro do invólucro — algo aconteceu internamente, mas a função não completou.

### Exemplo 4 — Inteiro

```mathematica
FactorComplete[6]
(* ==> FactorComplete[6] *)
```

### Exemplo 5 — Lista (sem Map automático, ao contrário de Factor)

```mathematica
FactorComplete[{x^2 - 1, x^2 + 1}]
(* ==> FactorComplete[{-1 + x^2, 1 + x^2}] *)
```
Não é Listable: o invólucro fica em volta da lista inteira.

### Exemplo 6 — Zero argumentos

```mathematica
FactorComplete[]
(* ==> FactorComplete[] *)
```
Nem reclama de aridade — silenciosamente desavaliado.

### Exemplo 7 — Custo zero (não há cálculo pesado travando)

```mathematica
Timing[FactorComplete[x^2 - 2]]
(* ==> {0., FactorComplete[-2 + x^2]} *)
```
Tempo ~0 s: não é timeout nem busca lenta — a função simplesmente não tem implementação ativa nesta build.

## Peculiaridades e armadilhas

1. **Silêncio total:** sem erros, sem mensagens, sem `$Last` útil. Fácil escrever pipeline que "funciona" enquanto transporta invólucros `FactorComplete[...]` adiante como se fossem resultados. Sempre cheque com `Head[expr] === FactorComplete` em código defensivo.
2. **`ValueQ` mente sobre existência:** `ValueQ[FactorComplete]` → False embora o símbolo exista em System`. Use `MemberQ[Names["System`*"], ...]`.
3. **Normalização parcial engana:** o argumento muda (`x^2-2`→`-2+x^2`; `Root`→`-Sqrt[2]`), sugerindo processamento — mas o resultado nunca sai do invólucro.
4. **Zero args não gera `argt`** — diferente de `FactorTerms[]`, que reclama. Outro indicativo de stub.
5. **Documentação web:** não consultamos a documentação here-online neste ambiente; o status "built-in mas inerte" é conclusão puramente empírica deste lote de testes.

## Equivalente real recomendado (testes das alternativas)

- Fatoração sobre Q/Z: `Factor` (ver doc próprio) — `Factor[x^2+6x+8]` funciona normalmente.
- Fatores com radicais explícitos: `Factor[..., Extension -> Sqrt[k]]` — observado funcionando: `Factor[x^2-2, Extension->Sqrt[2]]` → `-((Sqrt[2]-x)(Sqrt[2]+x))`.
- Números algébricos em geral: `RootReduce` / `ToNumberField` / `MinimalPolynomial` (todos existem, verificados) — o caminho canônico moderno para o que `FactorComplete` prometia.
- Decompor conteúdo+fatores: `FactorTermsList` + `FactorList` (ver docs próprios).

## Funcoes relacionadas (existência verificada via `Names["System`*"]` MemberQ — todas True exceto onde indicado)

- `FactorComplete` → existe (True); mas inerte (este doc).
- `Factor` → True; funciona.
- `FactorList`, `FactorTerms`, `FactorTermsList`, `FactorInteger`, `FactorSquareFree` → True; funcionam.
- `RootReduce`, `ToNumberField`, `MinimalPolynomial` → True; alternativas modernas para fatoração algébrica.
- `CandidateForms`, `BestCandidate` → FALSE em System` (não existem; ver docs próprios).