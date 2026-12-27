# PLANO F3 — REFCONTAGEM INTRUSIVA no ownership do Node (decisão F1 MEDIDA)

> **Re-auditoria 2026-12-27 (HEAD `0b1b0750`) — snapshot histórico.** Pendências vivas centralizadas em `docs/PENDENCIAS.md` §L; estado deste arquivo: plano F3 executado (`IntrusivePtr` em 17/dez); resta só o risco condicional de L64.

Missão do dono: *"vamos fazer de forma intrusiva"* — executar docs/portabilidade_stdcpp.md §3-F3
(eliminar `std::shared_ptr<const Node>` / `_Sp_counted_*` do ownership da AST) por refcontagem
intrusiva, SEM átomos nem locks (contrato single-thread 902a475). Semântica compartilhada é
PRESERVADA por contrato (DAG com subárvores pineado no alloc_stress; Expression valor-cópia).

## F1 — probe de encaixes (medições reais, probes `evidence/intrusive_probe_f1{,b}.cpp`)

Layout REAL de `Node` hoje (x86-64 MinGW UCRT, sizeof Node = 88 B — pin [CONTRACT-NODE-BUDGET]):

| Medição | Valor |
|---|---:|
| `sizeof(Node)` / `alignof(Node)` | 88 / 8 |
| offset de `type` | 0 (4 B) |
| **buraco de padding após `type`** | **offsets 4..7 = 4 B livres** |
| offset da união (`value`/`symbol_id`/`fn_payload`) | 8 |
| tamanho da união = max(NumericValue 56, Identifier 40, FnPayload 44) | 56 B (ocupa 8..63) |
| `args` (vector<NodePtr>) | offset 64, 24 B (ocupa 64..87) |
| cauda após args | 0 B |
| sizeof(handle NodePtr hoje = shared_ptr) | 16 B |

Bloco real por nó HOJE (histograma de `operator new`, 1000× `number()`, 100% determinístico):
**104 B por nó** = controle `_Sp_counted_ptr_inplace<Node>` 16 B (vptr 8 + use_count i32 +
weak_count i32) + Node 88 B. Zero nós por alocação extra (make_shared funde tudo).

### Opções medidas

| Opção | sizeof(Node) |alocação/nó | acoplamento | veredicto |
|---|---:|---:|---|---|
| (a) rc DENTRO do Node no buraco offsets 4..7 | 88 (cabe!) | 88 + 0 | rc vira campo público do valor: cópias de Node carregariam contagem espúria (Node tem ctor de cópia usado em rebuild/trig antes de adoção); imutabilidade do payload furada por back-door | viável mas ACOPLENANDO PROPRIEDADE↔VALOR |
| (b) SIDECAR na mesma alocação: `[u32 rc + pad→alignof] [Node]` | **88 (intocado)** | **96 B** (−8 vs 104) | ownership fora do valor; Node permanece puro (pin ≤88 intacto, histórico 192→96→104→88 PRESERVADO) | **DECIDIDO** |

**Decisão F1: opção (b), sidecar na MESMA alocação.** Motivos medidos: (i) o buraco interno de 4 B
existe mas transformaria o rc em estado de propriedade dentro de um tipo-valor copiável — as duas
fábricas que copiam Node (`rebuild_node`, trig/sec/csc reconstruction) teriam de lembrar de resetar;
(ii) o sidecar custa 8 B alinhados e ainda entrega −8 B/nó vs o bloco de controle atual (104→96);
(iii) sizeof(Node) NÃO muda ⇒ [CONTRACT-NODE-BUDGET] ≤88 continua verde sem repin;
(iv) 96 B é inevitável para qualquer lado onde o rc more fora do buraco — abaixo disso só arena/R2
(ADIADO pelo dono, intocado). Bônus medido: handle cai de 16→8 B (ponteiro cru), logo
sizeof(Expression) 16→8 — vetor de operands e payloads de Engine ficam menores também.

Sem controle block ⇒ nada de `_Sp_counted_*`, nada de `_M_release_cold`, nada de weak-count.
Contador simples não-atômico (contrato single-thread documentado na classe).

## F2 — plano do handle

- `template<class T> class IntrusivePtr` em `include/symmath/core/expression.hpp` (ao lado do PONTO
  ÚNICO do alias — linha 91). API compatível com o uso real mapeado em src/include/tests:
  cópia(+1)/movimento/bool/`get()`/`operator->`/`operator*`/`use_count()` (consumido pela destruição
  iterativa QV2 em expression.cpp) / comparações com nullptr. SEM weak_ptr (superfície pública zero
  validado), SEM atomics.
- `using NodePtr = IntrusivePtr<const Node>` — alias único, consumers não mudam shape.
- Fábricas próprias em `src/internal/node_build.{hpp,cpp}`: `new_node` passa a alocar
  `[rc=1][Node]` numa chamada (::operator new — funil único existente), `adopt`/`push_operand`/
  `rebuild_node` migram de assinatura sem tocar nos ~40 call sites (typename só era inferido).
- Destruição: rc→0 chama `~Node()` (que já drena filhos ITERATIVAMENTE — QV2, pilha de 64 slots +
  fallback recursivo acotado pelo teto CORE-DEPTH) e depois libera a base. Profundidade 120 do
  alloc_stress exercita o caminho; medição registrada em F3.

## Riscos registrados (anti-bloqueio)

- Deep-nesting > kCapacity(64) cai em destruição recursiva ACOTADA (status quo QV2 pré-existente —
  medida, não piorada). Se o probe 120-níveis mostrar estouro novo ⇒ fila de pendentes heap (FORA
  do escopo desta fatia; registrar como descoberta).
- estimate_footprint (complexity.cpp) cobra hoje `kSharedControlBlock = 16`; passa a 8 (sidecar).
 LIMIAR: de recusa por orçamento podem mover em casos-de-borda — verificar suite inteira.