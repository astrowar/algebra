# Design — Tracing estruturado transversal (canal de derivação/auditoria)

## Parágrafo de design (registrado antes da implementação)

O tracing do SymMath é um canal único de auditoria implementado em `src/internal/trace.{hpp,cpp}`:
um tipo `TraceStep { stage, input (Expression), output (Expression), note }` acumulado num coletor
explícito, exposto pela macro `TRACE_STEP(stage, in, out, note)` e drenado por
`symmath::trace_drain() -> std::vector<TraceStep>` / `symmath::trace_clear()`. O canal é controlado
por um **toggle de build** (`cmake -DSYMMATH_TRACE=ON`, propaga `SYMMATH_TRACE=1` como definição
PUBLICA para lib e consumidores): com o flag OFF (release/embarcado/caminho shipped) a macro expande
para `((void)0)` e o código de coleta **não existe** — custo zero garantido em tempo de compilação,
sem impacto no orçamento de 200 KiB/módulo medido em build-embed (os portões continuam válidos como
estão, pois build-embed nunca define o flag). Com o flag ON, os pontos instrumentados dos módulos de
cálculo gravam passos e o investidor drena a sequência legível; nesse modo o coletador usa armazenamento
de módulo (vetor estático em trace.cpp) sem sincronização — aceitável apenas aqui porque é um build de
diagnóstico opt-in, exatamente como `SYMMATH_ALLOW_EXCEPTIONS` trata exceções fora do caminho embarcado:
**a violação eventual de pureza (C1) só existe em build que não é shipped**; no caminho shipped o
contrato C1 permanece intacto porque o código simplesmente não está lá. Os 7 módulos instrumentados
(integrate, differentiate, simplify/full_simplify, solve, linalg, numeric, limit/series) gravam estagios
nomeados por convenção `modulo/regra` (ex.: `integrate/row_log_ratio`, `numeric/bisection_step`) com
entrada/saída parciais e nota decisiva. Goldens verificam PASSOS (sequência de estagios + forma de
entrada/saída), não só o resultado final, rodando em build-diagnóstico dedicado (`build-trace-on`),
registrado como ctest opcional `trace_steps` (só existe quando `SYMMATH_TRACE=ON`, padrão OFF no ctest
diário (o gate `SYMMATH_STRICT_CHECKS` saiu com `tools/`; rode o build de diagnóstico explicitamente).

## Decisões registradas

1. **Canal primário = toggle de build; campos por-valor descartados.** A missão previa campos aditivos
   (`IntegrateOptions.trace_steps` etc.). Após o ajuste do usuário (toggle de build), mante-se UM
   mecanismo só: o toggle cobre todos os módulos globalmente, sem passar opções em cada chamada e sem
   tocar nenhum header público (zero poluição, zero drift de docs/API.md). O campo já declarado
   `NumericOptions.record_trace` não é removido (assinaturas intactas) e passa a ter função real:
   em build trace-on, o caminho numérico grava passos daquele resultado somente quando
   `record_trace == true` — ligando o campo declarado ao caminho real, como pedido.
2. **Tipo único interno reutilizável.** `TraceStep` mora em `src/internal/trace.hpp` (não público:
   visível apenas a quem compila com o flag; `trace_drain()` também é declarada sob `#if`). O manifesto
   registra trace.{hpp,cpp} no módulo `core-integrity` (dono de failure.cpp — diagnostico estruturado).
3. **Sem estado global no caminho shipped.** O coletor existe somente em build trace-on; é diagnóstico
   opt-in, documentado acima. Determinismo preservado: passos são gravados na ordem de execução das
   funções puras determinísticas (mesma entrada → mesma sequência).
4. **Instrumentação sem alterar semântica.** Pontos de gravação são observadores puros; a deduplicação
   intencional de `calc_detail::fold_sum` (absorção assintótica de resíduos O(...) usada por
   series/truncate_to_order) não é tocada — instrumento ao redor dela (alinhamento combinado com 'parametricos').
5. **Workflow de investigação**: configurar `-DSYMMATH_TRACE=ON` (host Debug), reproduzir o caso,
   chamar `symmath::trace_drain()` e imprimir/asserir os estagios; ver docs/mission_rules.md (§Trace).

## Estagios por módulo (convenção `modulo/regra`)

| Módulo | Estagios gravados |
|---|---|
| integrate | `integrate/line_pick` (qual linha disparou: row_log_ratio, L9-divisão, L8-cover-up, LIATE-pick, oráculo-confirmado...), `integrate/recursion` (entrada→saída parcial de cada recursão) |
| differentiate | `differentiate/rule` (regra aplicada por nó: produto, cadeia, potência, trig...) |
| simplify | `simplify/attempt` (transformação tentada/vencida + custo antes/depois) |
| solve | `solve/stage` (deflação Ruffini, quadrática/Cardano, RootOf fallback) |
| linalg | `linalg/pivot` (pivots/posto na eliminação; Bareiss opcional se barato) |
| numeric | `numeric/bisection_step`, `numeric/evaluation` (sequência de intervalos/avaliações; gated por record_trace) |
| limit/series | `limit/status_decision` (por que Unknown vs DoesNotExist), `series/terms` (termos gerados) |