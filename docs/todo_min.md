# TODO mínimo — só os próximos passos

Resumo operacional de `docs/TODO.md` (613 linhas, difícil de navegar). Uma linha por item. Gerado em 2026-12-15 e atualizado após os lotes DEC-49..DEC-57; o detalhe completo, file:line e esperados medidos permanecem no arquivo original — este documento não substitui a fonte única.

## Em voo agora (não requer decisão)

- Revert-forward do parser público DEC-49α — remoção já executada na working tree, falta commit (diretiva do dono: lib é backend C++, texto-I/O vive em `ui/`).
- SHC-056 — `characteristic_polynomial` devolve expressão vazia silenciosa em matrizes polynomializáveis até 3×3, onde `determinant` já funciona; wiring `det(tI−A)` ~15–25 LOC.
- Assimetria harmonics × menos-unário — wire `read_affine_folded` no call-site do fold harmônico (~1 LOC); hoje `sin(-(2x))+cos(-(2x))=0` recusa apesar de ambos os lados funcionarem isoladamente.

## Despachável sem decisão nova (backlog puro, zona livre)

- GAP-AJ — **LANDADO** (`e85c8e1`): quarticas fatoráveis sobre Q resolvem via testemunho-Gauss + Bhaskara com guarda de expansão; x⁶−1 passa a Complete (colateral ratificado).
- SHC-078 — S1 FTC: `integrate_definite(tan(x),[0,2])` publicava Closed atravessando o polo em π/2; guard fail-closed em voo sob DEC-55.
- SHC-073/GAP-AM — landados (`531467e`): aridade-excedente recusa-nomeada em dump e convenção add({})≡0/mul({})≡1 declarada.
- GAP-AF charpoly simbólico — landado (`61fc17e`) sob gate-Q; irracionais numéricos seguem recusados por exact-core.
- half-slope no fold harmônico — landado (`33f2c79`): pin desatualizado corrigido sob DEC-53.
- SHC-054/GAP-AE UAF `match_squared` — correção DEC-54 em voo (elevar `factors` ao escopo da função).
- SHC-085/GAP-Z′ — species payload zero-aridade imprimem string vazia/lossy (pré-existente); card-com-gatilho, sem ação.
- GAP-AL — canonicalização pré-Laurent no EDO-008: a MESMA equação Bessel publica como `pow(x,-2)` e recusa como `mul(1,pow(pow(x,2),-1))`; veredito decide pela forma sintática; ~10–20 LOC.
- SHC-046 follow-up — completude de par recíproco já corrigida; resta apenas o guard de word-size da base e exponentiação binária em `rational_power` (lentidão pré-existente).
- GAP-S já consumado — round-trip de ângulos escalados publicado em `5945d9a`; nada pendente nesta frente.

## Aguardando decisão arbitral antes de implementação

- GAP-AE (`sin(i·x)=i·sinh(x)`) — ausência declarada no código; publicar exige política de ramo/domínio na fronteira complexa onde o ciclo 6 achou S1.
- GAP-AI — Ferrari sobre extensão algébrica (resolvente fora de ℚ ou negativa): toda quartica genérica recusa; custo médio-alto + design doc.
- GAP-AK — interseção de polinômios sem resultante/mgcd: `x²−2` e `x³−2x` compartilham raiz 0 mas publicam NotSupported total; custo alto.
- GAP-AD — disjunção para zeros-de-produto (`a·sin x=0`, `sin²x=0`): superfície pública nova ⇒ HIGH por §4.3.
- MAT-02 — BACKLOG-HOLD com gatilho declarado; a referência órfã aponta limitação real em `linear_programming.cpp:49-51`.
- Parser redirect — capacidades text-I/O pertencem a `ui/src/parser.c` (663 linhas); políticas Q0–Q7 da DEC-49 seguem válidas como design lá, decimal-exato-vs-float vira decisão-de-consumidor-de-UI.

## Pendências técnicas nomeadas (não bloqueiam frentes)

- PAR ATÔMICO residual — pin api_shape dos símbolos removidos pelo revert + regen HY-07 ordem D→E no merged-state serial (domínio do integrador).
- Beta/gamma do fold harmônico — c≠0 e frequência incomensurável ficam para fatia futura após consumidor concreto; product-formas são GAP-AD.
- GAP-R — refinação modular k·r∈ℤ em potências exponenciais: condição sharp real, exige predicado novo de faixa-de-Im (HIGH desproporcional ao fix).
- BUG-MATCH-SQUARED-LIFETIME residual — read-after-free a jusante sob reuso agressivo do alocador; material preservado no espelho da frente.
- G1 follow-up — menos-unário não dobrado continua recusando em outras portas além do solver (fronteira de canon-core; mudar forma canônica global seria drift de goldens).

## Fila antiga de decisões (DEC-F) — retomar quando houver capacidade

- DEC-F1 — medir consumidores de `x^0→1` antes/depois; poucos fecham, muitos revertem para convenção C com header.
- DEC-F2 — consolidar troca de convenção temporal por domínio lateral; golden pin existente marca exatamente o que muda.
- DEC-F3 — avaliar `allow_approx` default-off somente APÓS a variante B ser avaliada (guardas ESP32 via size_budget.sh).
- DEC-F4 — escrever design doc de integração-definida-region-first (IntegrateOverRegion congelado atrás desta decisão).

## Linha de corte — o que NÃO é próximo passo

Linha BS3(2) está descartada definitivamente por impossibilidade analítica provada (nó-set {0,1/2,3/4} não admite estimador universal; busca exaustiva em ℝ⁴ fecha a família). GAP-X permanece HOLD observational (a capacidade existe por caminhos públicos; fechar pagaria combo HIGH desnecessário). Sistemas acoplados e upgrade de status Generic→Complete estão em backlog-HOLD com gatilhos declarados, colidindo com pins vivos SOLV-002.
