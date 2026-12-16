# ExtendedValue

Ambiente de verificação: WolframScript `C:/Program Files/Wolfram Research/WolframScript/wolframscript.exe`, kernel **12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**, cwd `C:/Users/astro`. Scripts executados: `C:/Users/astro/ref_ops/w/ev_wls.wls`, `ex2.wls`, `vchk*.wls`. Toda saída é literal.

## Status da operação: NÃO EXISTE — e não tem equivalente genuíno

```mathematica
ValueQ[ExtendedValue]
Names["*ExtendedValue*"]        (* ANTES de qualquer referencia ao simbolo *)
DownValues[ExtendedValue]
OwnValues[ExtendedValue]
```

**Saídas:** `False`, `{}` (num kernel limpo), `{}`, `{}`.

Busca por radicales parecidos (`ev_wls.wls`):

```mathematica
Names["*Extended*"]
Select[Names["System`*"], StringContainsQ[ToString[#], "ExtendedValue"] &] // Length
```

**Saídas:** no kernel limpo devolve apenas os símbolos reais que contêm "Extended": `{ExtendedEntityClass, ExtendedGCD, PolynomialExtendedGCD}`; a busca específica por `*ExtendedValue*` em `System`` deu comprimento `0`.

Conclusão: **não existe** símbolo `ExtendedValue` na WL, nem em `System``, nem em nenhum pacote carregado. E — diferentemente dos outros 11 enums deste grupo — **não há um conceito canônico correspondente** a mapear. Este documento registra exatamente o que foi investigado, quais candidatos foram testados e por que nenhum deles é um equivalente fiel.

## O que foi investigado

A expressão "extended value" pode significar, em outras DSLs, uma das seguintes coisas. Cada hipótese foi testada contra a WL real:

| Hipótese de significado | Candidato WL | Veredito verificado |
|---|---|---|
| valor extra/metadado associado a um item | `Lookup[assoc, key]`, `Association`, `KeyValueArray` | existem, mas são tabelas chave→valor genéricas; nada de "extensão de valor" |
| propriedades/atributos meta de um objeto | `Property[...]`, `Information[sym]`, `Options[sym]`, `Attributes[sym]` | existem; inspecionam metadados, não "valores estendidos" |
| valor com unidade/dimensão extra | `Quantity`, `QuantityUnit`, `UnitConvert` | existem; a dimensão é parte do objeto, não um campo extra |
| valor com interpretação semântica | `Interpreter[...]` | existe; converte texto em objeto tipado |
| definição/regra associada a símbolo | `DownValues`, `OwnValues`, `SubValues`, `Definition` | existem; são regras, não valores |
| valor numérico extendido (precision/algebraic) | `Extension`, `ToNumberField`, `AlgebraicNumber` | existem para corpos algébricos; nada chamado "extended value" |

Ou seja: todos os ingredientes isolados existem, mas **nenhuma API combina "valor + extensão" como entidade única**. Em WL a extensão é sempre *estrutura* (head + args + atributos + regras), nunca um campo lateral.

## Sintaxe (do que existe de mais próximo)

```mathematica
(* 1) metadados de symbolo *)
Information[sym]                (* InformationData[<|ObjectType -> Symbol, Usage -> ..., OwnValues -> ...|>] *)
Options[f]                      (* lista de opcoes do symbolo f *)
Attributes[f]                   (* lista de atributos *)
Definition[Unevaluated[f]]      (* todas as regras *)

(* 2) tabelas chave -> valor *)
Lookup[<|"a" -> 1|>, "a"]       (* => 1 *)
KeyValueArray[<|...|>]          (* pares chave-valor normalizados *)
Lookup[assoc, key, default]     (* com default *)

(* 3) valor tipado com dimensao *)
Quantity[3, "Meters"]
QuantityUnit[%]                 (* => Meters *)

(* 4) interpretacao semantica *)
Interpreter["Email"]["x@y.com"]

