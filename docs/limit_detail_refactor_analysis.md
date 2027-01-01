# Refatoração de `limit_detail.cpp` — análise e plano

> Status: **documentado, ainda não implementado** ao momento da escrita.
> Implementação deve ser incremental, em lotes de baixo risco primeiro,
> sem mudança de comportamento matemático, com build + testes a cada lote.
> Este documento consolida a análise feita sobre a branch `v2`.

## Estado atual

`src/calculus/limit_detail.cpp` (branch `v2`):

| Métrica | Valor |
|---|---:|
| Linhas | 3.423 |
| Tamanho | 174 KB |
| Funções | 90+ |

O principal problema identificado: **repetição de estruturas de algoritmos
para tratar casos matemáticos diferentes**. O objetivo é atacar isso em
três frentes:

1. Reduzir a quantidade de funções.
2. Reduzir a duplicação de código-fonte.
3. Reduzir o código de máquina gerado pelo compilador.

> Contexto do módulo: o último lote de otimização do `calculus`
> (`a1bffb97`) já redistribuiu `integrate.cpp` (5541 → 853 linhas de
> dispatch + 8 TUs por família) e `vector_ops_theorems.cpp`
> (3961 → 11 TUs). `limit_detail.cpp` é o maior `.cpp` restante do módulo.

## 1. Unificar as funções `*_tail()` ⭐ (primeira prioridade)

Hoje existem várias funções especializadas:

```cpp
exponential_tail()
constant_base_power_tail()
arctan_tail()
log_tail()
log_power_ratio_tail()
erf_tail()
ei_fn_tail()
si_fn_tail()
log_combination_add_tail()
gamma_limit_fn_tail()       // retorna PointResult, não std::optional<Expression>
```

Várias executam praticamente as mesmas etapas:

1. Identificar a função matemática.
2. Extrair o argumento.
3. Verificar se é uma expressão afim.
4. Determinar o sinal da inclinação.
5. Determinar o sentido do infinito.
6. Retornar o resultado correspondente.

### Sugestão: regras orientadas a dados

Para funções com comportamento conhecido no infinito:

| Função | −∞ | +∞ |
|---|---:|---:|
| ArcTan | −π/2 | π/2 |
| Erf | −1 | 1 |
| Si | −π/2 | π/2 |
| Ei | 0 | +∞ |
| Exp | 0 | +∞ |

Representação proposta com uma tabela `constexpr`:

```cpp
enum class TailValue : uint8_t {
    Zero,
    One,
    NegOne,
    HalfPi,
    NegHalfPi,
    PosInf
};

struct TailRule {
    FnKind fn;
    TailValue negative;
    TailValue positive;
};

constexpr TailRule tail_rules[] = {
    {FnKind::ArcTan, TailValue::NegHalfPi, TailValue::HalfPi},
    {FnKind::Erf,    TailValue::NegOne,    TailValue::One},
    {FnKind::Si,     TailValue::NegHalfPi, TailValue::HalfPi},
    {FnKind::Ei,     TailValue::Zero,      TailValue::PosInf},
};
```

E um único algoritmo para os casos compatíveis:

```cpp
std::optional<Expression> affine_fn_tail(
    const Expression& expr,
    const Expression& var,
    ExtendedKind kind)
{
    if (expr.type() != identity_of(FunctionalNodeType::Fn) ||
        ast_arg_count(expr) != 1)
        return std::nullopt;

    for (const auto& rule : tail_rules) {
        if (rule.fn != expr.fn_kind())
            continue;

        auto slope = affine_slope_sign(ast_arg_at(expr, 0), var);

        if (!slope || *slope == 0)
            return std::nullopt;

        const int side =
            kind == ExtendedKind::PosInfinity ? 1 : -1;

        return materialize(
            *slope * side > 0
                ? rule.positive
                : rule.negative
        );
    }

    return std::nullopt;
}
```

O exemplo ilustra o núcleo compartilhado. **Ainda é necessário preservar as
restrições específicas de domínio, identidade da função, coeficientes e
formas afins aceitas atualmente.**

### ⚠️ Ressalvas verificadas no código atual

A unificação não é drop-in — as funções atuais diferem em pontos reais:

