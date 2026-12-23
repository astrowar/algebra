# SPRINT 0 — progresso anti-bloqueio (agente-LIB, onda P0)

## Baseline medido ANTES de editar (HEAD b6b11fe)
- ctest raiz: **27/27 verde** (build/). Guard tools/check_internal_strings.sh: rodar após edits.
- RED defecto #1 (probe C++ linkado em build/libsymmath.a, tmp/sprint0_probe_red_base.exe):
  `n_integrate(x,x,0,pi)` → trust=0 status=not-converged; controle `n_integrate(x,x,0,3)` → converged trust=1.
- RED defecto #2: `integrate_iterated(x*y,[{y,0,x},{x,0,1}])` → resolved=1 unverified=1 status=3 refusal=0(value=mul(1/4,pow(x,2))); controle ordem válida → 1/8 status=1(Closed).
- Adapter (binário ui/build-adapter/smu_adapter.exe, leitura apenas): as 5 recusas cruas DO AUDIT
  REPRODUZEM hoje (`tmp/sprint0_probe_ui.txt`): diff(x,x,x)/dsolve argc/solve não-linear/intg-ranges →
  "entrada invalida para esta operacao"; solve(x^2-4>0,x) → "operacao nao suportada pelo motor";
  n_integrate(...,pi) → `<not-supported>`. OBS: o CÓDIGO FONTE do adapter já contém alguns literais
  (ex. diff_order_not_positive_int) — o binário tem a string mas a sonda cai em outro caminho;
  fiação da porta é território ui (pendência p/ IBRM), meu entregável é lib+nível teste-unitário.

## Plano por item
1. n_integrate borda pi: digitizar bordas via transcendental_digits em constant_bounds
   (src/numeric/integrate.cpp) + alargar cota por |f(borda)|·erro-de-digitalização; manter caminho
   racional EXATO byte-a-byte. RED medido acima; GREEN = pin unitário novo.
2. integrate_iterated dependência invertida: enum APPEND-ONLY IntegrationRefusal::IteratedRangeDependencyInvalid
   + literal "iterated_range_dependency_invalid" (mesmo literal candidato do audit §6.4) em
   integration_refusal_name(); detecção de borda-referenciando-variável-já-consomida em
   integrate_iterated; valor publicado permanece, causa fica tipada (precedente FormalSubstitutionUnverified).
3. Cinco recusas cruas → literais no ponto centralizado (failure_matrix é o espelho normativo; regra
   de fidelidade proíbe linha aspiracional ⇒ só entra literal que EXISTE em código). Medir por caso o
   que a LIB devolve hoje; nomear onde há canal (Solver tipado/differentiate reason); portas puramente
   de adapter viram PENDÊNCIA registrada (território ui).

## Log
- [t0] baseline ctest+probes acima; sem edição ainda.
## Log final (fechamento)
- [t1] REDs medidos: probe base (tmp/sprint0_probe_base_out.txt) + adapter cru reproduzido.
- [t2] DEF-1 GREEN: sin/[0,pi]=1999999999999999/10^15±1/10^13? (raio 1/10^15); x/[0,pi]=π²/2.
  Causa-raiz extra medida: borda decimal 10^15 + bisseção => denominador estoura long long =>
  rep_exhausted/Budget antes de convergir; corrigido com integer_ratio_double (divisão exata por
  Integer beyond-ilha, fração binária 60 passos determinística). Commit 6357bab.
- [t3] DEF-2 GREEN: refusal=IterRangeInverted literal iter_range_inverted (19≤SYM_UI_MAX_QUAL;
  candidato audit 33 bytes truncaria). Publicação CU preservada byte-a-byte. Commit 6c1ca30.
- [t4] RECUSAS-CRUAS lib-side GREEN: SolveRefusal tipado (nonlinear_system_out_of_slice,
  relation_not_an_equation) em solve+solve_one; matrix producer text atualizado. Commit a4dd5c2.
- [t5] Suite tests/sprint0_reliability_test.cpp registrada (família calculus): 0 falhas;
  ctest raiz 27/27; guard strings OK; determinismo diff-vazio. Commit c5d7225. Push NÃO feito.

## PENDÊNCIAS pro sprint 1 (território ui/IBRM — portas do adapter)
1. diff(x,x,x): porta adapter ainda imprime CRUA 'entrada invalida' MESMO com o literal
   diff_order_not_positive_int presente no fonte (medido via smu_adapter.exe --script nesta HEAD);
   fiação do canal conv_refuse até a saída é trabalho ui. Lib já nomeia ordens não-inteiras
   ('derivative_chain_undetermined' via differentiate_with_reason — pin existente).
2. dsolve argc errado (ex. dsolve(y+y,y,z,w)): recusa crua na porta; sem sítio de recusa na lib
   (aridade fixa) — literal proposto pelo audit: dsolve_arg_count; wiring ui.
3. intg ranges-lista (intg(x*y,[x,0,1],[y,0,x])): MOTOR pronto e medido (ordem válida=>1/8);
   a recusa crua é da porta do adapter (gap b3/c12 E6-superfície = sprint 2 do roadmap). Quando
   fiado, publicar causa IterRangeInverted para ordem INVÁLIDA (canal novo desta missão).
4. Corpus REPL pins dos literais novos (iter_range_inverted / boundary-digitized /
   nonlinear_system_out_of_slice / relation_not_an_equation) — faixa de corpus é território ui.
5. n_integrate multicoleção na porta do adaptador (b4: fixa UM range) — fora deste lote.

##addendum (coordenação pós-commits)
- ABI: uiB mediu crash 0xC0000005 ao linkar lib nova com headers antigos (append-only no FIM de
  struct muda layout — ODR). Ele resolveu com `git merge v2` + rebuild no worktree (ctest ui
  221/221). uiA avisado a fazer o mesmo. Política daqui em frente: todo append de struct pública
  leva aviso prévia por agent_send aos agentes ui.
- Cross-check uiB na porta REPL: defect#1 visível FECHADO (`n_integrate(sin(x),x,0,pi)` converge
  [aproximado] <converged> + aviso boundary-digitized).
- Confirmado e já listado como pendência ui: literais SolveRefusal ainda não RELAYADOS ao
  qualifier da borda REPL (adapter territory; solve(sin(k)>0,k)/diff(x,x,x) seguem cruos lá).
