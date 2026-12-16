# GaloisGroup — referência verificada no kernel

**Ambiente:** WolframScript 1.6 / **Wolfram Language 12.3.0 for Microsoft Windows (64-bit) (May 10, 2021)**.
Dados de `C:/Users/astro/ref_ops/pd_gg.wls`, `pd_gg2.wls`, `pd_gg3.wls`, executados com `wolframscript.exe -file`.

---

## O que faz

**Nada — o símbolo não existe neste build.** `GaloisGroup` está ausente da lista `Names["System`*"]` do kernel 12.3. Qualquer chamada `GaloisGroup[...]` **cria um shell (símbolo sem definições) em `Global`` e devolve a própria expressão inerte**, sem emitir qualquer mensagem (`Messages[GaloisGroup] == {}` depois de várias chamadas). Ele NÃO pertence à paleta `Algebra`/`NumberTheory` deste kernel — é apenas documentação residual na interface. Conclusão prática: para estudar grupos de Galois deste kernel é preciso usar ferramentas auxiliares (`Solve`, `Roots`, `FactorList` com `Extension`, `IrreduciblePolynomialQ`, `Discriminant`) e inferir a estrutura por conta própria.

---

## Sintaxe e tipos de argumentos

Nenhuma assinatura real. Todas as formas tentadas retornam inert:

| Chamada testada | Resultado observado |
|---|---|
| `GaloisGroup[x ^ 3 - 2, x]` | `GaloisGroup[-2 + x^3, x]` (inert) |
| `GaloisGroup[x ^ 3 - 2]` | `GaloisGroup[-2 + x^3]` (inert) |
| `GaloisGroup[x ^ 5 - x - 1 == 0, x]` | `GaloisGroup[-1 - x + x^5 == 0, x]` (inert) |
| `GaloisGroup[Cyclotomic[7, x], x]` | `GaloisGroup[1 + x + x^2 + ... + x^6, x]` (inert) |
| `GaloisGroup[junk]` | `GaloisGroup[junk]` (inert) |
| `Options[GaloisGroup]` | `{}` (só porque é um símbolo vazio) |
| `Attributes[GaloisGroup]`, `DownValues`, `OwnValues`, `SyntaxInformation` | `{}`, `{}`, `{}`, `{}` |

Método de existência usado (o correto neste kernel):

