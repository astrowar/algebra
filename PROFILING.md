# Profile — 2026-12-08 (host arm64, Release -O3, Apple clang 21)

Ferramenta: `sample` (macOS), dois workloads.

## 1. Suíte de testes (`algebra_tests`, ~2.5s)

Top of stack (% das 1725 amostras da thread principal):

| % | Função | Bucket |
|---|---|---|
| ~45% | `polynomial::MonomialLess::operator()` + `_platform_memcmp`/`memcmp` | **comparação de monômios** |
| ~15% | `malloc`/`free`/`xzm_*` + `mul_map`/`add_term`/tree-copy | alocação polinomial |
| ~3% | `Expr::~Expr` | destruição de árvores |

O dominador é a chave de monômio: `std::map<std::map<std::string,int64>, Rational>`
com comparador lexicográfico sobre strings. Em `expand()`/`try_to_polynomial()`,
cada lookup compara `std::string` byte a byte dentro de outra `std::map`.

**Direção (não implementada):** símbolo internado (id inteiro por nome de variável,
o parser já vê todos os nomes) → monômio como vetor pequeno de `(int,id)` ordenável,
ou hash direto. corta o maior custo da suíte sem tocar semântica.

## Achados 2026-12-11 — sessão de tamanho/camadas (medidas, reproduzíveis)

| Medida | Número | Nota |
|---|---|---|
| Dispatch por nome → por id | 115 sítios | `fl::kind_of(x.name())` (decode + memcmp) virou inteiro contra cache lazy |
| Literais de nome em construtores de nó | 7 → **1** | o único restante é `funclib.cpp`, que É o dono |
| Comparação por identidade textual no core | 48 linhas | fila nº 1 de `TODO_PRIORITARIO.md` §Próximo incremento |
| Texto no core (corpos) | 799 linhas / 107 arquivos | inventário em `CORE_TEXT_INVENTORY.md` |
| exe só-core (`ctest core.only`) | `.text` 1,00 Mi vs 1,49 Mi do demo | parser + report ≈ 33% do binário cheio |
| Registry do demo | 1 101 056 B em `.data`, 100% zeros | some com LTO (−99,9%) ou com teto pequeno (`ALGEBRA_TINY_REGISTRY`) |

Leitura de RUNTIME, sem eufemismo: nada disso muda o dominador descrito acima (comparação de
monômios). O ganho desta sessão é de TAMANHO e de CAMADA. A alavanca de tempo continua sendo a
chave de monômio — e a fila nº 2 (chaves inteiras na canonicalização, hoje `"v:" + nome`) toca
exatamente esse caminho.

## 2. Integration Engine v2 (corpus de 13 integrandos × 20k iterações)

Métricas do workload: **92% Success** (os 8 restantes são recusas honestas do
corpus por design), firings médios **17.4**, **~0.049 ms/integração**.

Top of stack (% das 3037 amostras):

| % | Função | Bucket |
|---|---|---|
| ~29% | `_xzm_malloc_tc`/`_xzm_free_tc`/`operator new/delete` | **alocação** |
| ~6% | `Expr::~Expr` | destruição |
| ~4% | `memmove` + `Expr::clone()` | cópias de nós |
| ~3% | `simplify::skey` + `canonicalize::sort_key` | chaves de canonicalização |
| ~2% | lambda recursiva de `simplify` |本身 |

Padrão clássico de árvore `unique_ptr`: cada estratégia clona/subárvores, e o
ciclo clone→usa→destrói domina junto com o allocator.

**Direções existentes no projeto, não ligadas neste benchmark:**
- `ALGEBRA_POOL_ALLOC=ON` (pool estático — feito para o alvo, mas também aqui)
- Hash-consing (`CONS-*` tests mostram que o módulo existe e funciona) — mataria
  clones idênticos no caminho quente de u_subst/derivative
- `firings` médio 17.4 sugere que a tabela ainda paga ~17 callbacks por integração;
  agrupar regras diretas por `FunKind` (já centralizado no funclib) encurtaria isso

Nada aqui é regressão das mudanças recentes (u_subst/funclib): o perfil mostra o
custo estrutural conhecido de árvores movíveis sem pool/hash-consing.
---

## 2026-12-09 — Harness A/B formal + veredito LTO + estado do pool

**`tools/perf_ab.py` (+ wrapper `.cmd`):** harness de temporização com corridas
intercaladas entre variantes (A,B,A,B,...) — necessário porque a máquina deriva (o
mesmo binário marcou 6.0 s e depois 8.5 s numa sessão). Reporta mediana/faixa/spread
por variante (spread >15% = aviso de janela ruidosa) e **hasheia stdout+stderr de
cada corrida como portão de comportamento**: hash idêntico prova que a mudança não
alterou nada observável; divergência sai com código 2. Uso:

    python tools/perf_ab.py A.exe B.exe --pairs 4 [--appargs "..."] [--env NOME=VAL]

Sanidade cruzada de graça: `algebra_tests` produz saída byte-idêntica (sha
`1edc1cb0...`) sob MinGW e MSVC Release — a suíte é determinística entre
toolchains, então o gate compara maçãs com maçãs.

**LTO (`ALGEBRA_LTO=ON`; medido com o harness, 4 pares, gate PASS nos dois):**

| Toolchain | Flags | delta em `algebra_tests` | tamanho do exe |
|---|---|---|---|
| MSVC 18 (Release) | `/GL` + `/LTCG` | **−4.3%** (mais rápido, sweep limpo 4/4) | −2.8% |
| MinGW gcc 16.2 | `-flto` | **+4.3%** (mais lento, sweep limpo 4/4) | −37% |

Veredito: resultado depende do compilador — sem almoço grátis. Default fica OFF;
no MSVC, ligar explicitamente (`-DALGEBRA_LTO=ON`). Embedded ignora LTO (política
de tamanho vence, o CMake avisa).

**Pool allocator (`src/memory/pool_alloc.cpp`):** corrupção e corrida corrigidas
(ISSUES.md 2026-12-09 — free list com mutex, `-static-libstdc++` automático no
MinGW, DLLs de runtime implantadas ao lado de cada exe). Continua lento em escala
de suíte (~2–3x mais lento que malloc aqui) por causa da varredura linear na free
list sobre arena grande espalhada no cache; o custo por-op é bom (6.2 vs 42.5 ns no
microbench padrão-reuso). Default permanece OFF; o redesign por classes de tamanho
(slabs O(1)) é o caminho para virar a chave — medir com o perf_ab antes e depois.
