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