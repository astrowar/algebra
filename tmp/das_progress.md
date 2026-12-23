# DAS-001 — Differentiation Adversarial Suite (progresso anti-bloqueio)

## Missao
Bateria adversarial do operador D (§1..§12 da spec do dono). Characterization-first;
zero edição src/include; suites append-only ctest; commits fatiados por família (pt-BR medido); push NÃO autorizado.

## Estado
- [ ] Setup: build lib + sonda de comportamento em tmp/
- [ ] Checklist-10 reconstruído (placeholder {t[0]}) com reprova matemática por caso
- [ ] Seções §1..§10 implementadas como suíte tests/calculus_diff_adversarial_test.cpp
- [ ] GT Wolfram para traduzíveis (x^x etc.)
- [ ] ctest raiz + ui verdes
- [ ] Commits fatiados

## Decisões registradas
(serão preenchidas)

## Medições-chave (@HEAD 8538616, sonda tmp/das_probe*.cpp)
- Nenhum derivado MATOMATICAMENTE ERRADO encontrado em §1..§9 — todos conferem com GT Wolfram
  (tmp/das_gt.wl) ou reprova manual.
- SPEC DO DONO TEM ERRO: §9e D(x²y″+3xy′+5y,x,2) → coef de y″ é 13 (Wolfram linha 12:
  13·Derivative[2][y] + 7x·Derivative[3][y] + x²·Derivative[4][y]), não 10 como a spec colada diz.
  Reprova manual independente confirma 13 (=2 do x²y″ + 6 do 3xy′ + 5 do 5y).
- Checklist #5 confirmado: D(x²·y″,x,2)=2y″+4xy‴+x²y⁗ (Wolfram linha 5).
- BUG-DAS-01 (characterização verde): potências degeneradas opacas na camada canônica pública:
  make_pow(x,0) NÃO dobra; simplify(pow(x,0))=pow(x,0); equivalent(x^0,1)=false;
  racional_equivalent(X,1)=TRUE (canal funciona). Parser DSL produz pow(x,1)/pow(x,0) não-dobrados.
- BUG-DAS-02 (characterização verde): diff output não dobra aritmética degenerada:
  D(x−x)=add(1,−1); D(sin,4)=mul(−1,mul(−1,sin)); D(cos,3)=mesma forma; eˣe^{−x} não colapsa.
  Canonicamente fecham por equivalent/simplify/expand (determinismo ok).
- Presença de domínio OK: D(x/x) preserva estrutura quociente; rational_equivalent prova ≡0 sob
  nonzero(x); domain_restrictions reporta !=(x,0); simplify fecha em 0 (sem domínio publicado).
- Lacunas capacidade: sem FnKind cot/sec/csc/coth/sech/csch/asinh/atanh/acosh (recusa no parser);
  DSL sem declaração function(x,y) (lib cobre via FunctionOf(y,x)); parse_exponent recusa expoente
  simbólico nu ('x^x' → usar 'x^(x)'); sem overload differentiate(expr,var,ordem,hyp) — iterar.
- Minha própria 1ª fórmula do oráculo de quociente estava errada ((p'−pq')/q² faltou fator q) —
  pega pelo complemento numérico; lei da casa validada na própria campanha.

## ENTREGUE (campanha fechada)
- tests/calculus_diff_adversarial_test.cpp (3 commits fatiados por família: 89ef835, dc3fb6f, ebeaf95+)
  289 verificações VERDES; registro append-only no symmath_math_calculus (ctest math_calculus).
- docs/tests/calculus.md: INDEX de decisões/achados (tabela).
- Gates: ctest raiz 26/26 ✓; ui/build-adapter 207/207 ✓ (nada exposto na borda F2/nested-d-fix).
- Push NÃO feito (não autorizado).
