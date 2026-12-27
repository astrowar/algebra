# Transcendentes digitados — numv(pi)/numv(e) com origem e precisão explícitas

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: composição de transcendentais segue `[ADIADO]` (L-TRANSC); π/e brutos digitados.

Missão **passo 3 do roadmap** de consolidação (decisão do dono em
`docs/arbitragem_rodada_consolidacao.md`, item "Digitação de transcendentes":
**Aprovar com restrições**). Branch v2; push NÃO autorizado nesta rodada.

## 1. A decisão amarrada → implementação

| # Restrição do dono | Implementação (arquivo) |
|---|---|
| (1) Distinção OBRIGATÓRIA exato vs aproximação; enum `NumericOrigin{Exact, MachineApproximation, ArbitraryApproximation}` append-only, nome canônico público rotulando todo resultado aproximado | `include/symmath/core/numeric_facade.hpp` (enum no FIM do header — ordinais 0/1/2 pinados por `static_assert`); `numeric_origin_name()` → `"exact"` / `"machine-approximation"` / `"arbitrary-approximation"`; derivação única `numeric_origin_of(NumericValue)` decide do domínio armazenado (`is_machine()`), sem segunda verdade. Pi/e permanecem **Constant node** na AST; só o resultado de `numv(...)` sai rotulado |
| (2) `numv(pi)/numv(e)` produzem aproximação double ROTULADA usando a infra machine_precision (precisão consultada NUNCA hardcoded); achieved_error/dígitos explícitos (molde witness recognize_rational/R5) | `include/symmath/numeric/transcendent.hpp` + `src/numeric/transcendent.cpp`: referência calculada por Machin+Leibniz (π) / série fatorial (e) em aritmética EXATA de inteiros; toda a política (`scale = decimal_digits(config)+8`, teto de publicação) vem de `machine_precision()` — zero literal de precisão. `TranscendentDigits` carrega `origin`, `requested_digits`, `effective_digits`, `mantissa_bits`, `decimal_digits`, `truncation_error_bound`, `representation_error`, `achieved_error`, `method`, `rounding` |
| (3) REGRA INEGOCIÁVEL: promoção silenciosa aproximação→exato PROIBIDA | O dígito reentra na facade somente como `MachineReal`: `to_rational()` é `nullopt` sob approx (pin td08), `expression_from_numeric` devolve forma `~` (aproximate()), e a face REPL publica `exact=false` POR CONSTRUÇÃO — `numv(pi)` nunca publica `[exato]`. A trajetória EXATA `n_value(pi)` continua Unknown (sem segunda verdade: digitalizar não reescreve n_value — pin td08) |
| (4) Arredondamento e precisão solicitada-vs-efetiva explícitos (§4 do dono) | Campos `requested_digits` vs `effective_digits = min(pedido, machine_working_digits())` + `rounding="ieee754-round-nearest"` no struct; no REPL as duas grandezas viajam nas condições (`precisao:solicitada=16;efetiva=15`, `arredondamento:ieee754-round-nearest`, `erro_acotado:max=…`) |
| (5) Face REPL com rótulo de origem visível + corpus GT Wolfram | `ui/adapter/symmath_adapter.cpp` (op_numeric): `[aproximado] <machine-approximation> ~3.141593` + bloco de condições; corpus `110_numv_pi_e_digitado` (GT `N[Pi,7]`/`N[E,7]` do oráculo local), `69` atualizado com justificativa, `111` pineia a recusa das compostas |
| (6) Composição (pi\*pi etc.) só se natural pela facade sem segunda verdade — senão [ADIADO] | **[ADIADO] documentado** — ver §4 |

## 2. Semântica honesta dos erros (molde R5/witness)

A cota publicada contém o erro REAL por construção:

```
|d − π| ≤ |d − ref_H| + |ref_H − π| = representation_error + truncation_error_bound = achieved_error
```

* `truncation_error_bound` — RIGOROSO por teorema: Leibniz (séries alternantes: resto < primeiro
  termo omitido) para π; majorante geométrica `u·(k+1)/k` (u = 1/k! primeiro omitido) para e;
* `representation_error` — MEDIDO em Q exato: `frexp` dá a decomposição binária exata do double
  (`value = M·2^(ex−53)`, M inteiro); `diff = |D(double) − ref_H|` como Fraction;
* o double publicado é o **arredondamento binário correto** (round-nearest construído por divisão
  inteira exata + `ldexp` — determinístico entre plataformas IEEE; empates-exatos são measure-zero
  para π/e, documentado no código).

Valores medidos no host (sonda `evidence/transcendent_probe.cpp`, binary64 default):

```
symbol=pi value=3.1415926535897931 trunc=4.162e-24 rep=1.225e-16 achieved=1.225e-16 eff=15 bits=53 digits=16
symbol=e  value=2.7182818284590451 trunc=6.705e-26 rep=1.446e-16 achieved=1.446e-16 eff=15 bits=53 digits=16
```

Com binary32 declarada (`machine_precision_from_ieee(24,8)`): `effective_digits` cai para 6,
`mantissa_bits=24`, `decimal_digits=7` — a MESMA chamada muda porque a config governa (pin td06).

## 3. Precisões consultadas, nunca hardcoded (docs/machine_precision.md §4 fechado)

