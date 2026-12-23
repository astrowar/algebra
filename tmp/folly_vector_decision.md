# Decisão Fase A — qual peça do folly materializa o F2b small-vector da casa

Data: dez/2026 · Branch v2 · HEAD avaliado: `b25e572` (meta/folly, 2026-12-17)
Clone: `tmp/folly` (parcial spars/blob-none — blobs extraídos sob demanda via lazy-fetch para
`tmp/folly/real/`; os arquivos na árvore raiz do clone são shims gerados, não conteúdo upstream).

## Peças lidas (integralmente)

| Peça | Linhas | O que É | Verificação factual |
|---|---:|---|---|
| `folly/container/FBVector.h` | 1.746 | drop-in de `std::vector` com realloc 1.5× e relocação por memcpy p/ tipos relocatable | Leitura completa |
| `folly/container/small_vector.h` | 1.585 | **small vector SBO real**: storage inline embutido na struct (`union Data { PointerType pdata_; InlineStorageType storage_; }`), spill para heap além de `MaxInline` | Leitura completa |
| `folly/json/dynamic.h` (o "Dynamic.h") | 1.413 | valor JSON dinâmico (variant+object/array) — NÃO existe em `folly/container/` neste HEAD; mora em `folly/json/` (confirmado por `git ls-tree -r HEAD`) | Varredura: único Dynamic.h relevantes são json/rust; nenhum utilitário de container |
| `SmallObject.h` | — | **NÃO EXISTE no HEAD** (`git ls-tree -r HEAD \| grep -i smallobject` → vazio). Referências antigas ao arquivo não se sustentam mais | Confirmed absent |

## Checagem factual corrigida do briefing

O briefing afirmava que FBVector.h usa "APENAS headers padrão". No HEAD `b25e572` isso **não é
mais verdade**: FBVector.h inclui `folly/{CppAttributes,Likely,ScopeGuard,Traits}.h`,
`folly/container/detail/FBVectorStorage.h`, `folly/lang/{CheckedMath,Exception,Hint,Ordering}.h`,
`folly/memory/Malloc.h`. Ambas as candidatas têm fechamento de deps do folly — nenhuma é header-only
pura. Isso é adaptável (shims locais triviais), mas muda o pré-critério "zero deps externas ✓" do dono.

## Critérios vs candidatos

| Critério (do brief) | FBVector | small_vector |
|---|---|---|
| Armazenamento inline REAL p/ payloads pequenos | **NÃO** — sempre heap (b_/e_/z_ = ptrs p/ bloco externo); zero SBO | **SIM** — até `max(1, sizeof(T*)/sizeof(T))` elementos inline por construção + `RequestedMaxInline` customizável |
| Zero deps externas | Falso no HEAD (9 headers folly + caminho jemalloc `xallocx`/`resize_in_place` morto fora do Linux-jemalloc) | Falso também (~16 headers folly), porém MANY são macros/trivial (Likely, Assume, CppAttributes, CheckedMath); as pesadas (hash/Hash.h, SanitizeLeak) servem só ao specialize de `std::hash` e aos anotadores sanitizer — removíveis na adaptação |
| NO_EXCEPTIONS-compatível | Lança via `throw_exception<std::length_error/out_of_range>` em ~9 sítios (+`catch_exception` em shrink_to_fit) — mapeáveis p/ reject()/trap | Idem, menos sítios: `throw_exception<length_error>` ×5 (max_size/overflow em makeSize/computeNewSize/emplace_back) + `out_of_range` ×2 (`at()`) — todos roteáveis p/ `symmath::reject()` sem perda de contrato (profile default já lança logic_error; embed trap) |
| Alinhamento c/ propósito embarcado | Ganho declarado é otimizar **relocamento/jemalloc**; em Windows/MinGW sem jemalloc os caminhos rápidos morrem (`usingJEMalloc()==false`), restando ~um std::vector com crescimento 1.5× — ROM-neutro ou pior | Ataca exatamente o alvo do F2b: payload pequeno (args de Node-style, `factors`/`terms` de canon/integ) **sem alocação alguma** no caminho comum → churn/allocs caem de verdade |
| Interface compatível std::vector | Quase total | Alta (begin/end/data/size/push_back/emplace_back/insert/erase/assign/reserve/clear/swap; iterator = T*), faltas: initializer_list parcial ok, sem `operator=` initializer_list? (existe assign(il)); ausência de `emplace(cpos)` mid-insere ok |
| C++23 | Sim (concepts/requires) | Sim (requires, `<span>`, three_way) |