```mathematica
MemberQ[Names["System`*"], "GaloisGroup"]        (* -> False *)
Select[Names["System`*"], StringContainsQ[#, "Galois"] &]   (* -> {} *)
ValueQ[System`GaloisGroup]                        (* -> False *)
```

Saída observada: `False`, `{}` e `False` — ou seja, mesmo referenciar `System`GaloisGroup` só cria o shell (`Head -> Symbol`, sem definições).

---

## Opções

`Options[GaloisGroup]` → `{}`. Não há opções porque não há função: qualquer opção desconhecida também fica
quietamente retida na expressão inerte, sem `optx`. Nada a testar.

---

## Exemplos verificados (executados no kernel)

### Exemplo 1 — sessão limpa: chamadas ficam inertes, símbolo nasce em `Global``

```mathematica
Print["CLEAN memberQ ", MemberQ[Names["System`*"], "GaloisGroup"]];
Print["CALL ", GaloisGroup[x ^ 3 - 2, x]];
Print["CTX-after ", Context[GaloisGroup]];
Print["IN-SYS ", MemberQ[Names["System`*"], "GaloisGroup"]];
Print["OPT ", Options[GaloisGroup], " DV ", DownValues[GaloisGroup], " ATTR ", Attributes[GaloisGroup]];
Print["MSG-check ", Quiet[Messages[GaloisGroup]] == {}];
```

**Saída real:**

```
CLEAN memberQ False
CALL GaloisGroup[-2 + x^3, x]
CTX-after Global`
IN-SYS False
OPT {} DV {} ATTR {}
MSG-check True
```

Leitura: antes da chamada o nome nem existe em `System``; a chamada o cria **em `Global``**; continua ausente
de `System``; mensagens: nenhuma.

### Exemplo 2 — aviso de shadowing ao forçar `System``

```mathematica
Print["T0 ", System`GaloisGroup[x ^ 3 - 2, x]];
```

**Saída real (após já existir `Global`GaloisGroup`):**

```
GaloisGroup::shdw: Symbol GaloisGroup appears in multiple contexts {System`, Global`}; definitions in context System` may shadow or be shadowed by other definitions.
T0 GaloisGroup[-2 + x^3, x]
```

O aviso prova que ambos os shells existem mas **nenhum dos dois tem definição** — o resultado segue inerte.

### Exemplo 3 — substituto: Solve para cúbica

```mathematica
Print["ALT1 ", Solve[x ^ 3 - 2 == 0, x]];
```

**Saída real:** `{{x -> -(-2)^(1/3)}, {x -> 2^(1/3)}, {x -> (-1)^(2/3)*2^(1/3)}}`

### Exemplo 4 — substituto: fatoração sobre extensão (mostra o corpo de splitting)

```mathematica
Print["ALT2 ", FactorList[x ^ 4 + 1, Extension -> Sqrt[2]]];
```

**Saída real:** `{{-1, 1}, {-1 + Sqrt[2]*x - x^2, 1}, {1 + Sqrt[2]*x + x^2, 1}}`

Leitura: sobre Q só trivial; adjunto `Sqrt[2]`, `x^4+1` fatora em duas quadráticas — evidência da estrutura do grupo de Galois (kleiniano aqui).

### Exemplo 5 — substituto: quintica irredutível via Root objects

```mathematica
Print["ALT4 ", IrreduciblePolynomialQ[x ^ 5 - x - 1]];
Print["SHORT ", Short[Roots[x ^ 5 - x - 1 == 0, x, Cubics -> False], 2, 80]];
```

**Saída real:** `True` e a disjunção com cinco `Root[-1 - #1 + #1^5 & , i, 0]` truncada por `Short`.

### Exemplo 6 — invariante auxiliar: discriminante

```mathematica
Print["ALT5 ", Discriminant[x ^ 3 - 2, x]];
```

**Saída real:** `-108` (não é quadrado perfeito → grupo S3, via critério clássico de Dedekind).

---

## Peculiaridades e armadilhas

1. **Shell silencioso:** chamar `GaloisGroup` não gera erro — polui `Global`` e falsifica buscas futuras. Prefira sempre `MemberQ[Names["System`*"], nome]` como teste de existência.
2. **`ValueQ` é inútil aqui:** no mesmo teste, `ValueQ[System`GaloisGroup] -> False` (correto) mas `ValueQ[Resultant] -> False` (errado — built-in legítimo). Ou seja, `ValueQ` devolve `False` para built-ins sem downvalue visível; nunca o use como teste único.
3. **Rodadas antigas enganam:** relatórios anteriores neste diretório mostraram `ValueQ=True` para `GaloisGroup`; isso era artefato de `ToExpression` criar o shell em `Global``. Nesta rodada, com sessão limpa, a verdade é: **não existe**.
4. Nenhum custo de computação (~0 s), nenhuma mensagem: falha "muda", não grita.
5. Para grupos de Galois reais este kernel exige pacote externo (ex.: Magma/GAP fora do WL) — dentro do WL 12.3 base só há os substitutos acima.

---

## Funções relacionadas

`Solve`, `Roots`, `Reduce` (raizes exatas); `IrreduciblePolynomialQ`, `FactorList[poly, Extension -> ...]`, `Factor` (estrutura sobre extensões); `Discriminant` (critério de grupo para grau ≤ 5); `AlgebraicNumber`, `ToNumberField`, `MinimalPolynomial` (dados do corpo gerado pela raiz); `RootApproximant`, `RootReduce`.