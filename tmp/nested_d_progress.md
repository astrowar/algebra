# nested-D — progresso anti-bloqueio (BUG DONO: dsolve com D aninhado)

## Caso do dono (reproduzido, rev 7623bb8)
- `dsolve(D(D(y,x),x) + 1 ==0 ,y)` → `[exato] <direct> -x + C1` (ERRADO — família de 1ª ordem)
- `dsolve(D(y,x,2) + 1 ==0 ,y)` → `[exato] <direct> -1/2 * x^2 + C1 + C2 * x` (CERTO, 2 constantes)

## Causa-raiz MEDIDA (qual das duas hipóteses do relato?)
**A árvore chega CERTA ao motor; a classificação é que perde um nível.**
Sonda REPL (antes do fix):
- `expand(D(D(y,x),x))` → `[exato] derivative(derivative(y,list(1)),list(1))` — nó de derivação
  ANINHADO correto sai do tradutor (convert_fn em symmath_adapter.cpp:728 faz
  derivative_term(func,{order}) recursivamente; library nodes.cpp:69 constrói Derivative aninhado
  sem achatamento).
- `expand(D(D(D(y,x),x),x))` → tripla-aninhada idem (3 níveis). NÃO existe achatamento indevido
  em lugar nenhum: o histórico de achatamento (~linha 1541, deq_collect_factors) toca SÓ fatores
  Mul, não Derivative.
- A falha está em `deq_derivative_order` (symmath_adapter.cpp ~1522): ele exige `is_derivative(term)`
  e lê APENAS `args[1]` (lista de ordens do nó EXTERNO). Para `derivative(derivative(y,{1}),{1})`
  lê order=1 e ignora que a cabeça ALSO é uma derivação da mesma dependente. Classifica y''+1=0
  como y'+1=0 → `<direct>` integra −1 uma vez → `-x + C1`. Prova de que a rota <direct> NÃO pulou
  verificação: ela integrou exatamente a equação que a classificação ERROU monta.

Arquitetura agravante (não é bug, é limite do formato): o nó Derivative da lib guarda só a FUNÇÃO
e a LISTA DE ORDENS — a variável independente não vive no nó. Por isso chains aninhadas são a única
representação possível de ordem>1 em forma-nested, e D(y,x,2) (canonical) já cai em um único nó
com order=2. O classificador precisa ACUMULAR a cadeia.

## Matriz operação × profundidade (ANTES do fix)
| operação | D(y,x,1) | D(y,x,2) canon | D(D(y,x),x) aninhado | D(D(D(y,x),x),x) tripla |
|---|---|---|---|---|
| dsolve +1==0 | — | OK (-1/2*x²+C1+C2·x) | **BUGRA -x + C1** | (não medido — mesmo defeito) |
| dsolve ==0 | — | OK (C1+C2·x) | **BUGRA C1** | **BUGRA C1** (canon: C1+C2·x+C3·x²) |
| dsolve constcoef 2·()+3y | — | OK | **BUGRA exp(-3/2 x)·C1** | — |
| dsolve misto 2·aninhado+canon | — | OK | **BUGRA (soma confunde ordens)** | — |
| diff(f'',x) | ausente (igual nas formas) | ausente | ausente | ausente — SEM diferença nested×canon |
| intg(f'',x) | recusado nomeado <no_verified_primitive> (ambas formas) | idem | idem | idem |
| series/lim sobre f'' | recusa/ausente honesta (ambas formas) | idem | idem | idem |
| substitute/expand/simplify/eval | estrutura propagada | idem | OK nested correto | OK |
Conclusão da varredura: SÓ dsolve consome D-aninhado para CLASSIFICAR; demais rotas tratam o nó
Derivative uniformemente (nested ≡ canon em comportamento) — nenhuma rota extra afetada.
Nota lateral (NÃO deste bug): `D(D(y,x))` unário é recusado por aridade {2,3} — sintaxe correta
de tripla é `D(D(D(y,x),x),x)` (binária em cada nível); registrado, fora do escopo do fix.