- `arctan_tail`, `ei_fn_tail` e `si_fn_tail` usam `affine_slope_sign`
  (sinal de inclinação, aceita inclinações irracionais).
- `erf_tail` e `log_tail` usam `calc_detail::affine_shape` (só inclinação
  racional), e `log_tail` ainda trata `log(|afim|)` e só decide em `+∞`.
- `arctan_tail`/`erf_tail` aceitam fator de escala racional **e** constantes
  positivas conhecidas (`known_positive_pow_constant`, ex.: `√π/2`) mantidas
  simbolicamente em `rest`; `log_tail` só aceita escala racional.
- `exponential_tail` e `constant_base_power_tail` têm lógica própria
  (expoente polinomial de grau ≥ 2, dominância, torres de potência) e
  **não** cabem nesta tabela.
- `log_power_ratio_tail` e `log_combination_add_tail` decidem razões/
  combinações de vários fatores, não um único átomo afim.
- `gamma_limit_fn_tail` retorna `PointResult` (com `accum_bounds`), não
  `std::optional<Expression>`.

**Vantagem, quando aplicada às funções compatíveis:** adicionar uma nova
função matemática compatível passa a exigir apenas uma entrada na tabela.

## 2. Unificar `eval_add()` e `eval_mul()`

Linhas 73–102 de `limit_detail.cpp`. As duas funções são praticamente
idênticas. As únicas diferenças relevantes são:

| | Add | Mul |
|---|---|---|
| Identidade | 0 | 1 |
| Operação | `canon_rat_add` | `canon_rat_mul` |

Substituir ambas por:

```cpp
EvVal eval_nary(
    const Expression& args /* ou std::vector<Expression> */,
    const Expression& var,
    const Rational& target,
    AlgebraicNodeType op)
{
    const bool mul = op == AlgebraicNodeType::Mul;

    Rational acc(mul ? 1 : 0);
    EvVal failure;
    bool complete = true;

    for (const auto& arg : args) {
        const auto part = eval_at(arg, var, target);

        if (!status_is(part, EvStatus::Value)) {
            complete = false;
            failure = merge_status(failure, part);
            continue;
        }

        acc = mul
            ? canon_rat_mul(acc, part.value)
            : canon_rat_add(acc, part.value);
    }

    return complete
        ? ev_value(acc)
        : EvVal{failure.status, acc};
}
```

No `eval_at()`:

```cpp
case AlgebraicNodeType::Add:
case AlgebraicNodeType::Mul:
    return eval_nary(expression.args(), variable, target, op);
```

Aqui `op` seria o subtipo algébrico já convertido antes do `switch`
(na prática, basta passar um booleano `is_mul`, já que o `switch` atual
separa os dois casos).

Isso preserva inclusive a lógica de acumulação parcial e propagação de
erros. **Redução: 2 funções → 1.**

## 3. Eliminar a duplicação de `infinite_limit()`

Linhas 3128–3202 de `limit_detail.cpp`. O trecho repete continuamente:

```cpp
if (const auto value = alguma_tail(...)) {
    result.status = LimitStatus::Exists;
    result.value = *value;

    TRACE_STEP(...);

    return result;
}
```

São dez blocos consecutivos seguindo esse padrão (caudas de
`exponential`, `constant_base_power`, `arctan`, `log`, `erf`, `ei`, `si`,
`log_combination`, `log_power_ratio` e `composite`).

### Sugestão: tabela de estratégias

```cpp
using TailFn = std::optional<Expression>(*)(
    const Expression&,
    const Expression&,
    ExtendedKind
);

struct Strategy {
    TailFn evaluate;
    const char* trace;
    const char* description;
};

static constexpr Strategy strategies[] = {
    {exponential_tail,           "limit/exp_tail",       "..."},
    {constant_base_power_tail,   "limit/pow_tail",       "..."},
    {arctan_tail,                "limit/arctan_tail",    "..."},
    {log_tail,                   "limit/log_tail",       "..."},
    {erf_tail,                   "limit/erf_tail",       "..."},
    {ei_fn_tail,                 "limit/ei_fn_tail",     "..."},
    {si_fn_tail,                 "limit/si_fn_tail",     "..."},
    {log_combination_add_tail,   "limit/log_combination","..."},
    {log_power_ratio_tail,       "limit/log_power_ratio","..."},
};
```