## DECISÃO

**VENDORIZAR `folly/container/small_vector.h`** (Apache-2.0 Meta) como `src/internal/folly_vec.hpp`,
namespace `symmath::internal`, classe mantida como `small_vector<T, MaxInline, Policy=void>` para
preservar fidelidade上游. Justificativa em uma linha: é a ÚNICA peça lida que possui armazenamento
inline real — o requisito central do F2b — enquanto FBVector é apenas um std::vector alternativo cujas
otimizações (jemalloc xallocx, growth 1.5×) não operam no perfil Windows/embedded da casa.

### Adaptações previstas (registradas no cabeçalho do arquivo vendorizado)

1. `throw_exception<std::length_error/out_of_range>(msg)` → `symmath::reject(msg)`
   (perfil embed: trap único `core/trap.hpp`; profile padrão: exceção derivada — contrato da casa).
2. Deps folleys macro-level substituídas por equivalentes mínimos locais:
   - `makeGuard` → guard-scope próprio de ~8 linhas (mesma semântica rollback/dismiss);
   - `checked_malloc/goodMallocSize/sizedFree` → `::operator new/delete(ptr,size)` globais
     (mantém o funil único de alocação da casa medido pelo harness alloc_bench);
   - `assume_unreachable` → no-op; `annotate_object_leaked/collected` → removidos (SanitizeLeak);
   - `pointer_in_range(span,...)` → helper local `begin()<=p<end()`;
   - machinery de policy (`policy_in_situ_only`, `merge`, detection idiom) → colapsada para o caso
     usado pela casa: `policy_size_type<size_t>`, heap permitido, `in_situ_only=false`;
   - specialization `std::hash<folly::small_vector>` → REMOVIDA (dependia de folly/hash/Hash.h);
   - `IsRelocatable`/memcpy-relocation por tipo → caminho genérico move/construct_at preservado
     (relocation bitwise só seria legal com garantia extra; fora do escopo desta fatia).
3. Namespacing `folly::` → `symmath::internal::`; macros `FOLLY_*` renomeadas/eliminadas.
4. Cabeçalho de licença Apache-2.0 preservado intacto + comentário de proveniência
   (upstream meta/folly@b25e572, 2026-12-17).

### Peças descartadas (por que NÃO)

- **FBVector.h**: sem inline storage ⇒ não materializa "small-vector"; deps jemalloc-mortas no alvo;
  portaria trazia 9 headers folly p/ ganho ROM provavelmente neutro/negativo (template maior que
  std::vector). Fica registrado como candidato legítimo apenas para F2a-capacity-reuse futuro, se um dia.
- **folly/json/dynamic.h**: valor JSON — problema distinto (serialização), nada a ver com payload AST.
- **SmallObject.h**: inexistente no HEAD — missão cumprida por varredura autoritativa (git ls-tree).

### Anti-bloqueio

Nenhuma peça foi bloqueante: decisão executável registrada. Riscos residuais aceitos: (a) sizeof da
classe adaptada pode exceder std::vector em sítios mal escolhidos (mitigação: escolher MaxInline
pequeno, ex. 2–4, e medir antes de tocar cada sítio); (b) sem relocation-bitwise some micro-ganho vs
std::vector em tipos trivialmente copiabéis — comportamento permanece IDÊNTICO (goldens byte-a-byte).