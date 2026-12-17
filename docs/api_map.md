# Mapa da API numérica — quem manda em quê

O dono apontou (dez/2026): a API está bagunçada — muitos tipos para números e resultados. Este mapa
é o contrato de CLAREZA: cada papel tem UM dono canônico; os demais tipos ficam congelados como
formatos de armazenamento/legado com papéis declarados. Nada aqui muda comportamento — muda quem
o usuário precisa CONHECER.

## Papéis (tag em cada header público)

| Tag | Significado | Regra de uso |
|---|---|---|
| `[FACADE]` | a face que o usuário/caller opera | começar AQUI |
| `[PAYLOAD]` | formato interno de armazenamento dentro do AST | detalhes; ponte sempre |
| `[RESULT]` | contrato canônico de saída de algoritmo | publicar AQUI |
| `[LEGACY-FROZEN]` | tipo histórico, mantido por pins/consumidores | não crescer; migração via ponte |

## Números — quem manda em quê

| Papel | Dono canônico | Congelados (com papel declarado) |
|---|---|---|
| Número operável (cálculo/promoção) | **`NumericValue`** (`core/numeric_core.hpp` `[FACADE]`) — armazenamento por `std::variant<Rational,double>` com construtores IMPLÍCITOS (arbitragem do dono: "use recursos do C++; projeto em C++23") | `Integer`, `Rational` = `[PAYLOAD]` dos mundos exatos (usados pelo motor de prova, nunca pela face de usuário); `Numeric` = `[PAYLOAD]` do mundo aproximado na AST (ilha D29) |
| Número dentro da AST | `Expression` — desde [F6] o nó guarda `NumericValue` na união (campo único) | — |
| Intervalo numérico | **`RationalInterval`** (`core/interval.hpp` `[F5]`) — fechado em Q: composta finita de extremos, sem arredondamento; recusas nomeadas | witnesses `[lo,hi]` de roots.cpp = pares ordenados exatos, consumidores futuros |
| Número algébrico (radicais puros) | **`AlgebraicNumber`** (`solver/algebraic.hpp` `[F4]`) — igualdade estrutural via mínimo único + testemunho determinístico | RootOf/pow simbólicos seguem como formas da AST |
| Resultado de algoritmo numérico | **`NumericalResult`** (`numeric/result.hpp` `[RESULT]`) | `Approximation` = `[PAYLOAD]` de valor±raio dentro dele; `FindRootResult`/`RootsResult`/`NIntegrationResult`/`OptimizationResult`/`NSumResult`/`OdeSolution` = `[LEGACY-FROZEN]`, cada um com ponte registrada em result.hpp |
| Digitação de transcendentes (π/e brutos) | **`TranscendentDigits`** (`numeric/transcendent.hpp` `[TRANSCENDENTES]`) — aproximação double rotulada via `NumericOrigin` (`core/numeric_facade.hpp`, append-only), precisão consultada de `machine_precision.hpp`, cotas rigorosas; compostas = recusa nomeada ([ADIADO], docs/transcendentes_digitados.md) | constante simbólica `pi()`/`euler()` permanecem o dono do lado EXATO; promoção aprox→exato inexistente |

## Fluxo único (todas as setas já existem e estão pinadas)

```
Usuario ── NumericValue ──(numeric_from/expression_from_numeric)── AST(Expression)
   │            │
   │            └──运算 via tabela §10 (promoção autorizada, recusas nomeadas)
   └── algoritmos ── witness legados ──(bridges result_from_*)── NumericalResult
                                                                    └─ .trusted_value()
```

## O que NÃO fazer (regras anti-bagunça)

1. Tipo de número NOVO só entra se `NumericValue` entrar junto (a facade é a porta).
2. Resultado de algoritmo novo publica `NumericalResult` direto — não nasce mais struct-witness
   paralelo; witnesses legados recebem ponte, não Face nova.
3. Ponte nova só com motivo nomeado em doc (ponte sem destino vira segunda verdade).

## Alavancas destrutives pendentes (decisão do dono)

- **F6**: `Node` guarda `NumericValue` na união → `Numeric` some como tipo visível (vira detalhe
  do payload aproximado); uma única representação de número na casa toda.
- **Assinaturas unificadas**: faces escalares trocam retorno legado por `NumericalResult` (quebra
  consumers; viável porque o adaptador UI ainda consome os canais antigos por texto).