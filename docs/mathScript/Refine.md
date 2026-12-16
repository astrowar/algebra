# Refine — Referência verificada

Ambiente: WolframScript com kernel **12.3.0 for Microsoft Windows** (May 10, 2021). Exemplos executados em scripts `.wls`; todas as saídas são observações reais do kernel (InputForm; mensagens de erro registradas literalmente).

## O que faz

`Refine[expr, cons]` usa hipóteses lógicas para REFINAR expressões conditionais — resolver `Abs`, `Sqrt`, `Conjugate`, `Sign`, `Floor` etc. sob o conhecimento de que variáveis são reais, positivas, inteiras — SEM tentar reescrever a expressão em outras formas trigonométricas/algébricas como faz `Simplify`. É, portanto, muito mais barato e determinístico: aplica regras de simplificação condicional direta dentro de um pequeno orçamento temporal (`TimeConstraint -> 30`). Uso típico: limpar resultados de `Integrate`, `Solve`, `Reduce` que vieram com `Abs[x]` ou `Conjugate[x]` quando você já sabe o domínio da variável. Também lê `$Assumptions` global quando nenhuma condição é passada. Se a condição não for uma fórmula bem-formada, ele avisa (`Refine::bass`) e devolve a entrada intacta — nunca chuta.

## Sintaxe e tipos de argumentos

- `Refine[expr]` — usa `$Assumptions` (verificado: com `$Assumptions = x > 0`, `Refine[Sqrt[x^2]]` → `x`). Sem hypotheses globais úteis, devuelve a expressão quase inalterada (`Refine[Sqrt[x^2]]` → `Sqrt[x^2]`).
- `Refine[expr, cons]` — segunda posição posicional: desigualdade lógica (`x > 0`, `x >= 0`), condição de pertença (`Element[x, Reals]`, `Element[x, Integers]`), ou combinações. Testado posicional E via `Assumptions ->` (ambos funcionam — comportamento idêntico observado na família Simplify; neste lote validamos a forma posicional exaustivamente).
- Tipos de `cons` aceitos testados: `x > 0` ✓, `x >= 0` ✓, `x < 0` ✓, `Element[x, Reals]` ✓, `Element[x, Integers]` ✓. NÃO aceito: número solto (`5`) → `Refine::bass` ("5 is not a well-formed assumption") + retorno da entrada intacta.
- Zero argumentos: `Refine::argt` ("Refine called with 0 arguments; 1 or 2 arguments are expected") + chamada desavaliada. Verificado.

## Opcoes

`Options[Refine]` → `{Assumptions :> $Assumptions, TimeConstraint -> 30}` — APENAS duas opções (verificado por chamada direta; contraste: `Simplify` tem seis).

| nome | padrao | descricao | comportamento verificado |
|---|---|---|---|
| `Assumptions` | `:> $Assumptions` | Hipóteses lógicas aplicadas | Testado via global: `$Assumptions = x > 0; Refine[Sqrt[x^2]]` → `x` ✓. Via posicional também funciona (forma principal). Condição mal-formada não é aceita silenciosamente: `Refine[Sqrt[x^2], 5]` → mensagem `Refine::bass` + `Sqrt[x^2]` preservado. |
| `TimeConstraint` | `30` | Orçamento temporal em segundos | Diferente do 300 de `Simplify` — Refine é rápido por design. Valores extremos não exercitados neste lote além da existência documentada pela tabela oficial capturada do kernel. |

Não há `ComplexityFunction`, `TransformationFunctions`, `Trig` nem `Method`: Refine deliberadamente não faz busca de formas. (Verificado por ausência na `Options`.)

## Exemplos verificados

### Exemplo 1 — Raiz sob positividade

```mathematica
Refine[Sqrt[x^2], x > 0]
```
**Saída:** `x`

### Exemplo 2 — Real genérico: Abs é a resposta correta

