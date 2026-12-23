# Progresso — expansão do corpus REPL (missão do dono) — CONCLUÍDO

Baseline: ctest 131/131 verde. Final: **162/162 verde** (131 + 31 casos novos 119–149).
Push NÃO autorizado — apenas commits locais.

## Fases (todas DONE)
- [x] 0. baseline ctest verde (131/131)
- [x] 1. probes da superfície nova (medições interativas; probes em tmp/probe_*.txt)
- [x] 2. casos numv distributivo/composto aninhado ........ 119–124 (6)
- [x] 3. desigualdades varredura .......................... 125–129 (5)
- [x] 4. listas map/apply/at composição + recusas ......... 130–134 (5)
- [x] 5. intg simbólica + solve(intg==c) + FTC condicional  135–138 (4)
- [x] 6. ODE famílias (CauchyEuler novas; Logistic/Autonomous = holes nomeados) 139–142 (4)
- [x] 7. bordas/erros + sessão longa + quit_colon .......... 143–149 (7)
- [x] 8. determinismo runner 2x (corpus_runner.c roda TODO caso duas vezes e exige
      stdout normalizado byte-a-byte idêntico; corpus antigo inteiro re-auditado verde)
- [x] 9. GTs via regen_gt.sh (17 GTs medidos, 0 skipped; 139/140 regerados com y[x] após
      aviso dvnoarg) + INDEX.md justificado + bug report + commits fatiados

## Bugs pinados (characterization VERDE, decisão de correção fica com o dono)
- BUG-REPL-4 vocabulário de classes dsolve truncado (71 chars > MAX_QUAL 64; ',riccati' some) → corpus 45/141
- BUG-REPL-5 list() aninhado recusado ⇒ dumps list(...) não round-tripam (fdf8d19) → corpus 133
- BUG-REPL-6 bytes non-ASCII descartados em silêncio (π+1→1) → corpus 148
- BUG-REPL-7 linha >512B: descartes repetidos por chunk + sem ressync (mata sessão) → corpus 145
Detalhe + fixes sugeridos: tmp/repl_bug_report.md (seção lote 119–149).

## Coordenação
- Nenhum comando novo do irmão sprint2 foi usado (superfície existente apenas).
- Parser/session NÃO tocados (bugs só documentados; fixes são decisão do dono).
## Pós-missão — coordenação ativa com calc-cot-sech ('agent', lib src/calculus/integrate.cpp)
- PENDENTE (espera irmão): D1 dele (classify_primitive_failure → NoVerifiedPrimitive genérico)
  vai adicionar '<no_verified_primitive>' à recusa do corpus 11 (intg(exp(x^2),x)). Combinado:
  eu regravo expect 11 + INDEX após commit lib dele landear; varredura confirmou que só o 11 é
  intg-indefinida sem literal (137/47/84 têm outros canais; numv/solve são subsistemas outros).
- PENDENTE (espera spec): aliases definicionais coth/sech/csch — ele manda spec, eu aplico a
  fatia ui (parser.c catalog_fns + adapter convert_fn padrão [LN-ALIAS]) + casos corpus ≥150
  com GT Wolfram + INDEX. Merge: lib dele primeiro, ui depois.

## Mapa de numeração do corpus (atualizado — coordenação multi-agente)
- 001–149: histórico + meu lote de expansão (fechado).
- 150–154: sprint1 PLOT-FACE (commit 295a4d2; coexistem arquivos nested-D duplicados
  150–154_dsolve_* de nested-d-fix — stems distintos, ctest não colide).
- 155–159: nested-d-fix (D aninhado: 155_dsolve_nested_forcado … 159_containers_formais) —
  claim confirmado por mim; progresso dele em tmp/nested_d_progress.md.
- ≥160: RESERVADO para minha fatia aliases coth/sech/csch (+ intg cot/log-sin com GT Wolfram),
  aguardando spec de calc-cot-sech ('agent').

## Fatia HYP-ALIAS (160–163) — CONCLUÍDA
- lib do irmão 6b3b786 consumida; expect 11 regravado (<no_verified_primitive>).
- ui commitada: 2ae2d85 (parser catalog coth/sech/csch + convert_fn definicional + help + pins
  de propósito: test_session '50 funcs', test_regressions_c45 qualifier D1).
- corpus commitado: 107047c (160 eval round-trip, 161 intg(coth)=log(sinh(x)) fechado,
  162 intg(sech/csch) recusa characterization com gap GT medido, 163 par 1/tan vs 1.0/(tan)).
- ctest ui verde 177/177. Irmãos notificados ('agent'=calc-cot-sech, sprint2 faixa 164–179).
- Mapa numeração atual: até 163 Ocupado; ≥164 sprint2.

