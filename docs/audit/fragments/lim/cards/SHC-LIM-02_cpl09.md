# SHC-LIM-02 — CPL-09 `squeeze_exp_principal` (src/calculus/limit_detail.cpp:618, ganho finite_limit:820)

**Hipótese:** regra POR-FORMA (Ex3.1.4-d) com pré-condições estreitas; vizinhança série+lider
cobriria mais. Mesma filosofia do SHC-LIM-01.

**Veredito: VALIDADO-PARCIAL.** Todas as publicações verificadas CORRETAS (mpmath dps=60,
selftest do verificador prova que ele sabe falhar). Vizinhança ampla em ausência honesta.

## Evidência (família B; out_base.jsonl)
Dispara hoje (OK verificado):
- B03 (e^{2x}−1)/x@0=2; B04 /(2x)=1/2; B12 e^{−3x} → −3; B08 e^{x/2} → 1/2; B13 FromBelow=2.
- **B05 (eˣ−1)/(−2x)@0 = −1/2 PUBLICADO** — denominador negativo aceito aqui (guarda
  `rational_scale_of` permite qualquer racional≠0), ao CONTRÁRIO da fronteira declarada ausente
  no CPL-08 (A04/A05 Unknown). Inconsistência de alcance entre regras irmãs (documentar ou unificar).

Ausente honesto (esperado numérico entre parênteses):
- B01 (e^{3x}−1)/(e^{x}−1)@0 (3) — denominador Add (e^x−1) fora do padrão Pow(·,−1) linear.
- B02 (e^{ax}−e^{bx})/x@0 (a−b) — dois átomos Exp (exclusão documentada).
- B06 (e^{3x}−1+x)/x@0 (4) — guarda de ordem (termo vivo +x) recusa; correto recusar, gap publicar.
- B11 (e^{sin x}−1)/x@0 (1) — inner não-monomial (gate contains_var à la DEC-11=A).
- B10 (e^{2x}−1)/x²@0 (DNE two-sided; +∞/−∞ laterais) — potência≠1 no denominador.
- B14 (eˣ−1−x)/x²@0 (1/2) — clássico Taylor-ordem-2; nenhuma rota responde.
- B07 eˣ/x@0 — ausência correta (DNE verdadeiro; s+S≠0 recusa publicar palpite ✓ sonority ok).
- B09 (e^{ax}−1)/x@0 = a paramétrico, conditions=0 — som (inclusive a=0 dá 0=a); registrado OK-com-nota.

**Ablação:** desligando só CPL-09, exatamente 7 casos (toda a família B que dispara) mudam
exists→unknown; patches: ablation_guards.patch. Rota racional geral não responde NENHHum caso B
(exp não parseia em split_rat) ⇒ CPL-09 é a única técnica exp-disponível hoje.

## Severidade
**S3** (lacuna de completude; nenhuma publicação errada). Nota S4 interna: assimetria
denominador-negativo CPL-08↔CPL-09 (decisão unificar é do mantenedor).

## Proposal-if-any
Rota derivacional genérica s·F(u)+S sobre w-linear com F diferenciável do PRÓPRIO motor
(differentiate já linkado p/ CPL-10) cobriria B01/B02/B06/B11/B14 e o espelho tan/log/sinh
da família A com UMA regra (limite = N'(t)/D'(t) quando 0/0). Maior ganho de completude por
linha de código do território auditado.