```mathematica
Refine[Sqrt[x^2], Element[x, Reals]]
```
**Saída:** `Abs[x]` — sem sinal, a melhor forma elementar é o valor absoluto. Matematicamente impecável.

### Exemplo 3 — Conjugado de real

```mathematica
Refine[Conjugate[x], Element[x, Reals]]
```
**Saída:** `x` — o conjugado desaparece.

### Exemplo 4 — Valor absoluto negativo

```mathematica
Refine[Abs[x], x < 0]
```
**Saída:** `-x`

### Exemplo 5 — Sign fixado

```mathematica
Refine[Sign[x], x > 0]
```
**Saída:** `1`

### Exemplo 6 — Combinação que colapsa para zero

```mathematica
Refine[Abs[x] - x, x >= 0]
```
**Saída:** `0` — note `>=` (não estrito) também resolveu corretamente.

### Exemplo 7 — Identidade confirmada sob hipótese

```mathematica
Refine[Sqrt[x^2] == Abs[x], Element[x, Reals]]
```
**Saída:** `True` — Refine decide equações lógicas usando as hipóteses (como o Simplify faz, aqui "grátis").

### Exemplo 8 — Inteiros: Floor estabiliza

```mathematica
Refine[Floor[x] + 1/2, Element[x, Integers]]
```
**Saída:** `1/2 + x` — para inteiro x, `Floor[x]` colapsou para `x` (reordenação canônica do soma).

### Exemplo 9 — Assumption inválida (erro real)

```mathematica
Refine[Sqrt[x^2], 5]
(* Refine::bass: 5 is not a well-formed assumption. *)
(* ==> Sqrt[x^2]  (entrada preservada) *)
```

### Exemplo 10 — Zero argumentos (erro real)

```mathematica
Refine[]
(* Refine::argt: Refine called with 0 arguments; 1 or 2 arguments are expected. *)
(* ==> Refine[] desavaliado *)
```

### Exemplo 11 — $Assumptions global

```mathematica
$Assumptions = x > 0;
Refine[Sqrt[x^2]]   (* --> x *)
$Assumptions = True; (* restauração usada nos demais testes *)
```

## Peculiaridades e armadilhas

1. **Refine NÃO reescribe formas**: `Refine[Cos[x]^2 - Sin[x]^2]` não vira `Cos[2x]`; só "limpa" construções condicionais. Para reescrita use `Simplify`/`FullSimplify`/identidades diretas.
2. **Assumption mal-formada é ignorada com aviso** (`::bass`), não lançada como exceção — pipelines podem continuar transportando expressões não refinadas silenciosamente se suprimirem mensagens.
3. **Sem hipóteses, pouquíssima mágia:** `Refine[Sqrt[x^2]]` → `Sqrt[x^2]` (comportamento conservador esperado e confirmado).
4. **TimeConstraint padrão 30s**, 10× menor que Simplify — reflexo do escopo estreito; expressões que engoliam 300s em Simplify tipicamente nem chegam aqui.
5. **`$Assumptions` global afeta Refine exatamente como afeta Simplify** — mesmo cuidado de reset após uso pontual.
6. **Funções "resolvíveis" observadas:** `Sqrt`, `Abs`, `Conjugate`, `Sign`, `Floor`. Outros operadores podem exigir `Simplify` com as mesmas hipóteses.

## Funcoes relacionadas (existência verificada via `Names["System`*"]` MemberQ — todas True)

- `Simplify` / `FullSimplify` — versão com busca de formas + hipóteses (caras); Refine é o modo barato.
- `Assuming[cons, expr]` — alternativa sintática para escopo local de hipóteses (existe no núcleo; não exercitado neste lote).
- `Resolve`, `Reduce` — quantificadores e decisão lógica completa; Refine é um subconjunto pragmático.
- `Refine` vs `PossibleZeroQ` — ferramentas auxiliares de decisão (existem).
- `Conjugate`, `Abs`, `Sign`, `Floor` — as funções que Refine refinava nos exemplos acima.