# Roadmap de Técnicas de Integração — SymMath

Origem: ordem definida pelo usuário (12 níveis crescentes de dificuldade).
Estado verificado pós-Fase 5 + leva G&R (commit 3673a11) + WIP transcendentes.

> **ESTADO FINAL (campanha encerrada):** a coluna "Estado hoje" abaixo é um SNAPSHOT HISTÓRICO da
> campanha G&R — não reeditá-la caso a caso. Medição final: **79/89 = 88%** (pós-INT-01 `2bf3869`,
> confirmado por re-medição sem flips em HEAD `1fc9e46`); meta ≥80% batida. L1–L9 estão entregues;
> L10 encerrado como exploração medida (INT-09); L11/L12 permanecem LONG (doc de design antes).
> Fila viva de residuais: `docs/residual_inventory.md` + seções INT do `docs/TODO.md`.

| # | Técnica | Estado hoje | Pré-requisito destravador | Missão dona |
|--- | --- | --- | --- | --- |
| 1 | Simplificação algébrica (frações, potências, equivalentes) | PARCIAL — simplify real (F3); identidade motor em construção; **cancelamento de frações falta** (bloqueia parciais e combinacões de 3 termos) | Normalização racional canônica em equivalent()/poly_canon | transcendentes → integracoes-tecnicas L1 |
| 2 | Linearidade ∫(f+g)=∫f+∫g | VERIFICAR — regra de soma existe na tabela? (cenários gr-combinacoes mostraram fragilidade em 3 termos) | teste dourado da regra; consertar se ausente | integracoes-tecnicas L2 |
| 3 | Regras básicas (potências, exp, log) | PRONTO — goldens F4/G&R (2.01-x, 2.311, 2.141/2.145) cobrem; faltam casos com constantes ≠1 (1/(9+x²) documentado) | row_atan com constante geral (m≠1) | integracoes-tecnicas L3 |
| 4 | Substituição direta u-sub f(g(x))·g′(x) | **COM** — genérica real: par-derivada + fallback-expand (UNIDADE 1) + lei de expoentes racional_exponent_of/collapse_tower públicos em calc_detail (UNIDADE 2); amostra G&R 48/89=53% | medido via tools/gr_probe.cpp | integracoes-tecnicas L4 |
| 5 | Funções trigonométricas (identidades + integrais trig) | EM ANDAMENTO — transcendentes (sen/cos/tan, reduções, trig_to_exp) | fim do WIP transcendentes | transcendentes |
| 6 | Substituição trigonométrica (a²−x², x²+a², x²−a²) | **IMPLEMENTADO-NÚCLEO** — ORÁCULO prova as formas √ (UNIDADE 3) e as LINHAS √-quadráticas log/asin-form fecham por derivação confirmada (UNIDADE 6, com fix de expoente negativo no provador); recorrências trig/hiperbólicas destravaram a amostra (U5: trig-powers 11/14, hyperbolic 10/13; total após U7e: **76/89 = 85% ≥ META** (re-medido via tools/gr_probe.cpp; meta da amostra atingida)); retails residuais na fila U7 (docs/archive/notes_unit7_design.md; inventário: docs/residual_inventory.md) | parte cíclico + normalizações mecânicas (U7) | integracoes-tecnicas L6 |
| 7 | Integração por partes (P(x)e^{ax}, xⁿln x, P(x)trig) | AUSENTE — classe G&R (b) 2.322–2.323, 2.72x, 2.83–2.85 mapeada pelo portais-integrais | L2/L3 estáveis; heurística LIATE determinística | integracoes-tecnicas L7 |
| 8 | Frações parciais | BLOQUEADA por L1 — sondas provaram que equivalent() rejeita combinação de frações (portais-integrais) | cancelamento racional normalizado (L1) | integracoes-tecnicas L8 |
| 9 | Divisão polinomial (frações impróprias) | PARCIAL — polynomial_quotient/remainder existem (F3); ligá-los ao pipeline de integrate antes de parciais | integração L8 começa com divisão quando grau(num)≥grau(den) | integracoes-tecnicas L9 |
| 10 | Substituições algébricas racionais/euler | AUSENTE — pesquisa leve; Euler para raiz de quadratic ok depois de L6 | L6 estável | integracoes-tecnicas L10 (fase exploratória) |
| 11 | Hermite Reduction | LONGO PRAZO — algoritmo clássico p/ integrais racionais sem fatoração completa | L8 maduro; fatoração de polinômios sobre Q (Ruffini já existe) | documento de design primeiro |
| 12 | Algoritmo de Risch | FORA DE ESCOPO ATUAL/NAO IMPLEMENTAR — decidível mas volumoso (tower de field extensions); candidato a decisão dedicada | 1–11 maduros; equivalente() algebricamente completo | decisão do usuário |

## Critério transversal (vale para todos os níveis)
- Toda primitiva nova passa pelo derivation_oracle ou tem valor exato independente; tolerâncias explícitas (spec dos 200 testes).
- Ausência honesta > palpite: técnica não Reconhecida → FailureKind::NotSupported, nunca resultado inventado.
- Determinismo e pureza (C1); funções ≤30 linhas; portões verdes a cada lote.
- Cada nível vira commit atômico via ciclo revisor→mantenedor.

## Notas de sequenciamento
- Níveis 1–4 são o núcleo útil imediato (cobrem ~90% das fórmulas tabeladas elementares).
- 5 já está em voo (transcendentes); 6 depende dele.
- 8 e 9 formam um par: divisão polinomial primeiro (mais simples), depois parciais.
- 11 e 12 exigem documentos de design aprovados antes de implementação.