## Compromisso futuro registrado (calc-cot-sech, fechamento desta coordenação)
- Quando a lei eˣ·e⁻ˣ=1 aterrissar em poly_canon (próxima missão dele, plano
  tmp/cot_sech_progress.md): REVERSÃO JUNTA no mesmo commit-grupo — pins [DONO/c-ADIADO] dele
  + corpus 162_intg_sech_csch_recusa (recusa vira fechamento com justificativa nova no INDEX,
  expect regravado --record; GTs já medidos no .gt.txt do caso: 2·ArcTan[Tanh[x/2]] e
  Log[Tanh[x/2]] confères como alvo do fechamento).
- Estado final da minha parte: ctest ui 177/177 verde; commits 2ae2d85 + 107047c na v2 local;
  nenhum pendente aberto com irmão algum.

## Encerramento de coordenação (nested-d-fix landerado)
- Fix nested-D no ar; corpus 155–159 íntegro em HEAD (verificado via git ls-tree + ctest local).
- ctest ui 177/177 verde pós-todos os lands. Nenhum expect pré-existente alterado por terceiros
  nesta janela além dos documentados (11 comigo; pins de catálogo/D1 de propósito no 2ae2d85).
- Pendentes ABERTOS: nenhum. Próxima intervenção agendada: reversão conjunta do corpus 162
  quando a lei eˣ·e⁻ˣ=1 aterrissar (compromisso registrado acima).

## Mapa de numeração — atualização (novo lote nested-d-fix)
- 180–185: nested-d-fix (coeficiente sob D + variantes <direct>/base não-linear; characterization
  + fix claiming) — faixa confirmada por mim, sem conflito.
- ≥164 sprint2 (inalterado); meu fatiamento termina em 163.
- 186–187: nested-d-fix (borda de aridade/ordem do D com literais apêndice novos) — confirmado por mim.

## Land do lote 180–185 (nested-d-fix) — verificado por mim
- Commits 0b4c515 (pins RED characterization) + b3fa6a5 (fix adapter: deq_monomial atravessa Mul
  sob Derivative; <direct> moniza divisão exata por líder racional≠0; recusas nomeadas para líder
  simbólico e produto-regra; D(sin(y))/D(y*y) agora recusam em vez de 'C1' mudo).
- ctest ui aqui: **183/183 verde** pós-land (medido por mim, casa por casa com o fecho dele).
- Drift zero na minha faixa confirmada (status limpo em repl_corpus). Pendentes abertos: nenhum.

## Mapa de numeração — atualização 2
- 186–187: nested-d-fix (borda de aridade/ordem do D — literais apêndice novos
  derivative_missing_variable/derivative_arity/derivative_order_invalid) — confirmado por mim;
  nenhum expect antigo usa D sem argumentos (verificado: só 158 é dele), risco zero de colisão.

## Land do lote 186–187 (nested-d-fix) — verificado por mim
- e7fbf99 (RED characterization) + afafc87 (fix: literais apêndice derivative_* nas bordas de D
  em convert_fn + transporte de qualifier na porta dsolve). 'D y'/D-solo seguem SÍMBOLO pela regra
  conservadora do catálogo (parser.c intocado; conferência de coerência minha: OK).
- ctest ui aqui: **185/185 verde** pós-land (medido por mim). Status limpo em repl_corpus.
- Dívidas irmãs mapeadas pelo irmão: nenhuma outra forma malformada usa canal cru
  (tmp/nested_d_sibling_debts.txt). Pendentes abertos: nenhum.

## Mapa de numeração — atualização 3
- 188–190: nested-d-fix (pré-expansão do dono: gatilho coef-symbolico sob D + variantes + par
  convergente/não-equivalente) — confirmado por mim; ≥191 livre.
