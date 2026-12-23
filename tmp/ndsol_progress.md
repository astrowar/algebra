# Progresso anti-bloqueio — missão NDSolve-parity (ndsol)

## Estado
- [x] Baseline ctest 26/26 verde (build/, MinGW Makefiles).
- [x] Probe medido: tmp/ndsol_probe.cpp → saída tmp/ndsol_probe_output.txt.
- [x] FASE A doc: docs/reference/gap_ode_ndsolve.md (matriz medida).
- [x] FASE B G1: implementado (b0b2ad4) — RED ea588ba -> GREEN, ctest 27/27.
- [x] FASE B G2: implementado (b0b2ad4) — origin MachineApproximation + error_witness<=1 medido.
- [x] Pins GT numéricos vs mpmath na suíte ndsolve_parity (21 verificações, 0 falhas).
- [x] Saídas finais: tmp/ndsol_final_output.txt (§5 do doc de lacunas).

## Decisões registradas
- Formato de saída: MANTER Interpolant/OdeSolution como tipo próprio de trajetória (F2 preservado);
  rótulos append-only em vez de tipo novo TrajectoryResult (bytes > zero comportamento; TAMANHO do dono).
- Prioridade de tolerância por canal: abs_tol explícito > 10^-goals.accuracy_digits > deriva dos
  dígitos (certified floor) — idem rel com precision_digits. Defaults inalterados ⇒ goldens byte-a-byte.
- ADIADOS (>L): G3 IC derivada (M+), G4 âncora interna (M–L), G13 StiffnessSwitching/BDF corpo
  (8–12 KiB EST, precisa ROAD-012 jacobiana), G15 WhenEvent (EDO-002b). Frontieras: WorkingPrecision
  ≠machine, PDE/delay/DAE.

## GT usado nos pins (mpmath 40 dps, calculado fora do produto)
- e^-2 = 0.135335283236612691893999494972...
- sin(1) = 0.84147098480789650665250232163...
- cos(1) = 0.540302305868139717400936607443...
- e^-1 = 0.367879441171442321595523770161...

## Log
- commits: (ver git log; português medido; push NÃO feito)