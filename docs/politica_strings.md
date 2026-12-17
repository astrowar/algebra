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