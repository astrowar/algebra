# Decisiones — decisions em aberto do SymMath com CHECKBOXES para decisão do usuário

> Documento de apoio à seção DEC de `docs/TODO.md`. Cada decisão traz contexto real
> (código lido, não só docs), opções mutuamente exclusivas com prós/contras e custo
> estimado, uma recomendação de UMA linha (o usuário decide) e checkboxes editáveis —
> marque exatamente UMA opção por decisão (`- [x] OPCAO_X`).
>
> **ESTADO (higiene documental):** TODAS as decisões DEC-01..DEC-11, N1–N4 e o pacote D1–D7 estão
> MARCADAS e, na maioria, LANDEADAS — o rastreamento de execução vive em `docs/TODO.md` e no git
> log; este arquivo é o registro vinculante das ESCOLHAS, não da fila.
>
> Legenda de precedentes internos citados ao longo do texto:
> - **D01/D04 adversariais** (`tests/modules/core_integrity_test.cpp:104-116`): `x/x≢1` e
>   `0·(1/x)≢0` são FALSE honestos por contrato de domínio — qualquer promoção precisa
>   preservar ou reportar essa fronteira.
> - **ausência > palpite** (mission_rules + conformance §0.2): toda opção que fabrique valor
>   sem prova viola a regra da casa.
> - **F10 Estimated-jamais-promovido**: `BoundKind::{Rigorous, Estimated, Unknown}`
>   (`include/symmath/numeric/value.hpp:30`) — estimativa nunca se promove a rigorosa.
> - **Regra additive-only**: `include/symmath/**` só RECEBE declarações novas; assinaturas
>   existentes nunca mudam. Opções que a violam estão marcadas ⚠️.
> - Portões relevantes p/ custo: flash embarcado hoje 44.046 B ≤ 65.536 B
>   (`tools/size_budget.sh build-embed`); teto 200 KiB/módulo compilado.

## REGISTRO DE ESCOLHAS DO USUÁRIO (foco ESP32 — 2026-12-13)

Critérios: flash (44.046/65.536 B usados), zero mudança destrutiva na API pública, ausência > palpite.

| Decisão | Escolhida | Observação do usuário |
|---|---|---|
| DEC-01 | **B** | wrapper ~40 linhas sobre canon_rat_functions_equal; não quebra D01/D04 |
| DEC-02 | **A** (B depois) | só paga poly_canon se complexos-símbolo forem requisito no dispositivo; evitar D |
| DEC-03 | **D** (ou C) | custo zero de flash; A é pior (+3–6 KiB); B viola regra aditiva |
| DEC-04 | **B** | usa Greater/Less + BranchLimited existentes; evitar C (Piecewise imaturo) |
| DEC-05 | **C em fases** | COR-05 primeiro (overloads, quase sem bytes); tag F9 adiada para DES-01 |
| DEC-06 | **B** | fábricas açúcar sobre pow(fn,−1); sem enum novo |
| DEC-07 | **B agora, C depois** | ⚠️ C exige flag default-off + confirmar dead-strip de sin/cos/sqrt via size_budget.sh (FPU do ESP32 clássico/S3 é single-precision; C3 sem FPU); evitar D |
| DEC-08 | **A** | rename barato antes de qualquer outro lote tocar o módulo |
| N1 | **A agora, B depois** | B depende da DEC-05 — ordem obrigatória |
| N2 | **A** (diferir) | meta batida (85%); considerar C só pela família 2.55x |
| N3 | **C** | subset seguro; subir para A se goldens de série ficarem verdes |
| N4 | **A** | duas funções aditivas com falha nomeada por componente |

### Ordem de execução determinada
1. DEC-08 (rename antes de tudo)
2. DEC-01(B) + DEC-06(B) — ganhos rápidos independentes
3. N3(C) + N4(A) — correções pontuais/aditivas
4. DEC-04(B) — destrava TRG-02
5. DEC-05(C fases) → depois N1(B) — ordem obrigatória
6. DEC-07(B); C só após avaliação
7. DEC-02, N2, DEC-03 — adiados/só documentados

### Guardas ESP32 obrigatórias
- Regression-test de tamanho (`tools/size_budget.sh` + `module_budget.sh --check build-embed`) após cada decisão que toque poly_canon ou trig_identities (DEC-02, DEC-04, DEC-06, N3)
- Custos estimados do documento são textuais: verificar medindo o build real antes de reportar como feito

## Índice — decisão → o que ela destrava

| Decisão | Assunto | Destrava no TODO |
| --- | --- | --- |
| DEC-01 | Cancelamento racional no `equivalent()` público | COR-04; provas diretas A05/A06; base pública p/ L8/parciais |
| DEC-02 | `poly_canon`/`equivalent` com coeficientes ℚ(i) | CPL-05; XDO-05 (unificação das representações de i); complex_analysis D-complex-6 |
| DEC-03 | `IntegrateOverRegion`: API dedicada ou remoção do enum | limpa "promessa órfã" no enum Operation; define forma da tabela §1.16 da conformidade |
| DEC-04 | Política única de ramos (log/arcsin/potências, reais+complexas) | TRG-02; CPL-02; CPL-03 (arg); TRG-03 valores especiais π/2; D-complex-3/4 |
| DEC-05 | Canal de condições downstream + tags F9 | COR-05; SLD-04; MAT-03; MAT-06; hipótese a≠0 da Bhaskara paramétrica (ver N1) |
| DEC-06 | Kinds Sec/Csc na AST | INT-06 (tanh²/SR-47); família sec/csc geral |
| DEC-07 | Double-policy p/ avaliadores numéricos (F10/D29) | NUM-05; conversor BoundedValue↔Approximation; (opcional) ilha Complex D-complex-5 |
| DEC-08 | Renome poly-canon→canonical-kernel | higiene de nome (conformance D02-c) |
| N1 | Quadrática paramétrica ax²+bx+c: política de casus (Bhaskara simbólica, commit f1bea52 / SLD-02) — alias: o briefing da missão chamava isto de "DEC-09", ID que NÃO existe em docs/TODO.md; a fonte única usa apenas N1 | refinamento do SLD-02 recém-publicado; casus disc-sign; coopera com DEC-04/05 |
| N2 | WEIERSTRASS t=tan(x/2): escopo de sessão dedicada | INT-05 (SR-66/67) + SR-29 racionalizadora; família G&R 2.55x/2.21x |
| N3 | Refino `fold_sum` (fusão via poly_canon antes do fold) | INT-04; fecha linha fold_sum/combine da parametric_audit |
| N4 | Canais vetor/List públicos (derivada e limite sobre estruturas) | XDO-01; XDO-02 |

---

## DEC-01 — Promover cancelamento racional ao `equivalent()` público?

**Contexto.** O caminho REAL de prova já existe: `canon_rat_functions_equal`
(`src/internal/poly_canon.cpp:684-693`) normaliza frações e prova por multiplicação cruzada —
é o motor que faz o oráculo de derivação provar L1–L4 (`src/calculus/calc_detail.cpp:326`,
`src/calculus/integ_trigpow.cpp:208`). Mas o `equivalent()` PÚBLICO
(`src/core/equivalence.cpp:31-40`) canonicaliza apenas POLINÔMIOS: divisão devolve
`std::nullopt` → `false` honesto. Consequência pinada em goldens: D01 (`x/x` vs `1` = false),
D04 (`0·(1/x)` vs `0` = false) e A05/A06 (`1/x+1/y ≡ (x+y)/(xy)` NÃO provado publicamente).

**Atenção matemática central.** `canon_rat_functions_equal` prova igualdade como FUNÇÃO RACIONAL,
isto é, no domínio COMUM (onde ambos os lados estão definidos). `x/x` vs `1` passa na
multiplicação cruzada mas os domínios diferem (`x≠0` vs tudo) — promover SEM reportar domínio
quebraria D01/D04 e a regra ausência>palpite. Qualquer promoção precisa de canal de restrições
(o que amarra esta decisão à DEC-05).

**Opções** (custo = arquivos tocados + risco de regressão em goldens existentes):