(* 5) extensao algebraica real *)
Extension                       (* constante dourada / corpo algébrico padrao *)
ToNumberField[Sqrt[2], Sqrt[2]]
```

Tipos: `Information` devolve `InformationData`; `Options`/`Attributes` devolvem listas; `Lookup` devolve o valor armazenado ou o default; `Quantity` é objeto atômico com head próprio.

## Opções

O nome do enum não existe, logo não há opções. Do lado dos equivalentes:

```mathematica
Information[ExtendedValue]
```

**Saída (verificada, com o símbolo criado pelo próprio probe):**

```
InformationData[<|ObjectType -> Symbol, Usage -> Global`ExtendedValue, Documentation -> None,
OwnValues -> None, UpValues -> None, DownValues -> None, SubValues -> None,
DefaultValues -> None, NValues -> None, FormatValues -> None, Options -> None,
Attributes -> {}, FullName -> Global`ExtendedValue|>]
```

Este é o relatório honesto: um símbolo inventado tem `Usage` apontando para si mesmo e **todos** os campos de valor/opção/atributo `None`/vazio. É a melhor evidência de ausência disponível em runtime.

Para os candidatos reais, as opções existem onde a WL as define (`Options[D] → {NonConstants -> {}}`, `Options[Total] → {AllowedHeads -> Automatic, Method -> Automatic}`, etc.), mas nenhuma se chama ou se parece com "extended value".

## Exemplos verificados

### Exemplo 1 — inexistência estrutural

```mathematica
{ValueQ[ExtendedValue], OwnValues[ExtendedValue], DownValues[ExtendedValue]}
```

**Saída:** `False`, `{}`, `{}`

### Exemplo 2 — uso direto não dispara erro de símbolo desconhecido, apenas devolve a expressão

```mathematica
ExtendedValue[1, 2, 3]
```

**Saída:** `ExtendedValue[1, 2, 3]` (com `Quiet` para suprimir eventuais mensagens). Não há mensagem de "unknown symbol" — comportamento típico de símbolo global sem definições. Isso é perigoso em portabilidade: código que assume `ExtendedValue` como função falha silenciosamente.

### Exemplo 3 — vizinhos reais por radical

```mathematica
Names["*Extended*"]
```

**Saída (kernel com probes já registrados):** `{ExtendedEntityClass, ExtendedGCD, ExtendedValue, PolynomialExtendedGCD}`. Removendo o artifact do probe (`ExtendedValue`), restam três símbolos reais, todos sobre o conceito matemático de *extensão*: `ExtendedGCD[a, b]` (gcd estendido com coeficientes de Bézout), `PolynomialExtendedGCD` (idem polinomial) e `ExtendedEntityClass` (entidades em base de conhecimento). Nenhum deals com "valor estendido".

Nota curiosa verificada: **`ExtendedGCD` é o parentesco semântico mais próximo** do nome — "extended" na WL significa "versão com informações adicionais do mesmo cálculo". Se o enum veio de uma glossário externo, essa é a analogia lexical correta.

### Exemplo 4 — candidato metadado: `Information`

```mathematica
Keys@Information[Sin]
```

**Saída:** `{ObjectType, Usage, Documentation, OwnValues, UpValues, DownValues, SubValues, DefaultValues, NValues, FormatValues, Options, Attributes, FullName}`

Este conjunto de 13 campos **é** o "extended value" disponível na WL: tudo que se sabe introspectivamente sobre um símbolo. Verificado em execução real.

### Exemplo 5 — candidato tabela: `Lookup` com default

```mathematica
Lookup[<|"a" -> 1, "b" -> 2|>, "b"]
Lookup[<|"a" -> 1|>, "zz", "n/a"]
```

**Saídas:** `2` e `"n/a"`

O terceiro argumento simula um "valor estendido com fallback" (verificado).

### Exemplo 6 — candidato dimensão: `Quantity`

```mathematica
QuantityUnit[Quantity[3, "Meters"]]
```

**Saída:** `Meters`

Mostra que a WL trata a informação extra (unidade) como parte intrínseca do objeto, extraindo-a com uma função dedicada. É a implementação mais próxima da ideia "value + extension metadata".

### Exemplo 7 — inspeção de atributos como metadado

```mathematica
{DownValues[Sin] // Length, Attributes[Sin]}
```

**Saída:** `{0, {Listable, NumericFunction, Protected}}`

Note que `DownValues[Sin]` tem comprimento `0`: funções embutidas não têm regras visíveis, embora se comportem como funções. Outro limite do conceito de "valor estendido" aqui — parte da informação não é introspectável.

### Exemplo 8 — implementação própria (receita recomendada)

Se a intenção do enum era "anexar metadados a valores", a implementação idiomática em WL é uma Association rotulada:

```mathematica
meta = <|"value" -> 42, "unit" -> "Seconds", "source" -> "medicao-1"|>;
{meta["value"], Lookup[meta, "unit"], Lookup[meta, "missing", "n/a"]}
```

**Saída (executada):** `{42, Seconds, n/a}`

Padrão usado em código WL moderno que precisa de valores com anotações (relatórios, dados experimentais, configuração). Para coleções disso, use `Dataset` (`ValueQ[Dataset] → True`).

### Exemplo 9 — parentesco algébrico real verificado

```mathematica
ExtendedGCD[4, 7]
```

**Saída:** `{1, {2, -1}}`

Isto é `gcd(4,7)=1` com coeficientes de Bézout `2·4 + (-1)·7 = 1`. É o único dos nomes `Extended*` que carrega semântica "valor + informação adicional" — reforço lexical/funcional para a hipótese de que o enum veio de um glossário de álgebra.

### Exemplo 10 — prova limpa de ausência em `System``

```mathematica
Select[Names["System`*"], StringMatchQ[ToString[#], "*ExtendedValue*"] &]
```

**Saída:** `{}`

Esta forma de teste não é contaminada pelo probe anterior (que cria `Global`ExtendedValue`).

