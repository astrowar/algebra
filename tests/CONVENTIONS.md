# Convenções da suíte de testes SymMath

Este documento é a fonte única das regras de **nomenclatura**, **metodologia** e **uso das APIs**
para tudo sob `tests/**` e para os `examples/` registrados no ctest. Regra por linha, com exemplo
certo × errado. Gate correlato: `python tools/function_length.py --check` vale para testes também
(corpo ≤ 30 linhas).

---

## 1. Nomenclatura

**R1 — IDs de grupo (`group(...)`) são `snake_case` ASCII minúsculo.** Separador único `_`;
prefixo de família/ID quando houver (`sld03_…`, `dec04_…`, `equ001_…`, `trg05_…`). Sem acentos,
hífens, espaços, dois-pontos ou maiúsculas no ID.

- certo: `group("fabricas_transcendentes")`, `group("sld03_normalizacao_monica")`
- errado: `group("fabricas-transcendentes")`, `group("ABSTRATA: predicado recusado")`,
  `group("CAL-001 regressão (polo interior)")`

Normalização mecânica de rótulos legados: minúsculas, remove acentos, todo caractere não
`[a-z0-9]` vira `_`, runs colapsados, bordas aparadas. O contexto humano do rótulo antigo não se
perde: vive no comentário acima do bloco e nas descrições de check.

**R2 — Nomes de suíte (`SYM_MATH_REGISTER`) e famílias são âncoras: não renomear por cosmética.**
O nome da suíte é o id histórico do antigo binário `module_*` (citado em commits/docs); a família
(`core|algebra|engine|calculus|solver|adversarial|linalg|cross_domain|scenarios|regressions|corpus`)
é o filtro que o ctest usa. O mapeamento nome→família vive em dois lugares combinados: a linha
`SYM_MATH_REGISTER(name, family, fn)` no fim de cada arquivo de teste e o `foreach(add_test …)`
do `CMakeLists.txt`. Mudou um sem o outro = portão vermelho imediato.

- certo: `SYM_MATH_REGISTER("algebra_expand_factor", "algebra", symmath_suite_algebra_expand_factor)`
- errado: inventar nome novo dentro de um arquivo já registrado (quebra filtros do ctest).

**R3 — Alvos ctest (`contract_*`, `math_*`, `net_*`, gates, demos) são estáveis.** Docs e TODO os
citam; renomear alvo exige mover todas as citações no mesmo lote. Cosmético não justifica.

**R4 — Golden e valor esperado NUNCA muda por normalização de nome.** Se uma regra cosmética tocasse
uma string que aparece em golden/saída esperada, PARA-se nesse item e registra-se: saída observável
não muda por causa de estética.

**R5 — O corpus de rede (`tests/net/net_corpus.hpp`: `id`, `categoria`, campos `known_defect`,
`GAP`, `ausencia`) é imune a renomeação.** O runner reimprime esses campos no emit JSONL consumido
por `tools/audit/verify_net_cases.py` (contrato documentado em `docs/tests/runner_schema.md`);
renomear campo/valor interno do corpus quebra o verificador externo. Os tokens estruturais
`[KNOWN-DEFECT:ID]` e `GAP` no log são igualmente verbais.

**R6 — Descrições de check (`check(cond, desc)`) são prosa pt-BR livre.** Não seguem R1 (não são
IDs); mantêm acentos e legibilidade. Casos novos nomeiam a decisão exercitada (`DEC-xx`, `BUG-nn`,
IDs de auditoria) para que o caso continue achável quando a decisão mudar.

---

## 2. Metodologia obrigatória por caso

**M1 — Esperado calculado POR OUTRO MEIO.** Nunca derivado/copiado da saída do código sob teste:
racionais exatos à mão; decimais/trig contra a stdlib do host; magnitudes altas via gate externo
(mpmath/SymPy ≥ 50 dígitos); substituição direta onde fecha simbolicamente.

**M2 — Tolerâncias canônicas vivem num ÚNICO lugar: `tests/harness.hpp`.**

| Classe | Constante no harness | Valor |
|---|---|---|
| inteiro/racional exato | *(igualdade estrutural — sem epsilon)* | exato |
| decimal/trig | `tol_decimal` | 1e-10 |
| derivada/integral numéricas | `tol_numeric` | 1e-7 |
| complexo | `tol_complex` | 1e-6 |

Nenhuma comparação numérica usa literal solto no corpo do teste: usa-se a constante do harness.
Tolerância MAIS estrita que a canônica é permitida, mas exige `constexpr` nomeado com justificativa
no comentário (precedente: raio tipado de `nintegrate`). Proibido comparar flutuante com `==`
(exceto no caminho racional/exato, que é comparação estrutural, não numérica).

- certo: `check(std::fabs(evaluated - 6.0) < tol_decimal, "…")`
- errado: `check(std::fabs(evaluated - 6.0) < 1e-10, "…")` (literal espalhado)

**M3 — Recusa/ausência é AFIRMAÇÃO, nunca subproduto.** Entrada inválida: `EXPECT_REJECT(stmt, desc)`
(veja A2). Ausência matemática: afirma-se a AUSÊNCIA (Expressão nula, `try_*() == nullopt`, status
explícito) — e AUSÊNCIA nunca falha o teste. Atenção: um `{}`/`nullopt` **sem** asserting do canal
de procedência NÃO prova ausência (BUG-17/DEC-15): assert também o status
(`SolveStatus`, `ProjectionStatus`, `SolveProvenance`, `FailureKind`, condições declaradas).