- **OPCAO_A — Manter o status quo-correto**: `equivalent()` segue booleano estrito; A05/A06 seguem `[GAP-futuro]`; fixar o contrato com golden dedicado e fechar COR-04 como POR-DESIGN. Custo: ~0 (só doc/teste); regressão: zero; embarcado: zero. Pró: preserva D01/D04/adversarial intocados; zero superfície nova. Contra: COR-04 morto; parciais/simplify continuam dependentes do canal interno; consumers externos não têm acesso à prova já existente.
- **OPCAO_B — API aditiva de equivalência com domínio**: função NOVA pública (ex.: `rational_equivalent(l, r, assumptions)` ou `equivalent_with_domain(...) -> GuardedExpression`-like) sobre `canon_rat_functions_equal`, sem tocar o `equivalent()` booleano. Custo: 1 header (`include/symmath/algebra/rational.hpp` ou `core/equivalence.hpp`) + wrapper fino (~40 linhas) + goldens A05/A06; regressão: muito baixa (aditivo puro, motor canônico intocado); embarcado: bytes mínimos. Pró: A05/A06 viram `[REAL-testado]`; COR-04 abre; reusa o kernel já validado pelo oráculo; casas com DEC-05 (domínio via `GuardedExpression{expression, conditions}` já existe em `algebra/rational.hpp:30`). Contra: duas portas de equivalência coexistem (bool + guarded) — exige doc clara de quando usar cada uma; se escolher a rota Guarded, depende parcialmente da DEC-05.
- **OPCAO_C — Promover direto dentro do `equivalent()` com semântica CommonDomain**. ⚠️ Muda o contrato público do bool existing. Custo: média-alta — `equivalence.cpp` + revisão de TODOS os goldens que pinam D01/D04/adversarial/`SameDomain NotEqual` (matriz velha portada); regressão: ALTA por definição (os goldens adversariais EXISTEM para falhar aqui); embarcado: neutro. Pró: um único verbo de equivalência; A05/A06 resolvem sozinhos. Contra: destrói D01/D04 salvo mecanismo de restrição que a API booleana não tem onde devolver — matematicamente incompleta sem DEC-05.
- **OPCAO_D — Só expor `domain_restrictions`/restrições sem prova**: publicar as restrições de domínio do cancel (`domain_restrictions` já existe em `algebra/rational.hpp:38`) e deixar a PROVA forever interna. Custo: baixo; contra: não destrava A05/A06 nem COR-04 de fato — metade da opção B sem o proveito.

**Recomendação (1 linha).** OPCAO_B: promovent via API aditiva guardada — entrega a prova ao usuário sem tocar o contrato D01/D04 e reaproveita `GuardedExpression` já existente.

- [ ] OPCAO_A — Manter contrato estrito; fixar golden; fechar COR-04 como POR-DESIGN
- [x] OPCAO_B — API aditiva `equivalent`-com-domínio sobre `canon_rat_functions_equal` (GuardedExpression-like)
- [ ] OPCAO_C — Promover dentro do `equivalent()` booleano com semântica CommonDomain (⚠️ quebra D01/D04)
- [ ] OPCAO_D — Expor só restrições de domínio, manter prova privada

---

## DEC-02 — `poly_canon`/`equivalent` com coeficientes em ℚ(i)?

**Contexto.** `poly_canon.cpp` lista `Complex` entre as formas fora do domínio (`:7`, devolve
`std::nullopt`) e trata a constante `i` como ÁTOMO OPACO com chave `"C#i@origem"`
(poly_canon.cpp:99-104) — logo o normalizador NÃO conhece `i² = −1`:
`equivalent((x+i)(x−i), x²+1)` e `equivalent(i², −1)` devolvem false (complex_analysis.md
§6/D-complex-6). Mitigação já entregue: `complex_expand` fecha aritmética complexa LITERAL
(ℚ×ℚ) e existem `complex_conjugate`/`complex_abs` aditivas (`algebra/complex.hpp`).
Consequência colateral: XDO-05 — solver emite nó `Complex(0,k)` enquanto `complex_expand`
canonicaliza `constant("i")` (cross_domain_report.md:59): duas representações do mesmo número.

**Opções:**

- **OPCAO_A — Manter atom opaco**: identidades em ℚ(i) com símbolo seguem gap formal; a borda literal já coberta por `complex_expand` basta. Custo: 0; regressão: 0. Pró: core compartilhado (dono de outras frentes) intocado. Contra: CPL-05 e XDO-05 permanentemente fechados; `(x+i)(x−i)=x²+1` fica improvável publicamente para sempre.
- **OPCAO_B — Relação `i²=−1` na chave de átomo + redução cíclica**: marker especial p/ `constant("i")` em `atom_key` com pós-redução de potências de i módulo 4 nos monômios (não muda a ordem dos MonoKeys dos demais átomos → goldens atuais preservados por construção). Custo: média — `poly_canon.cpp` (~+120-180 linhas), suíte inteira verde obrigatória; regressão: MÉDIA-BAIXA (expressões com átomo i hoje não existem nos goldens canônicos, blast-radius estreito, mas é dono compartilhado — coordenação necessária); embarcado: pequeno. Pró: resolve D-complex-6 de ponta e dá base p/ unificar XDO-05; um único normalizador. Contra: toca core-integrity; mantém TWO verdades temporárias até XDO-05 unificar as representações.
- **OPCAO_C — Coeficientes gaussianos plenos `(p,q)∈ℚ×ℚ` no canon**: upgrade estrutural do mapa monômio→coeficiente. Custo: ALTO — reescreve a aritmética de `rat_of_*`/monômio; regressão: ALTA (todo o motor de Fase 1 atravessaria mudança); embarcado: maior payload por monômio. Pró: solution mathematically completa (divisão por constantes complexas dentro do canon etc.). Contra: desproporcional ao ganho atual (básico cobre todos os casos documentados).
- **OPCAO_D — Canal paralelo aditivo `complex_equivalent`**: função pública nova em `algebra/complex.hpp` que prova igualdade em ℚ(i) via o próprio `complex_expand` + canon racional por partes (re/im separados), sem tocar poly_canon. Custo: baixa-média (complex.cpp + header + tests); regressão: praticamente zero. Pró: isolado do core compartilhado; casa com conjugado/módulo já entregues. Contra: MAIS UM normalizador (viola espírito de revisão-redundância); não destrava XDO-05; trig complexas (Euler) seguem bloqueadas (dependem DEC-04 de qualquer forma).

**Recomendação (1 linha).** OPCAO_B: relação i²=−1 no atom_key com redução cíclica — menor custo que coefficients plenos e único caminho que também destrava XDO-05.

- [x] OPCAO_A — Manter atom opaco; ℚ(i)-com-símbolo permanece gap formal
- [ ] OPCAO_B — Atom-key com relação i²=−1 + redução cíclica em poly_canon
- [ ] OPCAO_C — Coeficientes gaussianos plenos (p,q) no canon polinomial
- [ ] OPCAO_D — Canal paralelo aditivo `complex_equivalent` sem tocar poly_canon

---

## DEC-03 — `IntegrateOverRegion`: criar API ou remover do enum `Operation`?

**Contexto.** `Operation::IntegrateOverRegion` vive em `include/symmath/engine/status.hpp:105`
com nome impresso `"integrate_over"` (`src/engine/status.cpp:152`) e aparece na lista de
operações declaradas, mas NENHUMA implementação real o usa: as integrais múltiplas vivem em
`nintegrate` multi-range e `integrate_definite`, e limites dependentes são GAP declarado
(cross_domain XD4; `staged_bound_difference` fecha estágios como `ConditionalUnchecked` —
XDO-03). É a ÚNICA operação sem dona de teste dedicada (conformance §1.16).

**Opções:**

- **OPCAO_A — Criar API dedicada** `integrate_over(expr, ranges...)` com status tipado e region-aware. Custo: ALTO — motor novo (região dependente exige FTC plena/ε-δ, casa com XDO-03); arquivos: calculus/integrate.* + headers + testes novos; embarcado: provável +3-6 KiB (verificar tetos); regressão: baixa (aditivo). Pró: elimina a promessa órfã com valor real; vira tabela formal na conformidade. Contra: semanas de trabalho para benefício incerto enquanto XDO-03 (bordas simbólicas) está aberto.
- **OPCAO_B — Remover do enum**. ⚠️ Mudança DESTRUTIVA em header público (enum member removal) — colide com a regra "headers públicos só aditivos"; exige exceção explícita do usuário. Custo pequeno de código (status.hpp/.cpp + goldens de `declared_operations`/api_surface + regen de inventário) mas perda simétrica: some o marcador HONRO de "gap conhecido" — justo o que a casa pratica ("ausência declarada").
- **OPCAO_C — Manter o órfão + documentação formal**: rotular explicitamente em API.md/conformance como "enum reservado; gap registrado; sem implementação", possivelmente vinculando ao LONG-01/03 se a região-dependente virar pré-condição do Hermite/Risch. Custo: ~0. Pró: zero risco; honra ausência>palpite. Contra: persiste a inconsistência estética que motivou a pergunta; readers podem esperar API.
- **OPCAO_D — Rebaixar a "planejada-but-deferred" com design doc primeiro** (mesmo padrão LONG-01): só aprovada após doc de design do motor de regiões/bordas. Custo: doc pequeno agora; implementação futura condicional. Pró: coerente com o tratamento de LONG-01/02 (doc antes de código). Contra: mais uma etapa burocrática se o usuário quiser já a API.

