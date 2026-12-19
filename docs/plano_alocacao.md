# Plano de alocação — arbitragem do dono (dez/2026)

Evidências de base: `evidence/memory_sso_report.md` (medido sizeof/alocações), `evidence/peak_memory_report.md`
(picos por workload), `evidence/mem_bench_report.md` (atribuição por origem via endereço de retorno).
Ledger ESP32 consolidado em `docs/memoria_embarcada_es32.md`.

## Decisão

O objetivo NÃO é só pico: controlar simultaneamente **pico de memória, churn de alocações, custo de
cópia e tempo de execução**, sem tocar imutabilidade da AST nem corretude algébrica.

| ID | Recomendação | Decisão | Prioridade | Entrega |
|----|--------------|---------|-----------|---------|
| R3 | Crescimento amortizado + scratch nos Limbs | **Aprovado** | P0 | 1ª entrega |
| R1 | Internar chaves de átomo (`AtomId` u32 no lugar de string em `MonoKey`) | **Aprovado** | P0 | 1ª entrega (após R3) |
| R5 | Scratch reusado em residual-verify/canon_poly_mul | Aprovado | P1 | após R3 (infra compartilhada) |
| R4 | `memory_budget_bytes` default ~256 KB | Aprovado com ressalvas | P1 | depois de R3/R1/R5 |
| R2 | Pool/slab de Node | **Adiado/investigação** | P2 | fora do escopo até benchmarks RAM+CPU consolidados |

### Condições por item

- **R1**: tabela de internamento com identidade e ciclo de vida bem definidos; PROIBIDO introducir
  strings na AST pública para resolver problema interno de canonização. Forma-alvo do dono:
  `struct MonoKey { AtomId atom; uint32_t exponent; }` com `using AtomId = std::uint32_t;`.
- **R2**: não substituir o modelo de propriedade atual (`shared_ptr<const Node>` + destruição iterativa
  de DAG) sem evidência de ganho relevante; investigar antes `std::allocate_shared` com allocator
  especializado, arena POR OPERAÇÃO quando o lifetime permitir, e alocação em lote de temporários.
- **R3**: reutilização de capacidade, movimentação no lugar de cópia, operações in-place quando
  semanticamente seguras, scratch LOCAL por operação — nunca compartilhar buffers mutáveis entre nós
  imutáveis (scratch separado da AST).
- **R4**: orçamento ≠ limite matemático ≠ limite de nós. Checagem ANTES das alocações contabilizadas
  (orçamento pós-alocação não é teto real); configurável por operação; estouro retorna erro
  ESTRUTURADO (`MemoryBudgetExceeded` / `NodeBudgetExceeded` / `ComputationLimitExceeded`), nunca
  expressão parcialmente construída como resultado válido.

## Ordem de execução

1. **R3** (maior consumidor de churn: 98% dos 945 MB do expandⁿ³⁸⁴ vem de Limbs);
2. **R1** (strings internas: hashing/comparação/alocação);
3. **R5** (consolida a infra de scratch criada em R3);
4. **R4** (contenção previsível e testável por último);
5. **R2** somente reavaliado após os anteriores + benchmarks consolidados.

Não misturar este trabalho com expansão de famílias de EDO ou Numeric Core: estabilizar primeiro a
infra de memória/alocação; depois motor numérico e solucionadores novos.

## Critérios de aceitação (toda entrega R*)

Comparação ANTES/DEPOIS medida, não estimada:

| Métrica | Critério |
|---|---|
| Pico de memória | medido por workload |
| Churn cumulativo | medido por workload |
| Tempo de execução | sem regressão injustificada |
| Quantidade de nós | sem alteração semântica |
| Resultado algébrico | IDÊNTICO |
| Destruição de DAG | sem regressões |
| Memory budget | limite respeitado (quando R4 ativo) |
| Testes de estresse | aprovados |

Testes específicos obrigatórios: DAG com subexpressões compartilhadas; expressões profundamente
aninhadas; cancelamento de operações; falha por orçamento excedido; multiplicações de inteiros grandes;
expansões extremas; execução concorrente se suportada.

## Sobre os 600 KB

600 KB é referência de CAPACIDADE aceitável de pico (referência de projeto); 256 KB é POLÍTICA de
execução por operação. Os 200–250 KB projetados para o pior caso após R1+R3 são HIPÓTESE — devem ser
MEDIDOS antes de virar conclusão.