- certo: `auto prov = solve_values_with_status(eq, x); check(prov.proven_empty(), "…recusa provada…")`
- errado: `check(solve_values(eq, x).empty(), "…recusou…")` (colapsa prova × não-suportado × parcial)

**M4 — Forma × valor: um assert por intenção.** Contrato de FORMA (dump canônico é o contrato, D4)
→ `check_dump(expr, "forma_esperada", desc)`. Valor numérico → comparação com tolerância canônica
(M2). Proibido checar só substring/string quando existe forma canônica verificável, e vice-versa
(nunca comparar dump como "conteúdo" quando o contrato é número).

**M5 — Verificador externo: UM gate.** Casos que precisam de oráculo independente (SymPy/mpmath)
entram na tabela `NetCase` (`tests/net/net_corpus.hpp`) e são julgados pelo gate único
`net_external_verify` via `--emit`. Caso novo needing oracle NÃO vira ctest solto nem script avulso.

---

## 3. Uso das APIs

**A1 — Construção normal = fábricas públicas tipadas** (`symbol`, `number`, `rational`, `add`,
`mul`, `make_pow`, Assumption tipadas…). Parsing (`parse_expression`) só onde o próprio contrato
testado É o parsing (ou no parser DSL do corpus, que replica o contrato documentado).

**A2 — Entrada inválida: SEMPRE `EXPECT_REJECT(statement, description)`.** Try/catch direto em
teste de produto é proibido: duplica a política dos dois modos de compilação no ponto do teste.
`SYMMATH_NO_EXCEPTIONS` é o caminho embarcado — a library NUNCA lança (usa `reject()`/
`reject_overflow()`); o macro já cobre os dois modos (mede lançamento com exceções; registra a
limitação sem elas).

- certo: `EXPECT_REJECT(symbol("x#1"), "marcador do gerador é recusado")`
- errado: `try { symbol("x#1"); } catch (const std::domain_error&) { ok = true; }`

**A3 — Headers internos (`internal/*.hpp`, `*_detail.hpp`) só com justificativa no include.**
Precedentes legítimos: leitura direta do canal único (stack budget D4), pins da camada canônica
compartilhada (`poly_canon`), conferência independente (`rational_to_double`). Existe caminho
público equivalente? Então use-o — testar comportamento pela interna quando a pública cobre é
desvio. Comente o Porquê na linha do include.

**A4 — Texto do produto sai por `symmath::format()` / `format_into()`.** A library não expõe
streaming; programas de exemplo/impressão montam saída com a API canônica de texto e despejam via
`fwrite`/`printf` — sem `<iostream>` (peso de ~700 KB stripped no link; ver cadeia de medição do
perfil embarcado).

**A5 — Status/procedência antes de valor.** Antes de afirmar qualquer solução, leia o canal novo
(`SolveProvenance{status,failure,conditions}`, `ProjectionStatus`…) e affine o que ele prova; APIs
lossy antigas permanecem testadas, mas os casos novos usam o canal completo (precedente BUG-17).

---

## 4. Estrutura de arquivo de teste válido

```cpp
// tests/modules/<familia>_<tema>_test.cpp
#include "../harness.hpp"            // ou "harness.hpp" conforme profundidade
using namespace symmath::testing;    // check/check_dump/group/EXPECT_REJECT/X()/Y()/N()

void test_<tema>() {                 // corpo ≤ 30 linhas (gate function_length vale aqui)
  group("<familia>_<tema>");         // R1: snake_case ascii
  // M1: esperado calculado por outro meio — comente QUAL meio.
  check(cond, "<desc pt-BR com DEC/BUG citado>");
}

// Registro NO FIM do arquivo (R2): name = id histórico, family = filtro do ctest.
SYM_MATH_REGISTER("<name>", "<family>", symmath_suite_<name>)
```

Proibido: `main()` em arquivo de teste (só nos drivers `run_*.cpp`); contagem manual de verificações
(o harness conta e imprime `suite_resumo`); segundo harness/cópia de helpers de contagem.

---

## 5. Demos e examples registrados no ctest

**D1 — Demo é programa SELF-VERIFICANDO**: sai `rc != 0` se algum check interno falhar; host-only;
fora dos loops de perfil embarcado (não toca as medições HY-03).

**D2 — Impressão pela API de texto canônica (A4)** nos exemplos que participates da cadeia de
medição (`api_tour`). Demos host-only podem imprimir via stream do host desde que mantenham D1 e a
saída seja determinística.

**D3 — Conteúdo visível de example registrado é observável**: conversões de infraestrutura (troca de
sink, refator) PROVAM saída byte-idêntica contra log de referência capturado antes da mudança.

---

## 6. Onde fica o que

| Coisa | Lugar canônico |
|---|---|
| Macros/funções de asserção, contadores | `tests/harness.hpp` |
| Tolerâncias canônicas | `tests/harness.hpp` (`tol_decimal`/`tol_numeric`/`tol_complex`) |
| Registro nome→família de suíte | linha `SYM_MATH_REGISTER` de cada arquivo + `CMakeLists.txt` |
| Casos da rede (dados) | `tests/net/net_corpus.hpp` |
| Formato do emit/JSONL externo | `docs/tests/runner_schema.md` |
| Cobertura por família | `docs/tests/coverage_map.md` |
| Este documento (regras) | `tests/CONVENTIONS.md` |