**Recomendação (1 linha).** OPCAO_D: tratar como LONG-style — design doc de integração-definida-region-first, implementar só depois (evita tanto a API precipitada quanto quebrar a regra aditiva para remover).

- [ ] OPCAO_A — Implementar já a API dedicada integrate_over com status tipado
- [ ] OPCAO_B — Remover do enum (⚠️ exceção à regra aditiva de headers públicos)
- [ ] OPCAO_C — Manter enum órfão com gap formal documentado (status quo+)
- [x] OPCAO_D — Congelar atrás de doc de design aprovado (padrão LONG-01/02)

---

## DEC-04 — Política única de ramos: log / arcsin / potências reais+complexas

**Contexto.** Estado espalhado e deliberadamente conservador:
- inversas: `sin(arcsin x)=x` sob bounds; `cos(arccos x)=x` sob bounds; `tan(arctan x)=x`
  incondicional (trig_identities, conformance §1.9); composição DIRETA `arcsin(sin x)` NÃO é
  provada — escolha de ramo (I-ramos; `SolveStatus::BranchLimited` existe em
  `solver/solve.hpp:42` mas nunca é produzido no solve real);
- log/potências: regras condicionais por hypothesis já maduram (`log(ab)` só sob positive(b);
  `log(exp x)=x` sob real(x)); `exp_power_rule` comenta "ramos complexos fora do escopo"
  (trig_identities.cpp:517);
- complexos: Euler/de Moivre/ramos de log-arcsin complexos são D-complex-3; `arg` é D-complex-4;
  complex_analysis §3 exige que a política de branch cuts complexa e a dos ramos das inversas
  sejam decididas JUNTAS ("uma única política de ramo principal");
- π: usado como átomo `constant("pi")` no Cardano (cardano_detail.cpp:200) mas NÃO conectado às
  identidades — bloqueia arccos(0)=π/2 (TRG-03) e arg.
Mecânica disponível: `PredicateKind::{Greater, Less, Equal}` já existem em
`assumptions.hpp:21`; inferência trivial ganhou em COR-07 (commit c09e659). Node `Piecewise`
existe na AST (`expression.hpp:37`).

**Opções:**

- **OPCAO_A — Branch principal universal documentado, incondicional onde sound e silencioso onde não**: adotar convenção principal (log: corte em (−∞,0]; arcsin/arctan: intervalo principal) como CONTRATO ESCRITO; identities incondicionais só onde matematicamente válidas; fora disso permanece ausência. Não cria machinery novo. Custo: doc + alguns goldens de contrato; regressão: zero. Pró: barato, imediato, consistente com D28. Contra: NÃO destrava TRG-02 (arcsin(sin x) por intervalo) nem CPL-02 — só organiza o que já existe.
- **OPCAO_B — Ramos por hypothesis de intervalo** (recommended shape): identidade `arcsin(sin x)=x` publicada SOMENTE quando hypotheses Greater/Less delimitam o intervalo principal; Solve publica `BranchLimited` quando não pode decidir; mesma convenção estendida a log/pot fracionárias e, na fase complexa, a branches de log/arg. Custo: MÉDIO — trig_identities (+regras intervalares), solve (produzir BranchLimited genuíno), goldens; usa machinery existente (Greater/Less), sem header novo. Regressão: baixa-média (novas saídas condicionalmente distintas — exigir dupla verificação). Embarcado: mínimo. Pró: destrava TRG-02, CPL-02 (fase complexa posterior), dá uso REAL ao BranchLimited; coerente com log-conditionals já ratificados. Contra: exige disciplina de testing por casus; users devem FORNECER hipóteses (sem hypothesis → ausência, sempre).
- **OPCAO_C — Piecewise na saída**: resolver ramos publicando `Piecewise(cond, valor)` (nó já existe!) em vez de ausência — ex.: solve de trig devolve casos por intervalo. Custo: MÉDIO-AlTO (geração+formatação+normalização de Piecewise ainda imatura — DES-03 pendente). Pró: informação rica ao usuário final. Contra: DES-03 (semântica relacional) ainda parcial — constrói acima de alicerce não-finalizado; risco de impressão ambígua.
- **OPCAO_D — Adiar globalmente**: manter ausência por partes até que D-complex-3/4 tenham motor próprio; fechar TRG-02/CPL-02 como gaps formais definitivos. Custo: 0. Pró: zero risco. Contra: TRG-02/CPL-02/CPL-03 morrem formalmente; contraria a fila #7 do plano de conformidade.

**Recomendação (1 linha).** OPCAO_B: ramos gated por hypothesis de intervalo (Greater/Less já existem), com BranchLimited genuíno no solve — é a única opção que realmente destrava TRG-02+CPL-02 sem Piecewise prematuro.

- [ ] OPCAO_A — Convenção principal só documentada (contract-writing, sem machinery)
- [x] OPCAO_B — Ramos publicados sob hypotheses de intervalo; BranchLimited real no solve
- [ ] OPCAO_C — Resolução em Piecewise na saída (aguarda DES-03)
- [ ] OPCAO_D — Adiar globalmente; TRG-02/CPL-02 viram gaps formais definitivos

---

## DEC-05 — Canal de condições downstream (Assumptions genérico vs GuardedExpression dedicado) + tags F9

**Contexto.** F4 original (`module_interaction_findings.md:132`): producers devolviam condições
que consumidores descartavam por construção da superfície (`substitute`/`simplify`/
`evaluate_numeric` tomam Expression puro). Desde então parte do caminho foi corrigido:
`cancel_with_domain` HOJE produz `Nonzero(x-1)` (`src/algebra/rational.cpp:255`; goldens
`algebra_simplify_rational_test.cpp:377-384` e `api_shape_test.cpp:798`). Mas faltam:
1. Consumidores a jusante receptivos — COR-05 (substitute/simplify recebendo condições);
2.`MatrixStatus::ConditionallyInvertible` existe no enum (`linalg/solve.hpp:87`) e é impresso
  (`solve.cpp:355`) mas NUNCA é produzido — inverse só proof rational-provable (MAT-03,
  dependente explícito desta decisão);
3.F9 (findings:262): sem tag de origem no nó List — solução de solver `{{1},{-1}}` relida por
  `try_matrix` como matriz 2×1; forma 0×0 legítima vira nulo na ponte (MAT-06);
4.A hipótese `a≠0` da Bhaskara paramétrica não é publicável hoje (commit f1bea52 cita este ID).
Carrier já existe: `GuardedExpression { Expression expression; Assumptions conditions; }`
(`algebra/rational.hpp:30-33`). `Assumptions` é o vocabulário compartilhado por simplify/
integrate/solve/limit/series/factor (`assumptions.hpp:4`). Nota honesta: a tag F9 de origem
exige REPRESENTAÇÃO (campo/portador no nó) — realisticamente casa com DES-01 (internalizar Node)
ou Long-03; decida-se aqui apenas o CANAL de condições.

**Opções:**

- **OPCAO_A — Canal só-de-premissa (Assumptions a montante)**: overloads aditivos onde consumers aceitam `Assumptions` como PREMISSA (substitute expr sabendo x≠0; simplifications guardadas); saídas permanecem Expressions puras — quem precisa de domínio composto reconstrói manualmente. Custo: MÉDIO-BAIXO — 1-2 overloads por consumer (structural.hpp substituate, simplify), helper comum de validity-check; regressão: baixa (aditivo); embarcado: mínimo. Pró: reusa VOcabulário único já maduro; habilita MAT-03 (condição det≠0 entra como premissa do downstream). Contra: saída UNGUARDED — F4 revive na direção reversa (consumidor perde a condição ao re-emitar).
- **OPCAO_B — Canal só-result-guard (GuardedExpression a jusante)**: producers retornam `GuardedExpression` (cancel pronto); consumers recebem-na e CONSUMEM as condições internamente antes de operar (ex.: `substitute(guarded, ...)` aplica e re-propaga restrição). Custo: MÉDIO — overloads que ACEITAM Guarded em substitute/simplify/expand + propagação de conjunction (`operator&&`/`with` já existem); regressão: baixa-média (paths novos precisam goldens próprios); embarcado: mínimo. Pró: alinhado à diretriz do tipo ("consumidor não possa descartar um sem o outro"); MAT-03 publica ConditionallyInvertible + a condição no Guarded result; SLD-04 ganha transporte end-to-end. Contra: exige decisão de como Guarded viaja através de pipelines longos (compose/apply).
- **OPCAO_C — Canal duplo completo (premissa E resultado guardado)**: both directions padronizados; pipeline cancel→substitute→evaluateNumeric carrega o domínio por inteiro. Custo: ALTO-MÉDIO (todos os consumers + conventions docs + suite de integração por pipeline — a suíte proposta integration_* do findings:435-471 dá o roteiro). Pró: fecha F4/F4b de ponta; destrava COR-05+SLD-04+MAT-03+MAT-06+N1(a≠0) num lote; máxima coerência arquitetural. Contra: superfície pública maior (vários overloads em ≥3 headers); mais goldens; coordenação com mantenedor-docs/API.md inevitável.
- **OPCAO_D — Status quo + fixar contrato**: registrar F4b como gap formal aceita, fechar COR-05/SLD-04/MAT-03 como bloqueados-eternos. Custo: 0. Contra: três itens do TODO morrem; a dívida arquitetural alertada em F4 ("ao implementar cancel de verdade, o bug já está arquitetado") continua armada.