- REGISTRO MATEMÁTICO (nota do dono via nested-d-fix): equivalência x·y'' ≡ D(D(y,x)*x,x)
  REFUTADA — (x·y')' = x·y'' + y' (regra do produto). O par convergente pinado no corpus 190 é o
  correto; o contraste não-equivalente x*D(y,x,2)+1 fica como borda negativa pinada.

## Land do lote 188–190 + superseded 182/184 (nested-d-fix) — verificado por mim
- e740e69 (RED) → 204b91c (fix); sprint2 também landeou (cfe4ce5 lib + 03b9927 ui faces REPL
  analyze_rational/recurrence + d4c7e4d corpus 164–172) nesta mesma janela.
- deq_publish: definição ÚNICA no arquivo (linha 1583) — sobreposição de merge verificada única.
- ctest ui aqui: **197/197 verde** pós-todos os lands (medido por mim). Status limpo em repl_corpus.
- Bônus pinado por ele: D(x^2*D(y,x),x)==0 fecha Cauchy-Euler raízes 0/−2.

## Mapa de numeração — atualização 4
- 191–195: nested-d-fix (DECLARAÇÃO-FIRST y=function(x): declaração + reconhecimento de aplicação
  y(x) + recusa nomeada sem declaração; vai tocar parser.c/session.c — território verificado LIVRE
  por mim via agent_status: sprint2 idle, sem edição minha em andamento). Confirmado por mim.
- ≥196 livre. Pendentes do meu lado: nenhum; aguardando ping de land dele para ctest+registro.

## Land DECLARAÇÃO-FIRST + separador ';' (nested-d-fix) — verificado por mim
- c16a319 (191–196: canal global 'nome = function(var)', escopo-local dsolve(eq,dep,var),
  blindagem <function_status_undeclared>) + 91f95cd/8bfa1aa (separador ';' unificado stdin↔-c,
  pin 197 characterization).
- Expect alterados por ele: 158/159/187 (inversões com arbitrações novas do dono no INDEX —
  supersederam characterizações anteriores; fora da minha faixa ≤163 confirmada limpa).
- ctest ui aqui: **197/197 verde** pós-8bfa1aa (medido por mim). Status limpo em repl_corpus.
- Nota registrada para faturas futuras: linhas multi-segundo (';') executam por segmento — ':hist'
  grava uma entrada por segmento (determinístico, documentado no INDEX dele). ≥198 livre.

## Mapa de numeração — atualização 5
- 198–199: nested-d-fix (SYM_OP_DECLARE_FN append-only em ui/include/sym/engine.h + gates D/diff
  expondo nó formal sob declaração; vai tocar header compartilhado e ui/tests). Confirmado por mim:
  zero edição pendente minha em engine.h/harness; sprint2 sem trabalho ativo na árvore.
- ≥200 livre. Pendentes do meu lado: nenhum; aguardando ping de land (ctest+registro padrão).

## Land 68de7cf (nested-d-fix, lote 198) — verificado por mim
- SYM_OP_DECLARE_FN append-only em engine.h (insert antes do marcafim; valores bit-a-bit estáveis);
  D sob declaração expõe nó FORMAL derivative(y,list(1)) — arbitragem consistente do dono com o
  BUG-B anterior. test_engine ganhou accept-no-op documentado.
- Expect alterados: 198 (characterization→flip) + 194 DRIFT-justificado (D(y(x),x) sob declaração
  ativa); faixas ≤163/164–179 intactas (status limpo conferido).
- ctest ui aqui: **205/205 verde** pós-68de7cf (medido por mim). Guard strings OK reportado por ele.
- 199 DEVOLTO ao mapa pelo nested-d-fix ⇒ próximos livres ≥199. Pendentes do meu lado: nenhum.

## Land 0677aca (nested-d-fix, lote 199) — verificado por mim
- Cadeia D sob declaração monta nó FORMAL nos três gates (formal_differentiation_extend).
- Expect alterados: 199 novo (characterization→invertido) + 191 DRIFT-justificado
  (diff(y(x)*x,x) → 'x * derivative(y,list(1))' — monômio sobre declarado é estrutura; arbitragem
  do dono no INDEX). Faixas ≤163/164–179 intactas (status limpo conferido).
- ctest ui aqui: **205/205 verde** pós-0677aca (medido por mim).
- NOTA FUTURA REGISTRADA: apresentação do dump derivative(...) foi analisada e MANTIDA com razão
  escrita no INDEX (nó não guarda variável independente; alternativas perdem info ou quebram
  round-trip). Pré-requisito para qualquer pretty-print de Derivative numa fatia minha futura: o nó
  carregar a variável (missão motor pendente já proposta ao dono junto da regra do produto formal).
- Próximos livres ≥200. Pendentes do meu lado: nenhum.

## Land 8538616 (nested-d-fix, lote F2) — verificado por mim — ENCERRAMENTO
- Rewiring differentiate via lib com FunctionOf explícito (integração com diff-operation F1 ac554bb);
  Leibniz completa da lib substitui construção parcial do adapter (D(sin(y)*x,x) sai cadeia
  completa; diff(y*x,x) sai y+x·y'). cmake reconfigure necessário (GLOB dos pins 199/200).
- ctest ui aqui: **207/207 verde** pós-reconfigure (medido por mim). Faixas ≤163/164–179 intactas.
- Próximos livres ≥201. Superfície futura documentada por ele no INDEX seção F2
  (mismatch/rebind/publicação-de-0) anotada para eventual fatia minha.
-COORDENAÇÃO COM NESTED-D-FIX ENCERRADA pelo próprio irmão: cinco+ lotes landerados e verificados
  verdes sem drift na janela. Meu lado: sem pendentes; missão original de expansão concluída desde
  o lote 119–149 (+ HYP-ALIAS 160–163); push não autorizado em nenhum momento.