O processamento inteiro ficaria assim:

```cpp
for (const auto& strategy : strategies) {
    auto value = strategy.evaluate(expression, variable, kind);

    if (!value)
        continue;

    result.status = LimitStatus::Exists;
    result.value = *value;

    TRACE_STEP(strategy.trace, expression, *value, strategy.description);

    return result;
}
```

Manter `composite_tail()` separado porque recebe `CanonBudget&`.

**Cuidados:** preservar a **ordem** da tabela (o primeiro `*_tail` que
decide vence — a ordem atual é parte do comportamento), as mensagens
originais de rastreamento e a compatibilidade da macro `TRACE_STEP`.
**Redução estimada: 40–55 linhas.**

Há um custo potencial de chamadas indiretas. Para desempenho, a
preferência é combinar esta ideia com o despacho por tipo da próxima
seção.

## 4. Usar o próprio AST para selecionar o algoritmo ⭐

Hoje `infinite_limit()` tenta várias estratégias sequencialmente. Para
`erf(2*x + 1)`, por exemplo, o fluxo pode tentar reconhecer exponenciais,
potências, arco-tangente e logaritmos antes de chegar a `erf_tail()`.

A biblioteca já possui `NodeFamily`, `FnKind` e `AlgebraicNodeType`, que
podem selecionar o algoritmo:

```cpp
switch (expr.fn_kind()) {
    case FnKind::ArcTan:
    case FnKind::Erf:
    case FnKind::Si:
    case FnKind::Ei:
        return affine_fn_tail(expr, var, kind);

    case FnKind::Log:
        return log_tail(expr, var, kind);

    default:
        return std::nullopt;
}
```

Aplicado após verificar que o nó é `Fn`. Para produtos, primeiro extrair
os coeficientes e identificar a função principal.

Isso pode evitar: percorrer repetidamente a mesma árvore, criar múltiplos
`std::vector`, executar vários `canon_flatten()`, repetir verificações de
tipo e recalcular propriedades do mesmo argumento.

**⚠️ Ressalva:** muitas caudas aceitam `Mul` com escala (ex.: `c·arctan(u)`)
e `exponential_tail` aceita soma de exponenciais — o despacho por tipo do
nó-raiz sozinho não basta; ele precisa conviver com a decomposição de
produtos da seção 5, sem descartar as verificações de domínio atuais.

**Potencial:** melhorar simultaneamente tamanho e desempenho.

## 5. Extrair a decomposição de produtos uma única vez

`arctan_tail()`, `log_tail()` e `erf_tail()` têm variações deste código:

```cpp
std::vector<Expression> factors;

canon_flatten(
    expression,
    identity_of(AlgebraicNodeType::Mul),
    factors
);

if (factors.empty())
    factors.push_back(expression);

Rational scale(1);
```

Representação compartilhada proposta:

```cpp
struct ScaledFunction {
    Rational scale{1};
    Expression function;
    std::vector<Expression> constants;
};

std::optional<ScaledFunction>
split_scaled_function(const Expression& expr);
```

Assim:

```cpp
auto term = split_scaled_function(expr);

if (!term)
    return std::nullopt;

switch (term->function.fn_kind()) {
    case FnKind::ArcTan:
    case FnKind::Erf:
        // Tratamento compartilhado
        break;

    case FnKind::Log:
        // Restrições específicas
        break;

    default:
        return std::nullopt;
}
```

O arquivo já possui estruturas parecidas:

```cpp
FactorMono
ExpTerm
QuotientShape
ReciprocalData
LeadingTerm
```

**Investigação prévia:** verificar quanto dessas representações pode ser
reaproveitado antes de criar uma nova.

## 6. Remover o template de L'Hôpital

Linhas 2813–2876 de `limit_detail.cpp`. Atualmente:

```cpp
template <typename Recurse>
std::optional<PointResult> lhopital_core(...)
```

Com dois wrappers:

```cpp
lhopital_rational()
lhopital_symbolic()
```

Cada wrapper passa uma lambda diferente. Isso permite ao compilador gerar
duas especializações do mesmo algoritmo.

### Alternativa proposta

Fazer o núcleo retornar apenas a expressão derivada:

```cpp
std::optional<Expression> lhopital_transform(
    const Expression& expr,
    const Expression& var,
    const Expression& target,
    int depth)
{
    if (depth >= 3)
        return std::nullopt;

    const auto [num, den] = split_num_den(expr);

    // Preservar todas as validações atuais.

    const auto dn = differentiate(num, var);
    const auto dd = differentiate(den, var);

    if (dn.is_null() || dd.is_null())
        return std::nullopt;

    auto ratio = calc_detail::fold_exact(
        make_mul({dn, make_pow(dd, number(-1))})
    );

    if (ratio.is_null())
        return std::nullopt;

    return ratio;
}
```

A recursão fica no próprio chamador:

```cpp
if (auto ratio = lhopital_transform(
        expr, var, canon_rat_expr(target), depth))
{
    return finite_limit(
        *ratio, var, target,
        direction, budget, depth + 1
    );
}
```

E analogamente para o caso simbólico.

**Resultado:** 3 funções → 1; eliminação das lambdas; eliminação do
template; menos parâmetros no núcleo; possível redução do código compilado.

**Cuidados ao implementar:** preservar a checagem `vanishes_at` (0/0),
`free_of` (num/den constantes), `smooth_for_lhopital`, o `TRACE_STEP` e o
teto `depth >= 3`.

## 7. Simplificar funções auxiliares triviais

Existem funções como:

```cpp
EvVal unsupported() {
    return EvVal{};
}

CanonPoly poly_one() {
    return poly_const(Rational(1));
}

CanonPoly poly_zero() {
    return poly_const(Rational(0));
}

bool status_is(const EvVal& value, EvStatus status) {
    return value.status == status;
}
```

Algumas poderiam ser substituídas diretamente (`return {};`,
`if (part.status != EvStatus::Value)`, etc.) ou mediante construtores
apropriados.

**Prioridade baixa:** com otimizações habilitadas, o compilador
provavelmente já elimina boa parte dessas chamadas.

## 8. Reduzir os comentários repetitivos

Das 3.423 linhas, aproximadamente **1.048 linhas são comentários ou
espaços em branco**, segundo uma contagem textual simples — cerca de
**31% do arquivo**. Há muitos blocos Doxygen para funções privadas e
bastante documentação de histórico de implementação:

```cpp
/**
 * @details ...
 * @param ...
 * @param ...
 * @return ...
 * @note ...
 */
```

Sugestão:

- Manter Doxygen nas interfaces do `.hpp`.
- Manter justificativas matemáticas importantes.
- Manter restrições de domínio.
- Mover histórico de desenvolvimento para documentação externa.
- Remover comentários que apenas descrevem a assinatura.

Reduziria bastante o arquivo **sem alterar o comportamento matemático**
(comentários não aumentam o código de máquina).

## 9. Otimizar especificamente o binário gerado

Se a preocupação também é o tamanho do executável, testar (não aplicar
cegamente):

```cmake
target_compile_options(algebra PRIVATE
    -Os
    -ffunction-sections
    -fdata-sections
)

target_link_options(algebra PRIVATE
    -Wl,--gc-sections
)
```

Onde `algebra` representa o nome do target e as opções de link devem ser
aplicadas ao target final compatível.

Também testar LTO:

```cmake
set_property(
    TARGET algebra
    PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE
)
```

E `-Oz`, caso suportado pelo compilador utilizado.

### Como descobrir quais funções realmente ocupam espaço

```bash
nm -S --size-sort -C limit_detail.cpp.o | tail -30
```

```bash
size -A limit_detail.cpp.o
```

Também verificar as 26 ocorrências de `TRACE_STEP`. Dependendo da
implementação da macro, as mensagens podem ocupar espaço em `.rodata`
mesmo em builds de produção.

## 10. Estimativa de redução

Estimativas de refatoração, ainda sem implementar ou compilar as
mudanças. Há sobreposição entre algumas delas.

| Refatoração | Redução estimada de linhas |
|---|---:|
| Unificação das regras de infinito | 100–180 |
| Despacho de estratégias | 40–55 |
| Unificação de `eval_add`/`eval_mul` | 10–20 |
| Simplificação de L'Hôpital | 25–40 |
| Decomposição compartilhada de produtos | 40–80 |
| Simplificação de auxiliares | 20–50 |
| Redução de documentação repetitiva | 350–600 |