**Nota transversal F9 (vale para A/B/C):** a tag de origem List e o encoding 0×0 exigem porte na representação de Node — recomendo ADIAR a tag para DES-01/LONG-03 e, neste lote, resolver apenas MAT-06 via factory aditiva documentada (ex.: `matrix_form_expression` distinto de `to_expression`, sem tocar o nó).

**Recomendação (1 linha).** OPCAO_C em fases (começar por substitute+simplify = COR-05, depois linalg = MAT-03/SLD-04): é a única que fecha o ciclo F4 nas duas direções e libera os quatro itens bloqueados.

- [ ] OPCAO_A — Só premissa: overloads com Assumptions a montante, saídas puras
- [ ] OPCAO_B — Só resultado guard: GuardedExpression produzido/consumido end-to-end
- [x] OPCAO_C — Canal duplo completo em fases (COR-05 primeiro, MAT-03/SLD-04 depois)
- [ ] OPCAO_D — Manter status quo; formalizar F4b como gap permanente

---

## DEC-06 — Kinds Sec/Csc na AST (fábricas aditivas)?

**Contexto.** `FnKind` (`include/symmath/core/expression.hpp:59-71`) tem Sin..Sign mas NÃO Sec/Csc/Sech/Csch — confirmado pelo comentário em `src/internal/trig_identities.cpp:109` ("tanh² exigiria kind Sec/Csc inexistente na AST: gap DEC-06 registrado, não forçado"). Consequência: INT-06 / SR-47 (`∫tanh(x)^2`, G&R 2.424-3) classificado FORA-or-ESFORÇO no residual_inventory. Ripple de adicionar enumeradores: `fn_kind_of`/`catalog_fn_names` (nodes.cpp), formatador, `atom_key` do poly_canon, `pythagorean_rule`, goldens de formato/catálogo e ctests `api_shape`/`api_surface_signatures` (regen). Módulo algebra-trig-structural tem folga de ~10x sob o teto 200 KiB (complex_analysis §8).

**Observação decisiva do código.** `sec(x)` e `csc(x)` são HOJE representáveis sem AST nova como `pow(cos(x), -1)` / `pow(sin(x), -1)`: `Mul`/`Pow` negativos já circulam (recíproca distribuída da U7b!, integral de tan usa `pow(cos,-1)` internamente e G&R 2.01-11 ∫tan está ✅ testado), e a piragráfica hiperbólica cosh²→1+sinh² chegou no commit a917e14 — daqui `tanh² = 1 − pow(cosh,−2)` derivaria por identidade já existente. Fábricas `sech/csch` açúcar-over-reciprocal seria pura superficialidade.

**Opções:**

- **OPCAO_A — Adicionar FnKind::Sec, Csc (+ Sech/Csch?)** ao enum público, catálogo e identidades dedicadas. Custo: MÉDIO — expression.hpp (enum+nomes), nodes.cpp catálogo, format.cpp, parser fn_kind_of, trig_identities (regras recíprocas+piragráficas), poly_canon (atoms), regen de API/inventários; regressão: média-baixa (catálogo muda → goldens de nomes; ordering de atoms novo só p/ expressões com sec); embarcado: pequenos. Pró: sec/csc de primeira classe (matching por kind, impressão `sec(x)` nativa, simplificações específicas). Contra: enum público é o ativo mais caro do repo; seis pontos síncronos coordenados; beneficiário REAL da amostra é só SR-47 (+1 caso).
- **OPCAO_B — Recíprocos como convenção oficial**: NENHUM enum novo; `sec/csc/sech/csch` viram fábricas AÇÚCAR aditivas que produzem `pow(fn(x),−1)` + doc/regras de pythagorean estendidas p/ formas com recíproco. Custo: BAIXO — 4 fábricas triviais em expression.cpp (+ decls aditivas), extensão de pythagorean_rule (~30 linhas), goldens; regressão: muito baixa (superfície existente); embarcado: quase zero. Pró: destrava INT-06/SR-47 e a família sec/csc SEM tocar o enum; coerente com o motor de expoentes já fundindo `x·x⁻¹`; impressão pode manter `sec(x)` via sugar do formatador depois. Contra: matching por kind não distingue sec de `cos^{-1}`-like structural patterns (patterns usam Pow base Fn — verificável nos goldens); users que esperam `FnKind::Sec` ficam frustrados.
- **OPCAO_C — Fechar INT-06 como FORA (POR-DESIGN)**: sem kinds E sem açúcar; tanh² fica ausência honesta registrada. Custo: 0. Contra: abandona caso alcançável barato (via B); a meta 80% já foi atingida, mas isto é dívida de SURFACE simples demais para virar gap permanente.
- **OPCAO_D — Só Sech/Csch (mínimo viável p/ tanh²)**: enumeradores hiperbólicos apenas. Pior que B em custo/pró — incluída só para completar o espectro; não recomendada.

**Recomendação (1 linha).** OPCAO_B: açúcar-over-reciprocal destrava INT-06 e SR-47 com blast-radius mínimo e preserva a regra aditiva do enum — melhor relação valor/preço da mesa.

- [ ] OPCAO_A — Enum FnKind::Sec/Csc(/Sech/Csch) de primeira classe
- [x] OPCAO_B — Fábricas açúcar sobre pow(fn,−1) + pythagorean estendida (sem enum novo)
- [ ] OPCAO_C — Declarar FORA/POR-DESIGN; tanh² permanece ausência
- [ ] OPCAO_D — Apenas Sech/Csch no enum (mínimo p/ tanh²)

---

## DEC-07 — Double-policy para avaliadores numéricos (F10/D29)

**Contexto.** D29 fixou `Numeric` como ilha opt-in (`numeric_value.hpp:1-54`: double explícito,
tolerância nomeada, nunca entra em raciocínio exato). F10 (findings:291) deixou quatro dívidas
conexas: (1) `BoundedValue` (midpoint/lower/upper + converged) e `Approximation` (Rational
value/error + BoundKind) não conversam — a fórmula óbvia `error=(upper−lower)/2` não está codificada
em lugar algum; (2) `Approximation{}` padrão lê `.value` como ZERO mágico sem checar
`trustworthy()`; (3) `bounded_roots`/`bracketed_root`/`definite_integral` devolvem contêineres
SEM FailureKind (único módulo do repo onde "not-supported" colide com "vazio"); (4) `n_value(digits≤0)`
não trap-eia. Precedente: F10/EEstimated jamais-promovido — conversão deve preservar BoundKind.
NUM-05 pergunta se `evaluate_numeric(sqrt(2))` pode um dia devolver aproximado. Impacto embarcado:
ativar avaliação de transcendentais puxa libc sin/cos/sqrt no flash (hoje 44.046/65.536 B) — flag
default-off mantém dead-strip.

**Opções:**