O gate `<transcendent_not_digitized>` foi ANOTADO conforme previsto em
`docs/machine_precision.md` §4 ("a digitação futura de transcendentes consultará ESTA config"):

* política de dígitos distinguíveis: `cfg.decimal_digits`;
* guarda da referência: `decimal_digits + 8` casas (margem da casa, análoga ao fator ×2 do
  footprint — segurança, não política);
* teto publicável: `machine_working_digits()`.

Não há nenhum literal de precisão em `transcendent.cpp` (grep: só `+8u` de guarda e constantes
das séries, que são MATEMÁTICA — 5, 239, 16, 4 — não política).

## 4. Composição [ADIADO] — medição que fundamenta a decisão

`numv(pi*pi)`, `numv(2*pi)`, `numv(pi+e)` seguem com recusa nomeada
(`<transcendent_not_digitized>` na face REPL; `composed_transcendent_deferred` na borda da lib).

Por que NÃO compor "naturalmente pela facade":

1. A borda `numeric_from_expression` RECUSA constantes simbólicas por contrato e isso está
   PINEADO (`tests/core_numbers_test.cpp` [F1/rollout]: "constante simbólica NÃO dobra em número
   sem prova"). Reabri-la para compor mudaria um contrato já validado.
2. Alternativa seria um AVALIADOR composto dentro da digitização (árvores com pi/e dobradas em
   Fractions) — uma segunda verdade numérica paralela à trajetória auditável de `n_value`/
   `num_detail`, exatamente o que a arbitragem proíbe ("sem segunda verdade").
3. O custo real de compor é motor de avaliação (som/produto/potência com cotas de erro
   propagadas), não digitização — escopo de rodada própria.

Gatilho para reabrir: demanda real de `numv(expressão com pi/e)` + decisão do dono sobre onde
mora a avaliação composta (facade reaberta OU trajetaória dedicada com origem propagada).

## 5. Face REPL (saída REAL medida)

```
> numv(pi)[aproximado] <machine-approximation> ~3.141593
condicoes:
metodo:machin_leibniz
precisao:solicitada=16;efetiva=15
arredondamento:ieee754-round-nearest
erro_acotado:max=1.2e-16

> numv(e)[aproximado] <machine-approximation> ~2.718282
condicoes:
metodo:series_fatorial
precisao:solicitada=16;efetiva=15
arredondamento:ieee754-round-nearest
erro_acotado:max=1.4e-16

> numv(pi*pi)recusado: operacao nao suportada pelo motor <transcendent_not_digitized>
```

Rótulos: a ORIGEM viaja no qualifier (visível na linha do resultado, canal tipado da casa);
método/precisão/arredondamento/cota nas condições (canal que o renderizador nunca descarta).
`eval(pi)` segue simbólico (não é numv); `1+numv(pi)` segue recusa nomeada (composta, §4).

GT Wolfram (oráculo local respondeu — `ui/tests/repl_corpus/110_numv_pi_e_digitado.gt.txt`):

```
3.1415926535897932385`7.
2.7182818284590452353`7.
```

Comparação manual dígito a dígito (convenção INDEX): REPL `~3.141593` / `~2.718282` = primeiros
7 dígitos significativos do oráculo, idênticos (mesma convenção já usada no caso 31: `N[E,7]`).

## 6. Pins RED-first (medidos antes da implementação)

* Lib: `tests/transcendent_test.cpp` FALHOU em COMPILAÇÃO no estado anterior
  (`fatal error: symmath/numeric/transcendent.hpp: No such file or directory`) — API inexistente
  (molde do pin (a) de machine_precision_test). GREEN: 40 checks próprios, 0 falhas.
* Corpus: `110_numv_pi_e_digitado.expect.txt` escrito À MÃO antes do código (dígitos derivados do
  literal canônico π/e, arredondados a 6 casas — outro meio, CONVENTIONS M1); runner RED medido
  (divergência linha 1: expect `[aproximado] … ~3.141593` vs obtido recusa histórica). `111`
  nasce verde (pin de não-regressão da recusa das compostas).
* Corpus 69: golden HISTÓRICO (`<transcendent_not_digitized>`) ATUALIZADO com justificativa —
  a recusa de pi/e BRUTOS foi substituída pela digitação aprovada pelo dono; o âncora histórico
  do caso permanece pinando a transição (INDEX.md comentado).

## 7. Portões

* ctest raiz: 21/21 verdes (contract_core agora com 17 suítes / 1.400 checks / 0 falhas).
* ctest ui/build-adapter: 124/124 verdes (122 históricos + casos 110/111 novos; 69 atualizado).
* Guard `tools/check_internal_strings.sh`: verde.
* Arquivos: `include/symmath/core/numeric_facade.hpp`, `src/core/numeric_core.cpp`,
  `include/symmath/numeric/transcendent.hpp`, `src/numeric/transcendent.cpp`,
  `ui/adapter/symmath_adapter.cpp`, `tests/transcendent_test.cpp`, `CMakeLists.txt`,
  `ui/tests/repl_corpus/{69,110,111}_*`, `docs/tests/core.md §12`, este documento.

> Seção removida na limpeza 2026-12-27 — pendência viva centralizada em `docs/PENDENCIAS.md` §L (L-TRANSC).