# core — números: Integer, Rational, Numeric, NumericValue (facade), intervalos

Fontes: `core/integer.hpp`, `core/rational_value.hpp`, `core/numeric_value.hpp`,
`core/numeric_facade.hpp`, `core/numeric_core.hpp`, `core/interval.hpp`.
Papéis (`docs/api_map.md`): face de usuário = **`NumericValue`** `[FACADE]`; `Integer`/`Rational`
são `[PAYLOAD]` do mundo exato (motor de prova); `Numeric` é `[PAYLOAD]` da ilha aproximada na AST.

## Torre numérica

`Integer ⊂ Rational ⊂ Real(exato) ⊂ Complex`. "Real" aqui é EXATO (racional ou irracional simbólico
como sqrt(2), π). Não existe aproximação no núcleo; o aproximado é opt-in e tipado à parte.

## `class Integer` — inteiro arbitrário (base 2^32, sinal separado)

Valor imutável; toda operação devolve NOVO Integer; texto só entra/sai nas bordas. Armazenamento
inline até 2 limbs (≤64 bits), heap acima — contrato idêntico nos dois casos.

| Função | O que faz | Recusa/saída |
|---|---|---|
| `Integer()` / `Integer(long long)` (explícito) / `Integer(magnitude,negative)` | construção; zero por default | numeral escrito exige `explicit` |
| `Integer::from_decimal(texto)` | parsing de borda: sinal opcional + dígitos decimais | dígito inválido lança em `from_decimal` |
| `is_zero/is_negative/sign()/limbs()/bit_length()` | consultas puras | — |
| `fits_long_long()` / `to_long_long()` | cabe em long long? / converte | `to_long_long` LANÇA `std::overflow_error` fora do intervalo (nunca trunca) |
| `operator- + - * / %` | aritmética; `/` e `%` truncados | divisor zero em divmod/div/mod lança `std::domain_error` |
| `divmod(d)` → `IntegerDivision{quotient, remainder}` | quociente+resto juntos; resto com sinal do DIVIDENDO | divisor 0 lança `domain_error` |
| `abs()`, `pow(exp)` | módulo; potência por quadrados binários | expoente unsigned |
| `gcd(a,b)` (friend/global) | MDC de valores absolutos | `gcd(0,0) = 0` |
| `to_decimal()` | impressão decimal sem fluxo | única forma de virar string |
| operadores de comparação completos | ordena por sinal, depois magnitude | simétricos todos (`<=` etc. definidos) |
| `hash_integer` / `std::hash<Integer>` | hash estável | noexcept |

Saída real (tour): `7.divmod(3)` = quociente 2, resto 1; `igcd(12,18)=6`;
bigint de 30 dígitos: `limbs=4`, `fits_long_long=false`.

## `class Rational` — quociente normalizado p/q de Inteiros arbitrários

Normalizado na construção (gcd=1, sinal no numerador; denominador nunca negativo). Default = 0/1.
Construtores `long long` são EXPLÍCITOS de propósito (numeral escondido atrás de conversão implícita
foi rejeitado pelo dono). Acessores devolvem `const Integer&`; quem quer long long chama
`to_long_long()` e aceita a exceção. Predicados: `is_zero/is_one/is_negative/is_integer/sign`.
Ordenação por produto cruzado EXATO (`operator<` friend; os demais derivados). `igcd(a,b)` global.

Saída real: `Rational(3,9)` imprime canônico `1/3`, `is_integer()=false`.

## `class Numeric` — payload aproximado da AST (ilha D29)

A ÚNICA porta de double para dentro do projeto; sempre explícita (`Numeric(double)` explicit).

| Membro | Semântica |
|---|---|
| `value()`, `is_zero()`, `is_finite()` | consultas IEEE diretas |
| `approximately_equal(other, tol=1e-12)` / `compare(other, tol)` | comparação com tolerância NOMEADA — deliberadamente NÃO há `operator==` (0.1+0.2 ≠ 0.3 seria mentira) |
| `operator+ - * /` | propaga NaN/Inf previsível (IEEE) |
| `to_string(decimals=6)` | impressão decimal controlada; casas são parâmetro |

Constantes legíveis: `kDefaultTolerance=1e-12`, `kDisplayDecimals=6`, `kDisplayDecimalPlaces=6u`.

## `class NumericValue` `[FACADE]` — número operável (variant<Rational,double>)

Armazenamento unificado: exatamente UM domínio por valor. **Construção implícita permitida** nos
três mundos (arbitragem do dono: "use recursos do C++"):

```cpp
NumericValue i5 = 5;              // int   -> kind()==Integer (sobrecarga EXATA evita ambiguidade)
NumericValue r13 = Rational(1,3); //       -> kind()==Rational (den!=1)
NumericValue d = 2.5;             // double-> kind()==MachineReal
```

- Fábricas estáveis: `NumericValue::{integer,rational,machine}`.
- `kind()` carrega SEMPRE o rótulo honesto do destino; `is_machine()/is_exact()` derivam do variant.
- `to_rational()`: presente somente em Integer/Rational; em MachineReal é AUSÊNCIA nomeada
  (não existe caminho silencioso de volta à exatidão).
- `to_double()`: explícita, qualquer mundo; `nullopt` quando p/q está fora do alcance de double.
- `numeric_kind_name`: `"integer" | "rational" | "machine-real"` (saída real).

### Promoção (tabela §10 da spec)

| Operação | Regra | Recusa |
|---|---|---|
| `numeric_add/sub/mul` | Integer+Integer→Integer; *_+Rational→Rational; qualquer+MachineReal→MachineReal | todas devolvem `std::optional<NumericValue>`: promoção mista fora do alcance de `double` → `nullopt` (ausência); exato+exato nunca é `nullopt` |
| `numeric_div` | mesma promoção | denominador ZERO (exato ou MachineReal, em qualquer posição) ou promoção mista fora de `double` → `std::optional` vazio (ausência); jamais inf/NaN disfarcado |
| `numeric_neg` | inverte sinal | devolve `std::optional<NumericValue>` (inalcançável em `nullopt` hoje) |