- **OPCAO_A — Manter a ilha; fechar NUM-05 como POR-DESIGN**: ausência é contrato; nenhum código. Custo 0/regressão 0. Pró: pureza D29 absoluta. Contra: F10 itens (1)-(4) seguem vivos; integradores continuarão reinventando cotas; bounded_roots segue sem FailureKind.
- **OPCAO_B — Camada de conversão honesta (sem policy decimal)**: função aditiva `approximation_of(BoundedValue)->Approximation` preservando BoundKind (Rigorous→Rigorous; Estimated→Estimated nunca promovido; convergência ausente→Unknown); FailureKind aditivo nos três contêineres; trap digits≤0. Custo: MÉDIO-BAIXO — numeric headers + numeric/value.cpp + solver/numeric wiring + goldens; regressão: baixa (aditivo); embarcado: mínimo (sem cmath novo além do já-linkado em bisseção racional). Pró: mata F10 inteiro; bounded values finalmente compostos; nenhuma mudança na fronteira D29. Contra: `evaluate_numeric(sqrt(2))` CONTINUA negando — NUM-05 na letra follow-the-question fica sem resposta positiva.
- **OPCAO_C — B + policy opcional de avaliador**: além do B, campo/opcional aditivo (`EvaluateNumericOptions{allow_approx=false}` default) que deixa evaluate_numeric produzir Approximation/BoundedValue p/ sqrt(2), cos(1) etc., claramente marcado Estimated. Custo: MÉDIO — options struct novo + wiring em structural.cpp (COR-03 politização anda junto) + goldens com tolerância host; regressão: baixa-média (caminho numérico novo precisa dupla verificação M-HOST); embarcado: só se linkarem — flag off mantém binário atual. Pró: responde NUM-05 SIM dentro do espírito D29 (opt-in, nunca mistura com exato); integra COR-03; users ganham saída decimal real. Contra: mais superfície; tentação social de ligar always-on (mitigar com doc + default off + golden de modo embed).
- **OPCAO_D — C + slot imaginário em Numeric (ilha Complex)**: inclui D-complex-5 (D29-c: `double imag` aditivo ou Complex{Numeric,Numeric}) habilitando validação numérica de raízes complexas (D-complex-2, hoje cego — roots.cpp:177). Custo: ALTO-MÉDIO — mexe em numeric_value.hpp compartilhado + formatador + poly_canon NS-05 rules; embarcado: payload duplicado real; regressão: média (tipos core). Pró: fecha a tríade F10+NUM-05+D-complex-2/5 num lote. Contra: amplifica blast-radius de tipos centrais numa decisão só; pode ser fatiada depois.

**Recomendação (1 linha).** OPCAO_C: conversor honesto + policy opt-in default-off — responde NUM-05 sem abrir mão de D29 e consome COR-03; o slot imag (D) fica para decisão fatiada posterior.

- [ ] OPCAO_A — Manter ilha D29 estrita; NUM-05 fechado como POR-DESIGN
- [x] OPCAO_B — Conversor BoundedValue→Approximation + FailureKind + traps (sem decimal policy)
- [ ] OPCAO_C — B + EvaluateNumericOptions{allow_approx} opt-in (default off)
- [ ] OPCAO_D — C + Imag em Numeric (ilha complexa; casa D-complex-2/5 no mesmo lote)

---

## DEC-08 — Renomear módulo `poly-canon` → `canonical-kernel` (cosmético)

**Contexto.** O módulo do manifest (`tools/modules.manifest:16`) agrupa `poly_canon.cpp`
(NORMALIZADOR polinomial privado do core-integrity) + `trig_identities.cpp` (MOTOR de identidades
transcendentais). O nome esconde a segunda metade — origina a sugestão D02-c da conformidade §3.
Verificado no código/tools: budget de módulo é ABSOLUTO (200 KiB, `module_budget.sh:27` não usa
baseline nomeada); `module_report.txt:3` reporta o LABEL 'poly-canon'; nomes dos ARQUIVOS fonte
independem do label; ctests de inventário (`api_docs_inventory`, `api_surface_signatures`) rodam
via tools/regen. Nenhum símbolo de código referencia o label do módulo.

**Opções:**

- **OPCAO_A — Renomear agora**: mudar o label no manifest + referências em docs (API.md, README se houver) + regenerar relatórios; rodar ctests de inventário. Custo: BAIXO (2-3 arquivos de metadado/docs; ZERO código); regressão: baixa (rodar regen_api + suite); coordenação: evitar janela em que outra frente esteja editando manifest (autopiloto/spawns ativos). Pró: higiene inmediata; names revelam conteúdo; antes que DEC-02 (se aceito) adicionem mais camadas ao módulo, o rename custa o mesmo e depois custaria churn duplo. Contra: históricos/commits antigos citam 'poly-canon' (aceitável — git log é imutável); micro-conflito com agentes ativos no manifest.
- **OPCAO_B — Renomear DEPOIS do desfecho do DEC-02**: agrupar a renome com eventual expansão ℚ(i), num único commit chore(docs+manifest). Custo: postergado; risco: dois renames ou rename perdido na poeira. Pró: evita mexer em metadado durante decisões abertas. Contra: "depois" no ritmo deste repo costuma virar nunca; se DEC-02 escolher OPCAO_A/D (não toca poly_canon), a oportunidade morre.
- **OPCAO_C — Não renomear**: registrar em docs/API.md a nota "poly-canon contém também trig_identities" e fechar D02-c como aceito-com-reserva. Custo: 0. Pró: zero churn. Contra: mantém a ambiguidade que motivou a pergunta.
- **OPCAO_D — Dividir o módulo em dois labels** (canonical-kernel p/ poly_canon + transcendental-identities p/ trig_identities): relatório/budget mais granular; exige manifesto+CMake+docs coordinated e redefine tetos por módulo. Custo: MÉDIO-BAIXO. Pró: clareza real de ownership/donor-provable (D-complex-6 nomeia dono). Contra: muda orçamento/granularidade de reporting no meio da campanha G&R — churn operacional.

**Recomendação (1 linha).** OPCAO_A: renomear agora (label de manifest é metadado barato e a janela livre é esta — o custo não cresce com o tempo, só o conflito potencial).

- [x] OPCAO_A — Renomear label agora (manifest+docs+regen)
- [ ] OPCAO_B — Adiar e agrupar com o desfecho do DEC-02
- [ ] OPCAO_C — Não renomear; nota explicativa em API.md
- [ ] OPCAO_D — Dividir em dois labels/módulos

---

## N1 — NOVA (descoberta fora do DEC): política de casus da quadrática paramétrica (Bhaskara simbólica, SLD-02)

**Contexto.** O commit `f1bea52` (feat(solver): Bhaskara SIMBÓLICA, SLD-02) publicou o par formal
`(−B∓√(B²−4AC))/(2A)` com radicais simbólicos (`src/solver/solve_detail.cpp:249-257`
`parametric_quadratic_roots` → `bhaskara_pair`): lider genérico tratado como parâmetro
genérico; lider literal zero ⇒ ausência (NotSupported pinado); `SolveDomain::Real` publica o par
com status `Unknown` porque o discriminante é indecidível sem hypotheses/Sturm; e a hipótese
`a≠0` NÃO é publicável (canal de condições = DEC-05). Gaps registrados no próprio commit: sistemas
com radicais simbólicos seguem NotSupported; interseção multi-equação exige raizes racionais.
Esta é uma decisão FORMAL pendente emergente do trabalho recém-publicado: o que o solve paramétrico
deve prometerr sobre CASUS e HIPÓTESES.

**Opções:**

- **OPCAO_A — Status quo formal**: par genérico + Unknown perpetuo; casus só quando o user instacia números concretos (goldens já cobrem (1,1,−1)≡(−1±√5)/2). Custo: 0. Pró: sound absoluto, zero regressão. Contra: casus nunca publicados; Real-domain recebe par possivelmente complexo sem classificação.
- **OPCAO_B — Casus condicionais sob hypotheses** (depende de DEC-05 + idealmente DEC-04): com `nonzero(A)` publicável e predicates Greater/Less, publicar pares distintos por casus do discriminante: disc>0 ⇒ dois reais; disc=0 ⇒ raiz dupla; disc<0 ⇒ par conjugado Complex; sem hypothesis ⇒ par formal+Unknown (hoje). Requer também hipótese a≠0 viajando (COR-05). Custo: MÉDIO — solve_detail + plumbing do canal escolhido + goldens por casus; regressão: média-baixa (saídas novas condicionalmente gateadas). Pró: torna o solve paramétrico genuinamente útil; usa só machinery existente; encaixa no BranchLimited/Generic já previstos. Contra: nada disto funciona sem DEC-05 resolvida primeiro — sequenciamento obrigatório.
- **OPCAO_C — RootOf-coerente**: emitir raízes paramétricas como `RootOf(polynomial, k)` normalizadas (node existe; normalização/parts de RootOf é SLD-03 pendente) em vez de radicais aninhados — unify com quínticos e cúbicos já em Radicals/Cardano. Custo: MÉDIO-AlTO (depende SLD-03). Pró: coerência end-to-end (SLD-03 fecha junto); parts/normalize uma vez. Contra: menos legível que Bhaskara formal p/ usuários; dupla verdade radical-vs-RootOf exige política de impressão.
- **OPCAO_D — Endurecer a superfície**: passar a RECUSAR quadráticas paramétricas sem hypotheses fornecidas (regressão controlada do comportamento publicado em f1bea52). Custo: BAIXO (gate + atualização de goldens do próprio lote). Pró: máximo conservadorismo. Contra: desfaz valor recém-entregue; usuários com parâmetros genéricos perdem a resposta formal que hoje funciona.