Meta inicial proposta:

| Métrica | Atual | Meta |
|---|---:|---:|
| Linhas | 3.423 | 2.400–2.800 |
| Funções | 90+ | 70–80 |
| Tamanho do fonte | 174 KB | 120–145 KB |

Uma estimativa confiável da redução do binário dependeria de compilação
e medição.

## Recomendação de arquitetura

Evoluir para uma arquitetura baseada em **reconhecimento de padrões +
regras matemáticas declarativas**:

```text
                    limit()
                       │
         ┌─────────────┴─────────────┐
         │                           │
    finite_limit              infinite_limit
         │                           │
    ├── avaliação exata         ├── classificação AST
    ├── racional                ├── regras tabeladas
    ├── continuidade            ├── dominância
    ├── cancelamento            └── composição
    └── L'Hôpital
                      │
              Núcleo compartilhado
                      │
              ├── extract_scale
              ├── split_num_den
              ├── affine_shape
              ├── constant_sign
              └── leading_term
```

O próprio projeto já usa esse conceito com `special_value_rule` e
`num_detail.hpp`. A filosofia é a mesma para os limites no infinito:
criar uma tabela `limit_rules` com os comportamentos conhecidos, para
que adicionar `tanh`, `erfc`, `sinh`, `cosh` e outras funções especiais
compatíveis exija cadastrar uma regra, e não escrever mais uma função
C++ inteira por caso.

## Plano de execução incremental

Ordem de ataque (baixo risco → alto risco), sempre sem mudança de
comportamento e com build + testes entre lotes:

- [x] **Lote 1 — mecânico, seguro:** `eval_add`/`eval_mul` → `eval_nary`;
      tabela de estratégias em `infinite_limit()` (preservando ordem e
      mensagens de `TRACE_STEP`); remoção do template de L'Hôpital
      (`lhopital_transform` + recursão nos wrappers).
- [x] **Lote 2 — decomposição compartilhada:** helper `split_scaled_fn`
      para `arctan_tail`/`erf_tail` (preservando as diferenças de
      `affine_shape` vs. `affine_slope_sign` e a checagem de identidade
      do arctan); helper `bare_affine_slope_side` para
      `ei_fn_tail`/`si_fn_tail`. `log_tail` ficou de fora de propósito:
      só aceita escala racional (sem `rest`), trata `log(|afim|)` e só
      decide em `+∞` — um helper genérico exigiria mais flags que ganho.
- [x] **Lote 3 — tabela de regras de infinito:** unificadas
      `arctan_tail`/`erf_tail`/`ei_fn_tail`/`si_fn_tail` atrás do núcleo
      `affine_fn_tail` + tabela `tail_rules` (`TailRule{fn, SlopeMethod,
      Decomposition, require_empty_identity, Materialization}`) em
      `src/calculus/limit_detail.cpp`, preservando ordem/mensagens de
      `tail_strategies`, `affine_shape` (erf) vs `affine_slope_sign`
      (demais), identidade só no arctan, `scale==0` só em regras
      escaladas finitas, `rest` de constantes positivas conhecidas e a
      materialização exata (`±c·π/2`, `±c`, `0/+∞`); `bare_affine_slope_side`
      removida. Mantidas separadas: `log_tail` (+∞ apenas, `log(|afim|)`,
      só escala racional), `exponential_tail` (dominância/polinômio ≥ 2),
      `constant_base_power_tail` (classificação de base/torres),
      `log_power_ratio_tail` e `log_combination_add_tail` (vários fatores)
      e `gamma_limit_fn_tail` (`PointResult`). Resultado: `limit_detail.cpp`
      3380 → 3449 linhas (núcleo parametrizado + comentários de domínio);
      build + 76/76 testes verdes.
- [ ] **Lote 4 — limpeza:** auxiliares triviais e comentários repetitivos
      (somente depois dos lotes anteriores estarem estáveis).
- [ ] **Lote 5 — binário:** medir com `nm`/`size` antes de qualquer
      `-Os`/`-Oz`/LTO; nenhuma flag global sem benchmark.

Critério de aceite por lote: build do preset de desenvolvimento e
`ctest` completo verdes, sem alteração nos resultados dos testes de
limites.