> As cinco operações passaram de retorno direto para `std::optional` no fix P0 #1/#2
> (`docs/fix_numeric_facade_optional.md`): antes, promoção mista fora de `double` devolvia
> zero exato silencioso e `numeric_div` com operando esquerdo MachineReal dereferenciava
> `nullopt` (UB).
| `numeric_accepts(Rational)` → `NumericFacadeBoundary{accepted, refusal}` | fronteira facade↔API-exata-grande | recusa nomeada `"inteiro_fora_de_long_long"` (saída real) |

Promoções mistas reais: `5 + 1/3 → rational, val=16/3`; `5 + 2.5 → machine-real, 7.5`.

### Reconhecimento racional (`recognize_rational`)

`recognize_rational(value, tolerance, max_denominator)` → `RationalRecognition{representative?, achieved_error}`.
Convergentes de fração contínua: melhor representante racional canônico dentro da tolerância.
HONESTIDADE: o veredicto compara em floating point, logo o resultado tem SEMÂNTICA ESTIMADA —
reconhecer NÃO promove a exato (payload continua aproximado). `nullopt` = nenhum representante na
tolerância (ausência nomeada, jamais palpite). Saída real: π~ → `355/113`, erro ≈ 0 (< 1e-6).

### Bordas AST↔facade (`core/numeric_core.hpp`)

Include EXPLÍCITO necessário (fora do guarda-chuva umbrela).

- `numeric_from_expression(e)` → `NumericFromExpression{value?, refusal}`:
  aceitos: nós Racional dentro de long long, e nó Numeric (volta como MachineReal).
  Refusals nomeados (`NumericRefusal`, saída real): símbolo/forma composta/constante simbólica →
  `"nao_numerico"` (π NÃO dobra em número sem prova); bigint além de long long → `"fora_de_long_long"`;
  ±∞/indeterminado → `"estendido"` (nunca disfarcado em double).
- `expression_from_numeric(v)` → `std::optional<Expression>`: Integer/Rational voltam por
  `number()/rational()` (exatos); MachineReal volta rotulado `~` via `approximate()`
  (saída real: `~2.500000`). `nullopt` somente quando o mundo exato não cabe no contrato da facade.

## `class RationalInterval` `[F5]` — aritmética intervalar EXATA sobre extremos em Q

O intervalo é o conjunto, não aproximação dele: opera/fecha por COMPOSIÇÃO FINITA DE EXTREMOS,
sem arredondamento direcionado. Saídas fora de Q são recusa nomeada.

| Função | Semântica | Recusa |
|---|---|---|
| `RationalInterval::build(lo, up)` → `optional` | validada na fábrica | `up < lo` → nullopt (invariante: o tipo nunca existe mal-formado); motive com `interval_order_valid(lo,up)` |
| `lower()/upper()/is_point()` | extremos; degenerado == ponto exato | default `RationalInterval{}` = ponto `[0,0]` |
| `add/sub/mul/neg/scale` | fechadas em Q (mul = mín/máx dos 4 produtos) | sempre sonoras: resultado ⊇ conjunto verdadeiro, PROVADO |
| `div(other)` → optional | — | divisor contendo 0 → nullopt (`ZeroNoIntervalo`) |
| `pow(n>=0)` → optional | produto repetido fechado | expoente negativo fora do contrato |
| `sqrt()` → optional | extremo-a-extremo | SÓ quando ambos os extremos são quadrados perfeitos; senão `RaizNaoPerfeita` (√2 sairia de Q — v1 não approximationa) |
| `disjoint/overlaps/intersection→optional/contains(ponto)` | relations exatas decidíveis em Q, sem epsilon | interseção vazia → nullopt |

Recusas nomeadas (`IntervalRefusal` + `interval_refusal_name`): `Accepted`, `OrdemInvalida`,
`ZeroNoIntervalo`, `RaizNaoPerfeita`.

Saídas reais (probe): `[0,1]+[2,3]=[2,4]`; `[0,1]*[2,3]=[0,3]`; `sqrt([4,9])=[2,3]`;
`sqrt([2,3])=nullopt`; divisão por `[-1,1]` nula; `pow([0,2],3)=[0,8]`. Vínculo vivo: witnesses
`[lo,hi]` de `numeric/roots.cpp` são pares ordenados exatos que este tipo dá operação.

## Notas do auditor

1. `NumericValue` não oferece `pow`/potenciação — apenas add/sub/mul/div/neg. Expoentes vivem na
   AST/facade exata, não aqui (superfície mínima declarada, mas surpreende quem vem de CAS).
2. [CORRIGIDO — P0 #1/#2] `numeric_div` devolvia optional enquanto `numeric_add` nunca falhava:
   a assimetria era o sintoma — `numeric_add` devolvia zero silencioso fora de `double` e
   `numeric_div` tinha UB com operando esquerdo MachineReal. As cinco operações agora
   devolvem `std::optional<NumericValue>` (ver `docs/fix_numeric_facade_optional.md`).
3. `Approximation::trustworthy()`/`trusted_value()` (módulo numeric/value.hpp, documentado em
   [numeric.md](numeric.md)) são a leitura sonora canônica: o default `Approximation{}` carrega
   value=Rational() — um zero-mágico — e `trusted_value(default)` devolve nullopt (pinado em goldens).
4. `Rational` não tem `format()` próprio; a impressão canônica estável é `num/denom` via
   `to_decimal()` (convenção do tour).