**Recomendação (1 linha).** OPCAO_B conditioned em DEC-05 (B primeiro, depois B-da-Bhaskara): casus-discriminant-under-hypotheses é o próximo passo natural e só destrava após o canal de condições existir.

- [x] OPCAO_A — Manter par formal + Unknown (status quo de f1bea52)
- [ ] OPCAO_B — Casus por sign-do-discriminant sob hypotheses (após DEC-05)
- [ ] OPCAO_C — Raízes paramétricas via RootOf coerente (casa com SLD-03)
- [ ] OPCAO_D — Recusar paramétrico sem hypotheses (conservar extremo)

---

## N2 — NOVA (escopo): WEIERSTRASS t=tan(x/2) — INT-05 / SR-66/67

**Contexto.** `residual_inventory.md` classifica SR-66 (`∫dx/(5+4·sen x)`, G&R 2.551-3) e SR-67
(G&R 2.553-3) como **ESFORÇO-alto**: exigem substituição WEIERSTRASS (subst simbólica genérica +
reconstrução do jacobiano) — framework NOVO de substituição; a seção real da tabela é grande mas a
amostra G&R local só tem 2 casos. Meta 80% JÁ atingida (76/89=85%); o teto real da amostra é 86/89
(elípticas fora). Item marcado `AGUARDA-ESCOPO` no TODO (INT-05)._sibling barato: SR-29 (subst
racionalizadora u=√x, família 2.21x) também exige o MESMO motor de substituição — portanto a
decisão de escopo vale por dois (e por L10/Euler, INT-09, que herda torres/expoentes da U2).

**Opções:**

- **OPCAO_A — Diferir**: meta batida; Weierstrass vira backlog indefinido; INT-05 permanece AGUARDA-ESCOPO formal. Custo: 0. Pró: foco em retails U7 restantes (INT-01/INT-11) com retorno melhor por hora. Contra: família 2.55x (racional-de-sen/cos LINEAR-FRAZIONALE) fica descoberta para sempre na prática.
- **OPCAO_B — Sessão dedicada: framework genérico de substituição simbólica** (motor subst com jacobiano em expressão; instancia Weierstrass E racionalizadora u=√x como estratégias; alimenta L10/INT-09). Custo: ALTO (framework novo — estimativa de sessões múltiplas; módulo calculus + detail; risk moderado de tocar integ_detail quente; embarcado a monitorar). Pró: destrava INT-05+SR-29+base de INT-09; técnica genérica (nunca lookup) — fiel ao princípio central da casa. Contra: esforço alto p/ +3 casos da amostra; risco de dispersão pós-meta.
- **OPCAO_C — Weierstrass MIRADO (caso-linear-fracionário)**: mecanismo restrito às formas `R(sen x, cos x)` com denominador afim (famílias 2.5xx da amostra): substituir t=tan(x/2), sen/cos→racionais em t, parciais em t (que já existe!), back-substitution — sem framework generalista. Custo: MÉDIO (nova linha em calc_detail reusando parciais + composite; goldens SR-66/67). Pró: cobre os 2 casos com 1/3 do esforço do B; mecânico e genérico DENTRO da classe. Contra: não ajuda SR-29/√x nem L10; será generalizável depois ou não.

**Recomendação (1 linha).** OPCAO_C se o usuário quiser a família 2.55x agora; caso contrário OPCAO_A — B (framework pleno) só com sessão própria confirmada, pois é investimento pós-meta.

- [x] OPCAO_A — Diferir (meta atingida; INT-05 backlog formal)
- [ ] OPCAO_B — Framework genérico de substituição (Weierstrass+racionalizadora+L10)
- [ ] OPCAO_C — Weierstrass mirado no caso linear-fracionário (reusando parciais/composite)

---

## N3 — NOVA (refino): `fold_sum` — fusão de termos semelhantes antes do fold (INT-04)

**Contexto.** `calc_detail::fold_sum` (`src/calculus/calc_detail.cpp:44-60`) funde RACIONAIS exatos
e DEDUPLICAVA termos estruturalmente iguais (`a+a→a`) — aritmeticamente incorreto em formas puras
(`a+a` deveria ser `2a`). Tentativa anterior de correção por multiplicidade REGRIU a absorção
assintótica `O(x²)+O(x²)` usada por `series/truncate_to_order` (parametric_audit.md:43) — BigO é
nó funcional (`FnKind::BigO`), não polinômio, e não pode ser somado como coeficiente. Rede de
segurança atual: o ORÁCULO de derivação barra qualquer proposta incorreta (vira ausência, nunca
publicação) — risco latente CONTIDO, mas é aritmética errada esperando um consumidor sem oráculo.
O refino correto apontado pela auditoria: fusão via `poly_canon` ANTES do fold. Combustível:
`canon_polynomial` já polynomializa Add/Mul/Pow com exponpositive-inteiro e devolve nullopt para
BigO/Lambda/etc. — exactamente o gate de segurança necessário.

**Opções:**

- **OPCAO_A — Fusão via poly_canon com gate de canonicização**: para cada grupo de termos da soma, tentar `canon_polynomial(term)`; SUCESSO ⇒ representar como monômios+coeficientes e somar (corrige `a+a→2a` para toda forma polynomializável); FRACASSO (BigO, Fn opacas, Lambda...) ⇒ dedup-existente preservado. Custo: MÉDIO (~+60-100 linhas em calc_detail; hot path do oráculo — benchmark mental: canon é O(nômes) e já roda lá nos checks); regressão: MÉDIA (golden de série/truncate absorção + todo pipeline de prova — exigir ctest 100% integral e goldens específicos `a+a→2a`, `O(x²)+O(x²)` intacto); embarcado: canon já linkado no lib — bytes quase neutros. Pró: fecha INT-04 de verdade; elimina aritmética incorreta na raiz. Contra: toca o caminho mais quente da integração; histórico de regressão documentada nesta linha exata.
- **OPCAO_B — Downgrade a POR-DESIGN documentado**: dedup permanece; registrar oficialmente "fold_sum não combina coeficientes; correção garantida pelo oráculo; consumers diretos devem evitar". Custo: doc apenas. Regressão: zero. Pró: honestidade via documentação; zero risco. Contra: mantém aritmética incorreta conhecida; qualquer consumidor futuro SEM oráculo (users da library) herda o bug silenciosamente — tensiona ausência>palpite na direção "forma errada porém bonita".
- **OPCAO_C — Subset seguro mínimo**: combinar APENAS termos idênticos structuralmente quando ambos são polynomializáveis-racionais-puros (casus `x+x→2x`, `x²+x²→2x²`) via teste rápido `canon_polynomial!=null`, ignorando o resto; sem reestruturação do algoritmo de fold. Custo: BAIXO (~30 linhas locais); regressão: BAIXA (só multiplica coeficiente onde hoje deduplicava; series usa O-nodes ⇒ fora do subset por construction); embarcado: neutro. Pró: 90% do valor corretivo com 30% do risco; degradação graciosa. Contra: formas parcialmente-canonicalizáveis (Fn dentro de Mul) seguem dedup — cobertura parcial assumida.

**Recomendação (1 linha).** OPCAO_C agora, escalando p/ A se os goldens de série ficarem verdes easy — corrige o caso concreto com risco mínimo e respeita o precedente de regressão já sofrido nesta linha.

- [ ] OPCAO_A — Fusão plena via poly_canon antes do fold (gate de canonicização)
- [ ] OPCAO_B — Manter dedup; rebaixar INT-04 a POR-DESIGN documentado
- [x] OPCAO_C — Subset seguro: combinar só termos canonicizáveis (correção pontual)

---

## N4 — NOVA (superfície): canais públicos vetor/List para derivative e limit (XDO-01/XDO-02)

**Contexto.** `differentiate(list(...))` e `limit(List, ...)` são AUSÊNCIAS honestas hoje
(cross_domain XD1d/XD6a; probe `tools/probe_cross_domain.cpp`): consumidores iteram componente-a-componente.
O TODO marca ambos `AGUARDA-DECISÃO (superfície)` sem DEC numerado. Precedente interno relevante:
`integrate_iterated`/limit_nested têm superfícies próprias; MapThread/all_lists tratam listas
desiguais no engine (triagem do TODO); a regra da casa proíbe wrapper que esconda falha por
componente (F13 propagate-failure é gap irmão).

**Opções:**

