# Política de strings da biblioteca — arbitragem do dono (dez/2026)

## Regra

**A lib não pode ter strings espalhadas.** No máximo `Symbol`s ou IDs, **centralizados em um único
ponto**. Motivo declarado: sob pedido do fornecedor, a representação textual deve poder virar
`array<char,N>` conforme a demanda do hardware (ESP32/alvos sem heap dinâmico confortável).

## Estado medido na arbitragem (baseline desta política)

271 ocorrências de `std::string` em `src/` + `include/`, classificação inicial:

| Categoria | Onde | Destino |
|---|---|---|
| Borda de apresentação/entrada | `core/format.hpp` (format devolve string; já existe `format_into(buf,n)` como alternativa), parse (`string_view` de entrada), `integer/to_decimal`, mensagens de falha | Permanece SOMENTE nas bordas públicas, documentadas como única área permitida; interno nunca constrói texto por conta própria |
| Derivação/canonização interna | `internal/poly_canon.cpp` (chaves estruturais args_key/atom_key), `internal/atom_intern.hpp` (armazenamento das chaves), `algebra/*`, `internal/trig_identities.cpp`, `calculus/limit_detail.cpp` | MIGRAR para IDs centrais (AtomId existente é o protótipo); texto vira detalhe da tabela central, nunca chave transitória construída em loop |
| Diagnóstico/logs | refusals nomeados, qualifiers `<classes:...>` | Roteirizar pela borda única de diagnóstico; internos passam IDs/literais estáticos |

## Design-alvo (princípio)

Um **único ponto dono do ciclo de vida de nomes/textos** — evolução natural do `AtomInterner`
(`src/internal/atom_intern.hpp`): toda identidade textual nasce, vive e morre nele; o resto do motor
transporta apenas IDs (u32). Como o backing do ponto central pode trocar por `char[N]` fixo sem tocar
nos consumidores, a conversão futura para hardware fica localizada.

## Restrições permanentes

- Determinismo preservado: ordem canônica/formatação IDÊNTICAS antes/depois (golden byte-a-byte).
- Sem lock (contrato single-thread de `902a475`); scratch separado da AST.
- API pública compatível durante a migração; cada etapa verde com ctest completo.

---

## F0 — Auditoria executada (catálogo completo em evidence/string_audit.md)

Baseline medido: **271 ocorrências** (`grep -rn 'std::string' src include`; 218 `std::string` reais +
53 `std::string_view`). Classificação sítio-a-sítio (271/271 catalogados):

| Categoria | Ocorrências | Destino |
|--|--:|--|
| [BORDA] entrada/apresentação/diagnóstico + infra sancionada (text::*, trace, trap) | 119 | PERMANECE — única área permitida |
| [DONO-CENTRAL] atom_intern.hpp + interner/registry em poly_canon | 24 | PERMANECE por design — é o alvo da futura troca char[N] |
| [RESOLVIDO-POR-R5] args_key/opaque_atom (poly_canon) + RatZ (trig_identities) | 32 | memoização estrutural do plano de alocação R5 (frente A). Nota pós-integração (alloc-r5): no RatZ a cadeia duplicada NÃO existia mais; as 14 ocorrências remanescentes são o FORMATO PRÓPRIO declarado das chaves RatZ (non-fusão deliberada EQ-23, header do módulo) — permanecem comostorage interno estável, não migram |
| [INTERNO→ID] algebra/{polynomial,rational,simplify_detail,expand_factor_detail,factor}, calculus/{limit_detail,integ_radical,integ_detail,series}, linalg/eigen | 85 | MIGRAR: transporte AtomId + literais estáticos |
| [DEAD/REFATORÁVEL] calc_detail (copies evitáveis), nodes.cpp (lista reservada) | 6 | remover sem substituto textual |
| [ADIADO] integ_closure (chave = format(atom)) | 5 | ordem das colunas renderizada depende da ordem LEXICA DO TEXTO FORMATADO; migrar exige prova de ordem idêntica — adiado por risco de golden |

Métrica da política: ocorrências `std::string` em arquivos classificados INTERNO→ID+REF:
baseline **91**; meta após migração → próximo a zero (restantes apenas no DONO e nas bordas).

### Estado entregue (F1–F3, commits desta rodada)

- **Baseline global:** 271 → **181** ocorrências brutas em src/+include/ (-90; views continuam contadas na métrica crua por fidelidade ao grep histórico).
- **Arquivos-INTerno migrados para transporte de AtomId** (zero std::string REAL, só views/comentários):
  algebra/{polynomial,rational(1: contrato público forced_key),simplify_detail.*,expand_factor_detail,factor},
  calculus/{integ_radical,integ_detail,series,calc_detail}, core/nodes.cpp, linalg/eigen.
- **RESTANTES legítimos nos internos:** DONO interner/registry (~24) + R5/memo em poly_canon/trig_identities
  (o texto vive lá por design até a troca char[N]) + 2 mensagens nomeadas em limit_detail (borda diag) +
  1 contrato público em rational.cpp. **Guard catraca:** tools/check_internal_strings.sh +
  tools/internal_strings_baseline.txt falham se std::string REAL reaparecer acima do baseline em qualquer
  arquivo-interno classificado (mesma disciplina do check_text_boundary.sh pré-existente).
- **Bordas documentadas:** comentários-de-política em format.hpp, failure_matrix.hpp, engine/patterns.hpp,
  integer.hpp, numeric_value.hpp — format/format_into/to_decimal/mensagens de falha são os ÚNICOS
  construtores legítimos de texto.
- **Adiado (justificado):** integ_closure.cpp (chave = format(atom); ordem de colunas amarrada ao texto
  formatado — exige prova de ordem idêntica); consumers solver/linalg de canon_atom_key (contrato interno
  optional<string> estável por arbitragem alloc-r5); schema CanonAtoms keyed por AtomId (proposta F1 —
  aguarda decisão do dono).

Plano priorizado por churn (evidence/mem_bench_report.md): P1 poly_canon (alloc-r5, ativo);
P2 algebra/* (69); P3 calculus/* (15); P4 trig_identities — fechado: sem duplicação da cadeia após
R5, formato próprio RatZ permanece por decisão EQ-23; P5 REF imediato.

### PROPOSTA (F1, não implementada — requer aprovação do dono)
Variant `CanonAtoms = flat_ordered_map<AtomId, Expression>` com ordem via `atom_key_less`
(≡ `<` histórico byte-a-byte ⇒ iteração IDÊNTICA) permitiria chaves estruturais sem materializar
texto nos consumers, deixando `std::string` restrito a DONO+bordas. Implementar SOMENTE após a
frente A do R5 commitar, com golden byte-a-byte pinado antes/depois.