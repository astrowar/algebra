# Campaña COMB — diferenciação × dsolve × ndsolve (integração) — FECHADA

Missão do dono: 'combine com dsolve e ndsolve' — bateria adversarial estendida aos COMPOSTOS.

## ENTREGA
- tests/comb_integration_test.cpp (NOVA, append-only, registrada em symmath_math_calculus via
  target_sources; SYM_MATH_REGISTER("comb_integration","calculus")). ZERO edição de src/include/
  testes-existentes (só CMakeLists += 2 linhas de registro). Corpus ui NÃO tocado (≥208 livre).
- Commits fatiados por família (português):
  * 4d2001b fase C1 — gates de resíduo D×dsolve (68 verificações)
  * d4c270b fase C2 — simbólico × faces numéricas (+35 = 103)
  * 427e34d fase C3 — trio GT cruzado Wolfram (+12 = 115)
- Gates finais: ctest raiz 26/26 ✓; ui/build-adapter 207/207 ✓. Push NÃO feito (não autorizado).
- Coordenação: nested-d-fix estava IDLE; commits NÃO mudam resultados visíveis no REPL
  (suíte nova de ctest; sem corpus ui) — aviso pré-commit dispensado pelo protocolo.

## CLASSIFICAÇÃO (padrão campanha)
Total: 115 verificações verdes. Contagens por família:

### C1 [DERIVA×DSOLVE] — 10 grupos, 68 verificações
- OK plenos: cc-reais base, cc-trig y''+y e amortecido, cc-dupla, param-k², CE dupla e raízes±1
  (ADICIONAL), RIC03 (gate NÃO-linear y→fam/y'→D(fam)), Hermite n=0..4 (n=4 ADICIONAL; cadeia
  nativa — y já eliminado pela publicação, medição contrariou a expectativa da spec), Airy-base e
  scaling b=−1 via canal DECLARADO special_derivative, logística implícita (FunctionOf + derivada
  total + y'→g(y)) e logística-K simbólico (ADICIONAL), recorrência {1,6} + Hanoi forçante
  (witness exato à mão).
- Casos ADICIONAIS que abrem o portão SIMBÓLICO mas fecham por WITNESS (rotulado/reportado):
  coef racionais −7/2 (raízes √17), parâmetros c=k e c=sin(2k) (k=0.7), witnesses ≤1e-9.
- [BUG-COMB-01] (characterization VERDE, 6 pinos): normalizações de spelling equivalente NÃO dobram
  — exp aninhado vs plano (LFO), cadeias pow(sin(2k),1/2)/√17, shift discreto pow(r,n−1), dobra
  cúbica (scaling b=8). Precedente BUG-DAS-02; matemática fecha, normalização abre.
- [BUG-COMB-02] (characterization, pino em C2): sistema inconsistente → InvalidArgument onde
  existe canal proven_empty (rótulo trocado; ausência preservada). DESTAQUE MODERADO.
- [TODO-COMB-03]: Riccati geral com yp verificada: ResourceLimit vs DSolve fechado (GT linha 8).
- [TODO-COMB-05]: canal D nativo não itera além de ordem 1 em nós especiais (D(D[Ai])=null;
  átomo estrutural ordem-1 honesto). Canal certo = special_derivative.

### C2 [SIMBÓLICO×NUMÉRICO] — 7 grupos, 35 verificações
- OK plenos: ±√2 solve≡n_roots(Rigorous)+host; Q(i) CONVERGÊNCIA EXATA (nó Complex re/im
  racionais ≡ par exact/error-zero do reticulado + complex<double> host); racionais {2,3}
  concordância ESTRUTURAL; trio cardano≡n_roots≡GT (x³−x−1); bracketed x²−2 Rigorous;
  ausências legítimas pinadas (bounded_roots(x²+1) Converged-sem-raiz; fib CharacteristicRoots
  Incomplete + período não alegado; symbol_not_bound); witness amostral semeado
  mt19937_64(20250208 DOCUMENTADO) cf(n)≡regra; Hanoi estrito n=0..12.
- [TODO-COMB-01] (3 pinos): n_value recusa as próprias raízes publicadas — non_integer_exponent
  (√2), unsupported_form (rootof, Complex). Recusas NOMEADAS honestas; ponte coberta por witnesses.
- [TODO-COMB-02] (2 pinos): find_root/find_root_bracketed sem rota elementar fora do polinômio
  (cos/sin/exp: NotSupported SEM reason literal — canal-motivo não preenchido neste caminho).
- [TODO-COMB-04]: Radicals devolve UMA solução status-measured (vs RootObjects Complete×3).

### C3 [GT CRUZADO Wolfram] — 3 grupos, 12 verificações
- Literais do oráculo tmp/comb_gt.wl (tmp/comb_gt_out.txt) COLADOS como texto medido.
- OK plenos/trios convergentes: x²−2, x³−x−1 (1e-12), Q(i), cc-reais, param-k², Airy (estrutural),
  CE dupla sob reescrita documentada C[2]_WM=C#2/2, logística (forma explícita WM satisfaz EDO,
  witness host; forma implícita provada em C1), Hermite n=2 (membro ≡ ramo C[2]=0 sob C[1]_WM=4·C#1,
  reescrita EXPLÍCITA; GT linha 21 confirma pertinça), cos(x)=x (WM≡Newton-host; recusa SymMath =
  ausência coerente), RSolve {1,6} e Hanoi (aritmética inteira exata à mão + numv rotulado).
- Divergências só-três-vias DOCUMENTADAS pro dono (sem valor errado em nenhum lado): Riccati geral
  ([TODO-COMB-03]); airy-scaling spelling de ramo cúbico (Ai[b^(1/3)x] vs Ai(−(−b)^(1/3)x));
  logística explicit-vs-implicit; escala de constantes arbitrárias (CE/Hermite).

## ARTEFATOS
- tests/comb_integration_test.cpp (~1180 linhas) — suíte viva (ctest math_calculus).
- tmp/comb_gt.wl / tmp/comb_gt_out.txt — oráculo (24 linhas Print).
- Sondas: tmp/comb_c1_probe.cpp, comb_c1b_probe.cpp, comb_c1c_probe.cpp, comb_c2_probe.cpp,
  comb_c2b_probe.cpp, comb_c2c_probe.cpp, comb_c2d_probe.cpp, comb_misc_probe.cpp, comb_airy_d.cpp.
- tmp/comb_standalone.exe — build rápido da suíte fora do ctest.

## NOTAS METODOLÓGICAS (M1 validada de novo)
- Minha 1ª fórmula do Newton para cos(x)−x estava errada (derivada trocada → π/2 em vez do número
  de Dottie 0.739…) — pega na hora pelo GT Wolfram; lei da casa confirmada NA própria campanha.
- Primeira versão do pin Airy assumiu differentiate(Ai)=null; medição mostrou átomo Derivative
  ordem-1 presente e null só na 2ª iteração — pin corrigido pela medição, não pela suposição.
- GT linha 22 originally escrevida errada (esqueci o fator x em y''−8x·y); corrigida antes de pinar.