- **OPCAO_A — Wrapper componente-a-componente aditivo**: funções novas `derive_vector(expr_list, var)` / `limit_vector(...)` iterating com propagação estruturada de FailureKind (primeiro componente não-diferenciável ⇒ falha nomeada, não vazio mudo). Custo: BAIXO (~2 funções + decls + goldens); regressão: zero (aditivo); embarcado: mínimo. Pró: destrava XDO-01/02 com a MENOR superfície; honesty preservada. Contra: mais um par de funções-top-level quando um canal genérico existiria; overlap conceitual com map_terms.
- **OPCAO_B — Canal genérico sobre containers**: um único traversal público container-aware (derivative/limit aplicados element-wise via infra de níveis walk.cpp) cobrindo List hoje e Matrix amanhã. Custo: MÉDIO (design de container-polymorphism público; surface maior; coordenação com engine/walk); regressão: média (infra compartilhada). Pró: solução estrutural única (espírito revisao-redundância); serve XDO-01/02+E structures futuras (case 1 da missão dominios-cruzados). Contra: super-speculative p/ 2 callers atuais; risco de englobar Matrix sem tag F9 resolvida (ambiguidade de List!).
- **OPCAO_C — Manter ausências como contrato**: loops manuais do consumidor são a API; registrar XDO-01/02 como POR-DESIGN. Custo: 0. Contra: dois itens AGUARDA-DECISÃO permanecem aguardando para sempre; consumers repetem boilerplate.

**Recomendação (1 linha).** OPCAO_A: wrappers aditivos com propagação honesta de falha — barato e destrava os dois; o canal genérico (B) só merece existence se Matrix entrar no jogo (o que exige a tag F9/DES-01 primeiro).

- [x] OPCAO_A — Wrappers aditivos derive_vector/limit_vector com FailureKind propagado
- [ ] OPCAO_B — Canal genérico container-aware único (List hoje, Matrix amanhã)
- [ ] OPCAO_C — Manter ausências; XDO-01/02 fechados como POR-DESIGN

---

## DEC-09 — Política `x^0` simbólico vs literais (origem EQU-002, auditoria soundness)

**Contexto.** O motor recusa `0^0` nos literais mas `equivalent(x^0, 1) = true` sem hipótese nonzero(x) (`poly_canon.cpp::int_pow`). Em ℂ\{0} a identidade vale e muitos CAS usam `x^0 = 1` por convenção. Revisor do relatório classificou como decisão de política, não bug — rebaixado de S1 a aguardando-decisão.

**Opções:**
- **OPCAO_A — Exigir nonzero(x)**: `x^0≡1` só com condição/hypothesis; consistente com o gate de literais; custo: comportamento existente vira ausência em alguns consumers (mudança observável — verificar goldens).
- **OPCAO_B — Convenção `x^0=1` documentada**: aceitar como definição total (como na maioria dos CAS); atualizar header/doc declarando a convenção e alinhar os literais (`0^0` passa a ser 1 ou segue recusado por coerência — decisão dentro da opção).
- **OPCAO_C — Híbrido**: `x^0=1` para átomo/símbolo livre + literal 0 continua recusado, documentados ambos no contrato público.

**RECOMENDAÇÃO (1 linha).** OPCAO_C: convenção explícita no header para símbolos livres, recusa preservada para 0⁰ — menos mudança observável, consistência documentada.

**DECIDIDO PELO USUÁRIO — A.** Racional registrado: (1) C cria assimetria que o próprio EQU-002 descreveu (`equivalent(x^0,1)=true` mas `equivalent(0^0,1)=false`; substituir x=0 muda o resultado); (2) A é a única opção coerente com D01/D04 — domínio-honesto vale mais que conveniência; `x/x ≢ 1` sem condição e `x^0 ≢ 1` sem condição são o mesmo princípio. **Condição de aplicação: medir antes** — aplicar A num branch isolado, rodar goldens+suíte e contar quantos consumers dependem de `x^0→1` (provável: diff de potências, series); se poucos, fecha; se muitos, reverter para C COM a consequência escrita no header. Implementação permitida via só `Assumptions` de entrada (ausência sem hipótese; `true` com nonzero(x)) — não depende do canal da DEC-05 estar pronto.

- [x] OPCAO_A — Exigir nonzero(x) *(decidido)*
- [ ] OPCAO_B — Convenção total x^0=1 documentada
- [ ] OPCAO_C — Híbrido documentado (recomendada)

---

## DEC-10 — Domínio/convenção em limites unilaterais de ramos (origem CAL-002)

**Contexto.** `limit(√x, x→0)` bilateral devolve Exists=0 sem condição (`limit_detail.cpp:63,409`). Sob ramo complexo principal o resultado é defensível (≈ pelos dois lados analiticamente); sob ℝ puro o limite bilateral NÃO existe (domínio só à direita). Depende de convenção ℝ vs ℂ ligada a DEC-04. Revisor sugeriu rebaixar a S2/decisão.

**Opções:**
- **OPCAO_A — Domínio real declarado**: limites bilaterais checam domínio lateral; √x→0 bilateral vira condicional/Unknown honesto (alinha com gates positive() existentes).
- **OPCAO_B — Convenção complexa documentada**: manter Exists=0 e declarar no header que avaliadores assumem ramo principal ℂ.
- **OPCAO_C — Manter o estado atual**: documentar ambiguidade no header como KnownLimitation até DEC-04 fechar.

**RECOMENDAÇÃO (1 linha).** OPCAO_A se DEC-04 consolidar domínio-real-first; senão C temporário.

**DECIDIDO PELO USUÁRIO — C agora, A depois.** Motivo distinto do texto: a DEC-04=B já usa hipóteses de intervalo (Greater/Less), mecanismo certo para decidir lado — logo A é compatível com ela e NÃO depende dela estar pronta; C é a escolha segura enquanto o domínio da biblioteca não está declarado. Duas ressalvas obrigatórias: (1) **documente de forma verificável** — golden pinando `limit(√x, x→0) = Exists 0` marcado como convenção temporária, para saber exatamente o que muda quando A chegar; (2) **checar consumidores** — se algum usa `limit` para validar domínio (ex.: oráculo de integração definida), o Exists 0 bilateral pode propagar; conferir antes de deixar como está.

- [ ] OPCAO_A — Checar domínio lateral (real-first)
- [ ] OPCAO_B — Declarar convenção ℂ no contrato
- [x] OPCAO_C — Conhecido-limitação temporário até DEC-04 *(decidido; A agendado depois, com golden pin da convenção + varredura de consumidores antes)*

---

## DEC-11 — Condições de domínio em ∫tan (origem CAL-003)

**Contexto.** `integrate(tan(x))` fecha sem conditions enquanto o irmão `∫1/x` recebe condition — inconsistência interna confirmada dinamicamente pelo auditor (`integ_detail.cpp:460 collect_poles`). Auditado como S2-candidato; revisor concordou que o argumento forte é a assimetria com 1/x.

**Opções:**
- **OPCAO_A — Publicar condições de polos** em tan/sec/csc como 1/x já publica (consistência mínima).
- **OPCAO_B — BranchLimited nomeado** quando a primitiva depende de ramo (alinha com DEC-04=B).
- **OPCAO_C — Tratar junto com DEC-04(B)** quando a onda de branches pousar (evita duas mexidas no mesmo arquivo).

**RECOMENDAÇÃO (1 linha).** OPCAO_A agora (barato e fecha a assimetria), B/C quando DEC-04 executar.

**DECIDIDO PELO USUÁRIO — A**, com duas exigências de implementação: (1) a raiz é `collect_poles` só visitar `Pow⁻¹` — tan é sin/cos internamente e os zeros de cos(x) vêm de DENTRO de uma função; adicionar 'tan à lista' falharia para `∫1/sin(x)` e `∫log(sin(x))`. Coletar de forma GERAL os **argumentos de funções com domínio restrito** (log, tan, sec, csc, cot, sqrt de índice ímpar). (2) Testes de vizinhos obrigatórios: `tan(2x+1)`, `tan(x)^2`, `1/cos(x)`, `1/sin(x)`, `log(sin(x))` — se só `tan(x)` literal ganhar condição, repete o padrão SOLV-003 (cobre instância, não família).

- [x] OPCAO_A — Polos publicados como 1/x *(decidido; implementação geral por argumento-de-função, não por lista de funções)*
- [ ] OPCAO_B — BranchLimited nomeado
- [ ] OPCAO_C — Juntar com a onda DEC-04(B)

---

## PACOTE PÓS-QUESTIONÁRIO — decisões D1–D7 + bônus (registro formal)

> Fonte: docs/archive/questionario_decisoes.md (arquado; respondido) + resposta textual do usuário. Vale como registro vinculante; ordens de execução abaixo prevalecem sobre filas antigas.