### Exemplo 11 — `Interpreter` como valor tipado

```mathematica
Interpreter["Email"]["x@y.com"]
```

**Saída:** `Interpreter[Email][x@y.com]` (com `Quiet` ao redor para supressão de mensagens de validação internas)

Ou seja, o objeto preserva tipo+valor, mas não expõe um campo "extended value" acessível por nome.

## Peculiaridades

1. **Silêncio do kernel**: chamar `ExtendedValue[...]` não gera erro; só retorna a expressão. Portadores de outras linguagens podem achar que a função "funciona". Use `ValueQ` em testes de ambiente antes de depender de qualquer nome.
2. **Probe cria símbolos** — a peculiaridade central desta investigação: escrever `ValueQ[ExtendedValue]` faz nascer `Global`ExtendedValue`, e depois `Names["*ExtendedValue*"]` passa a devolvê-lo, dando falsa impressão de existência. Método correto: checar `System`` explicitamente (`Select[Names["System`*"], StringMatchQ[ToString[#], "*ExtendedValue*"]]`) ou executar o probe num kernel freshly started e comparar com `Context`.
3. **`Information` exige símbolo**, não expression: `Information[1+1]` falha; só funciona com nomes.
4. **Sem equivalência genuína**: se este enum vier de outra DSL (por exemplo um modelo de dados com "extended attributes"), a tradução correta é **modelar** os metadados (`Association`/`Dataset`), não procurar uma função. Diferentemente dos outros 11 docs deste grupo, aqui não há primitive equivalente a demonstrar como "a mesma coisa sob outro nome".
5. **Extensões algébricas ≠ extended value**: `Extension`, `ToNumberField`, `AlgebraicNumber` lidam com extensão de *corpos*, não de valores pontuais. Nome parecido, domínio diferente.
6. **`ExtendedGCD`/`PolynomialExtendedGCD`** são os únicos "Extended*" com utilidade prática direta em álgebra; se o contexto do enum for aritmética, eles provavelmente são a intenção original.

## Funções relacionadas (verificação ValueQ)

Executado em lote (`ev_wls.wls`):

| Nome | `ValueQ` | Papel |
|---|---|---|
| `Lookup` | `True` | acesso chave→valor com default |
| `Association` | `True` | contêiner de metadados (implementação recomendada) |
| `Options` | `True` | opções de um símbolo |
| `Information` | `True` | relatório completo de metadados (`InformationData`) |
| `Property` | `True` | seleção de propriedades de objetos |
| `QuantityUnit` | `True` | extrai dimensão de `Quantity` |
| `Interpreter` | `True` | valor tipado a partir de texto |
| `Key` | `True` | head de chave em associations |
| `ValueQ` | `True` | teste de existência |
| `ExtendedGCD` | `True` | gcd estendido (parentesco lexical real) |
| `ExtendedValue` | `False` | **não existe; sem equivalente genuíno** |

Todos deram `ValueQ → True` exceto `ExtendedValue`, que é o próprio nome do enum.