## Plano
1. RED-first: pins 100–104 caracterizando o comportamento ATUAL (expect = bug capturado, INDEX marca BUG);
2. fix em `deq_derivative_order`: acumular ordens pela cadeia (produto dos níveis), overflow-checked;
3. inverter expects dos pins dsolve + justificativa INDEX;
4. suíte ui completa verde; GT Wolfram quando oráculo responder.

## Estado — FECHADO
- [x] matriz antes medida (tmp/nested_d_matrix_before.txt, ..._before2.txt, ..._before_Dstandalone.txt)
- [x] pins caracterização commitados (9a05289) — expects gravados com binário PRÉ-fix
- [x] fix (ui/adapter/symmath_adapter.cpp): soma de ordens na cadeia + D calcula na rota avaliada
      (conteúdo landed via 2ae2d85 do irmão durante janela de index.lock; verificados byte-a-byte
      em HEAD: hunks D-AVULSO/DSOLVE-D-ANINHADO presentes, sem mistura indevida)
- [x] expects invertidos + GT Wolfram medido IDÊNTICO nos 4 casos (155–158); 159 fronteira formal
- [x] INDEX.md justificação por caso (bloco 'Lote nested-D 155–159')
- [x] guard tools/check_internal_strings.sh OK
- [x] ctest ui build-adapter: 177/177 verdes (minha fatia 6/6: 155–159 + test_universal_expr)
- MATRIZ DEPOIS em tmp/nested_d_matrix_after2.txt (nested ≡ canonical em TODAS as rotas dsolve;
      linha avulsa D calcula: cos(x)/-sin(x)/2x/exp(x)/-sin(x)/0 — GT idêntico)

## Notas residuais (registradas, fora deste escopo)
- Operador identicamente nulo 'dsolve(D(D(y,x),x)-D(y,x,2)==0,y)' recusa <invalid-argument>
  nomeado do motor (ausência honesta; pré-existente a esta camada de classificação — termo a termo
  não há coeficiente zero detectável pela poda FOLD-ZERO pois a cancelação é ENTRE termos, não dentro).
- 'D(D(y,x))' unário segue recusa de aridade {2,3} (sintaxe correta de tripla é binária por nível).

## Lote 2 — coeficiente sob D (180–185, dono)
Medido antes: D(1.1*D(y,x),x)+1==0 → '-x + C1'; bônus: rota <direct> descartava líder
(racional ≠1 e simbólico k sem nonzero(k)); D(sin(y),x)==0 / D(y*y,x)==0 publicavam 'C1'.
Fix: deq_monomial estrutural (ordens somadas atravessando Mul sob Derivative; modo estrito
recusa fator x-dependente — product-rule; coeficiente transportado nos dois consumidores);
direct moniza divisão exata por racional ≠0, sai da direct para líder simbólico.
GT Wolfram idêntico em 180/181/185; gap declarado em 182 (líder simbólico paramétrico =
capacidade src/solver [ADIADO]). Suite ui 183/183 verde; guard OK.
Matrizes: tmp/nested_d_matrix_before_coef.txt / ..._after_coef.txt / ..._after_coef2.txt.


## Lote 3 — recusas nomeadas de D unário/borda (186–187, dono)
Medido antes: D(f) unário e bordas de ordem/aridade caiam no canal GENÉRICO cru (convert_fn
retornava false sem conv_refuse). Fix: literais apêndice derivative_missing_variable /
derivative_arity / derivative_order_invalid + transporte do qualifier na porta dsolve
(deq_parse_relation/deq_equation_route). Dívidas irmãs mapeadas: nenhuma outra forma malformada
usa o canal cru (parser já nomeia) — tmp/nested_d_sibling_debts.txt. Suite ui 185/185 verde.
Matriz: tmp/nested_d_matrix_before_unary.txt / ..._after_unary.txt.