- **D1 SOLVER-ENGINE — GO só F1+F2** (NÃO o total). DEC-S1=A (Replacement paramétrico) COM condição: família x=π/6+2πn, n∈ℤ sai `Partial`/`BranchLimited` sempre que não houver prova de completude — convenção menos explícita só é aceitável se o status carregar a informação. DEC-S2: coerente com DEC-09=A (hipótese nonzero explícita). DEC-S3=A (pipeline interno, zero API nova). Pré-requisito dentro da F2: **π não-opaco (TRG-03) primeiro**. Condição estrutural: auditoria completa do solve ANTES da F1 — confirmada como executada (retomada SE1–SE5 oficial com raízes estranhas/perdidas/multiplicidade/sistemas, ~490+36 casos, worktree limpo @ d980b5c; NÃO foi só o SOLV-001).
- **D2 LTO — Fase 1 agora** (option SYMMATH_LTO default-OFF, guard GNU-não-MinGW); **Fase 2 só após hardware físico E high-water-mark**: frames "quase neutros" não bastam se inlining cross-TU muda profundidade em canon/derivação recursionais.
- **D3 Onda S — S1→S2→S3**; S3 DEPOIS do desenho da arena (vizinho do D4, senão small-buffer refaz o trabalho); S4 FORA.
- **D4 — high-water-mark AGORA e ANTES de D1**, dois requisitos: (1) medir em **xtensa/QEMU**, não só host (frames x86-64 não transferem); (2) **limite de profundidade configurável por orçamento (`SYMMATH_STACK_BUDGET`)** devolvendo ausência honesta antes de estourar — mitigação real; arena de bignum depois, guiada pelos números (RAM/tempo, não derruba chip).
- **D5 DES-12 — (D)+(C)** híbrido; contrato escrito PRECISA listar QUAIS APIs usam identidade como recusa (sem isso vira doc genérica); (B) FrontierReport fica para F9/DES-01.
  - **[SUPERADA PARCIALMENTE pelo usuário em momento posterior]**: 'Acho que a Lib já está madura o suficiente para retornar uma Expression que informa um erro ao invés de retornar a identidade.' Interpretação registrada pelo orquestrador: a fase de formalização-do-mudo (D) e o campo opcional (C) permanecem VALIDOS como base, mas a opção **(B) volta à mesa com mandato de execução** — rejeição-por-identidade deve virar sinalização estruturada de erro nos lotes seguintes. Forma exata (símbolos novos vs payload reusando FailureKind/status existentes) é decisão de design do lote sob regras additive-only/revisor — ver lote DES12-FRONTIER.
- **D6 GAP-02 — (A)** move exact_sqrt a dono compartilhado; TIMING: só depois dos fixes de EQU-001 (landingado) e hipóteses de sinal em √ concluídos — nunca os mesmos arquivos simultaneamente. Racional: histórico de bugs de duplicação nesta base (EQU-001 é exemplo de lógica divergente entre ramos).
- **D7 — manter rejeitada** (porta dupla = drift certo; caso de uso concreto reavalia).
- **Bônus autorizados:** SR-14 flip barato CONDICIONAL a testes de vizinhos obrigatórios (Pow(base,−k) com k variável, base a·x+b — anti-SOLV-003) · SOLV-D1 isolado SIM e ANTES do engine (falsa completude = mesma classe do SOLV-002; propagaria p/ F1+F2) · sampler nintegrate (1,1M allocs/op) AUTORIZADO depois do high-water-mark, só pré-avaliando a árvore uma vez, sem mudar semântica numérica (F10 intacto).

**ORDEM VINCULANTE:** (1) SOLV-D1 isolado [em curso] → (2) auditoria solve ✓ já concluída integralmente → (3) D4 high-water-mark xtensa/QEMU + SYMMATH_STACK_BUDGET → (4) D2 Fase 1 + D3 S1 → (5) D1 F1+F2 começando por π não-opaco → (6) D3 S2/S3 pós-arena-design, D6(A), bônus SR-14 e sampler.

---

*Gerado pela missão 'decisões-em-aberto'; choices marcadas pelo usuário ao longo das campanhas.
Este arquivo é IMUTÁVEL como registro de escolhas: decisões novas entram por seção apêndice com ID
novo (nunca reutilizar ID — precedente registrado: alias obsoleto "DEC-09" da Bhaskara ≠ DEC-09
atual). O questionário de origem (`docs/archive/questionario_decisoes.md`) foi ARQUIVADO: o registro
vinculante do pacote pós-questionário é a seção §PACOTE PÓS-QUESTIONÁRIO acima.*
---

## APÊNDICE QV2 — Respostas ao questionário v2 (decisões vinculantes do usuário)

Fonte: docs/questionario_decisoes_v2.md respondido pelo usuário. Ordem global decretada: **(1) destruição iterativa → HWM com LTO ligado → LTO Fase 2 → depois o resto.**

1. **SZ-P4 = (c)** iterativizar destruição, com **(b)** margem maior como interina. Restrição técnica dura: destruição iterativa NÃO pode alocar no caminho de destruição (vector como pilha aloca justamente quando a memória aperta) — preferir LISTA INTRUSIVA reaproveitando os próprios nós (filhos movidos p/ cadeia ligada pelo ponteiro do nó que morre). Pós-(c): REFAZER a bisseção de N* — outras recursivas (integrate_node frame 1.328 B, canon, derivação) passam a ser o gargalo; o teto atual mediu destruição como limite.
2. **P-SAMPLER-RATIONALS = (i)** profundidade racional limitada, DEPOIS do item 1. Duas condições: (a) DOIS pins definidos de antemão — byte-idêntico evals=1837 (casos sem truncamento) E novo pin com cota de erro provada (F10: Estimated nunca Rigorous); onde a profundidade corta, saída muda por construção; (b) avaliar painéis DIÁDICOS (denominadores potências de 2): mesma refinação, divmod vira deslocamento de bits.
3. **LTO = esperar HWM, não hardware físico.** Sequência: (c) do item 1 → HWM com LTO LIGADO → Fase 2. HWM antes de (c) perderia sentido (frames mudam). Build ESP32 físico desejável como confirmação final, não bloqueio.
4. **F9/DES-01 = (B) adiado conscientemente.** Tag NO NÓ custa RAM em todos os nós — recurso mais escasso; só vale com demanda concreta de Matrix. Se aparecer: tag nos BITS LIVRES de campo existente, não campo novo.
5. **COR-01b/c = NO-GO.** Mudança de semântica pública; regra aditiva existe para isso. Pré-condição se revisitado: grep por usos de with_rule(Identifier) com consumidores auditados; saída aditiva correta = SOBRECARGA NOVA COM kind (antiga intocada), nunca alterar a existente.
6. **XDO-07 = (B)+(C).** Vizinhos obrigatórios anti-SOLV-003: ∫₋₁¹1/x e ∫₋₂³1/x (assimétrico, PV=ln(3/2)) devem dar PV; ∫₋₁¹1/x² NUNCA emite PV; polo duplo/ordem par sem PV; PV só quando polo SIMPLES e interior.
7. **DEC-B = B3** híbrida (permissiva default na Fase 1; estrito posterior sem impacto de assinatura).
8. **DEC-C = C1-enumerada** fatia reduzida: entregar só EVEN/ODD (+PERIODIC) nesta rodada; Continuous/Differentiable com campo de intervalo em Assumption FICA PARA QUANDO HOUVER CONSUMIDOR (com B3 permissivo, nenhum dos dois é necessário agora).
9. **DEC-D = D1** (aridade 1 na Fase 1; D2 futuro barato — derivative_term já suporta orders multi-variável nos dados).
10. **GAP-G1 = (ii)** generalizar convenção ODE, COM CRITÉRIO DE ACEITAÇÃO CONCRETO: d/dx f(g(x)) sai como f'(g(x))·g'(x), impresso e REPARSIADO igual; f'(2) sai de substitute. Se não der sem remendo, (i) Apply-inert é mais uniforme. Orquestrador lê o rascunho .szwork/recon_funcoes_abstratas_fase1_contrato.md antes do fechamento.

**Onda autorizada:** MAT-04, NUM-02, XDO-03, XDO-04. Segurados pelo usuário: SLD-05 (espera auditoria completa do solve — NOTA ORQUESTRADOR: retomada SE1–SE5 concluída e SOLV-D1 corrigido em 26b2416; hold permanece por escolha), INT-08/11/12 ('integ_detail/integrate com CAL-001/003 em aberto' — NOTA: CAL-001 landedu d980b5c, CAL-003/DEC-11A c9c48e7; hold válido por escolha, não bloqueio técnico), CPL-* (deps DEC-04/poly_canon). A ordem global acima prevalece sobre a fila.