## Lote 4 — pré-expansão sob D (188–190; supersede 182/184, dono)
Medidas-chave: diff(k,x)=0 natural (presunção legítima, SEM declaration); motor já integra símbolo
livre (y''=-1/k fecha <direct>); Leibniz generalizado bottom-up com distribuição ADD resolve tripla;
convergência par/nested↔à-mão pinada; hipótese de equivalência do dono REFUTADA ((xy')'=xy''+y').
Bônus: D(x^2*D(y,x),x)==0 → Cauchy-Euler raízes 0/-2 (matematicamente real). GAP registrado:
ordem≥2 coef-variável-forçante continua sem solver (recusa por cobertura — decisão do dono aceita).
Suite ui pós-inversões: ver relatório. Incidente menor: linha duplicada deq_publish causada por
edição minha em voo — reparada (sprint2 destravou build intermediário).


## Lote 5 — DECLARAÇÃO-FIRST (191–196) + blindagem zero
- Canal global 'nome = function(var)' (kind no binding; expansão normaliza y(x)→y; dica acionável
  sem declaração com preservação de sugestões sine/cox via levenshtein).
- Escopo-local dsolve(eq,dep,var) na ordem LEGADA (=Wolfram): aplicações normalize ANTES do parse;
  dep==var recusado (<dependent_is_variable> — antes publicava 'C1 - y'); mismatch nomeado.
- Blindagem: symbol puro derivado na rota avaliada ⇒ <function_status_undeclared> nos dois
  caminhos; zeros legítimos ok; mundo formal regressão-pinado (196).
- Limites documentados: corpo '=expr' fora (ambiguidade '='); produto com símbolo livre segue
  convenção CAS (evidência no INDEX); ruído exp(-0)* em termos duplicados constcoef é pré-existente
  (medido em forma canonical pura — fora deste lote, candidato a missão própria FOLD-ZERO vizinha).
Suite 197/197 + test_session 158/158 verdes.


## Lote 6 — separador ';' unificado (197)
Wrapper de split top-level em sm_session_run_line (reusa semântica de sm_split_instructions já usada
por -c); profundidade ()/[]/{} + aspas; coluna mapeada via g_seg_col_base no funil emit_err;
continua após erro; quit corta; caminho sem ';' byte-idêntico (fast path). -c inalterado; equivalência
verificada. Suite 197/197 verde pós-flip; characterização commitada antes (RED padrão).


## Lote 7 — D sob declaração expõe nó FORMAL (198)
Canal append-only SYM_OP_DECLARE_FN (session→adapter); registro fixo de declarados consultado
pelos três gates (D computado/forma-diff/CMD diff); declarado ⇒ derivative_term formal; livre ⇒
recusa blindada intacta; rebind/clear varrem (pin sem entrada fantasma). test_engine accept-no-op.
Suite 205/205; drift único justificado (194). 199 devolvido ao mapa.


## Lote 8 — cadeia-declarada: D(D(y,x),x) monta nó formal (199)
formal_differentiation_extend nos três gates (Symbol/Derivative/Mul/Add-linearity); peel com lista
unitária; deq_collect_factors reusado (sanção do dono). Conservadores: sin(y)*x segue CAS; produto
à mão vedado (missão motor pendente). Apresentação: dump canônico mantido COM RAZÃO registrada
(nó sem variável — alternatives perdem info ou quebram round-trip). Drift 191 justificado (monômio
sobre declarado = estrutura). Suite 205/205.


## Lote 9 — F2 rewiring (integration diff-operation F1 ac554bb)
Canal argc==2 (nome+variável); gates montam Assumptions {function_of} explícito; lib é autoridade
para declarações-com-variável (mismatch não mais mascarado); extend fallback só p/ registros
antigos sem variável; redeclaração atualiza par (bug capturado). Drift único: 191/199/200 flipados
com justificativa (Leibniz completa). Observação pendente do dono: mismatch-de-variable publica 0
(parcial verdadeira) vs recusa nomeada — opção registrada no INDEX. Lição GLOB: cmake .. antes do
ctest sempre (pins 199/200 fugiram da contagem até reconfigurar). Contagens: ui 207/207, raiz 26/26.
