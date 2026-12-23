# Progresso — diff-operation ('differentiate deveria ser uma OPERAÇÃO')

Diretriz do dono: promover diferenciação simbólica a operação de primeira classe, eliminando os
absences medidos quando expressões contêm átomos Derivative. Branch v2, base 0677aca (irmão
'nested-d-fix' já landeou o gate ui DECL-FIRST antes desta fatia; coordenação por agent_send).

## Estado das fases

### F1 [NÚCLEO] — FECHADO (commit deste grupo)
RED-first medido ANTES (tmp/diff_operation_probe.cpp → tmp/diff_operation_probe_base.txt):
- differentiate(der(y,1),x)=NULL; differentiate(x*der(y,1),x)=NULL; k*der também NULL; par misto NULL
  (confirma a evidência do dono, sonda não repetida à toa: baseline da MINHA sonda pinado em arquivo).
- Defaults pinados idênticos pós-fix: d/dx(y)=0; d/dx(x*y)=y; d/dx(k*x*y)=mul(k,y); átomos SEM hyp NULL.

Implementação:
1. **Hypothesis append-only**: `PredicateKind::FunctionOf` appended em valor 13 (0..12 estáveis
   bit-a-bit; DEC-35). Fábrica `function_of(f,var)` com escopo OBRIGATÓRIO validado (reject nomeado
   em nulo, padrão injective); consulta `has_function_of(f,var)` no matching das irmãs (token
   fn_identity OU igualdade estrutural no sujeito + igualdade estrutural na variável/lhs). Campo lhs
   existente reusado (padrão periodic/injective — zero mudança de struct Node/Assumption).
2. **diff_core trata NodeType::Derivative** (src/calculus/diff_detail.cpp, `diff_derivative_atom`):
   - Par explícito {{v,n},...}: bump SOMENTE da entrada casada com dx — estrutural, DISPENSA
     hypothesis (a variável viaja no próprio nó); sem par casando = ausente (independência não se prova).
   - Forma só-de-ordens: colapso canônico somando ordens ATRAVESSANDO níveis aninhados +1 na raiz
     (medição RED corrigiu bug: somar só o topo deu list(2) em D(D(y,{1}),{1}) onde a matemática dá
     list(3)). Somente sob FunctionOf(raiz,dx) declarado; sem ela ausência honesta.
   - Ordens não-inteiras/símbolo/fora-do-intervalo: recusa espelhando try_derivative_orders.
3. **Leibniz completo do gatilho do dono** cai DE GRAÇAs pela regra do produto existente + item 2:
   d/dx(x·D(y,x)) = D(y,1) + x·D(y,2) (fatores suaves derivados de verdade; k constante contribui
   zero via diff(k,x)=0 já sancionado). Sem código novo de Mul/Add — linearity vem da recursão.
4. **Declaration-first na lib**: Symbol case deriva y→D(y,{1}) SOMENTE sob FunctionOf(y,dx).
   SEM hypothesis byte-idêntico (goldens! espelha o que o gate ui 0677aca publicava).
5. **Ausência nomeada**: face aditiva `differentiate_with_reason(e,v,hyp,&reason)` + linha
   failure_matrix `{Calculus, InvalidArgument, "derivative_chain_undetermined"}`. ARBITRAÇÃO medida:
   NOT_SUPPORTED estava pinado como canal tipado zero-literais pela trava OAD-103
   (tests/core_failure_matrix_test.cpp) — trava INTACTA; InvalidArgument é a kind correta
   (entrada chegou sem dependência declarada = fora-do-domínio da operação). Irmão aprovou.
6. Pins formais: tests/calculus_diff_operation_test.cpp (familia calculus, 230 verificações totais
   da suíte, 0 falhas; simétrico-par characterizeado como ordem-de-contribuição, reorderamento
     NÃO existe em diff_sum — comportamento pré-existente pinado honestamente).

### F2 [PONTE SESSÃO→LIB] — LANDERADO pelo irmão 'nested-d-fix' (commit 8538616)
Divisão acordada por agent_send (ele owns ui/session+adapter):
- Canal SYM_OP_DECLARE_FN retrocompatível argc==2 (nome+variável; argv[1]=variável trimada por
  decl_function_var); remoção '!' inalterada; REDECLAIRAÇÃO atualiza o par nome/variável
  (bug capturado e corrigido do lado dele — lib não depende do registro, só da hypothesis explícita).
- Gates montam Assumptions EXPLÍPITO {function_of(sym,var)} por chamada via differentiate_with_reason
  (nunca estado global mudo dentro da lib; registry g_declared_functions continua como fonte de
  declarações da sessão até o commit combinado que remove formal_differentiation_extend redundante).
- Varredura conjunta FEITA antes do commit F1: ctest raiz 26/26 + ctest ui 205/205, ZERO drift.
- Pendência LEVADA AO DONO (decisão dele, ponto de ajuste no gate ui): MISMATCH-de-variável
  hoje publica '[exato] 0' (∂y/∂x=0 Verdadeiro sem hyp casando) vs recusa nomeada futura
  function_declared_for_other_variable. Zero impacto em src/ nas duas opções.

### F3 [CATÁLOGO] — verificado
'diff' JÁ está no catálogo confirmado de funções-expressão (kExprOps em ui/adapter/symmath_adapter.cpp:
linha "diff" primeiro elemento) e o guard test_universal_expr cobra cmd↔expressão — nada a adicionar
como órfão. Alias textual 'differentiate' (sinônimo de 'diff'): decisão registrada abaixo em
[ADIADOS]/seguimento — tocar parser/adapter fechado é território do irmão; ROM embed medida (abaixo).

## ROM medido (§10.1: MinSizeRel + EMBEDDED_FLAGS + PROFILE, builds isolados)
| TU (.text obj, embed) | ANTES (HEAD 0677aca) | DEPOIS (F1) | Δ |
|---|---:|---:|---:|
| src/core/assumptions.cpp.obj    | 11.600 B | 12.032 B | +432 B |
| src/calculus/diff_detail.cpp.obj | 7.264 B | 9.168 B | +1.904 B |
| src/calculus/differentiate.cpp.obj | 5.200 B | 6.112 B | +912 B |
| TOTAL da fatia | 24.064 B | 27.312 B | **+3.248 B (~3,2 KiB)** |

Movimento ≥ threshold da casa (≥0,5 KiB, precedente §9.3/ROM-04) ⇒ registrado em docs/size_ledger.md
(sub-seção append-only). Builds: tmp/build-diffop-rom-base / tmp/build-diffop-rom-post.

## Contagens
- ctest raiz: **26/26 verde** pós-F2-combinado (reconfirmado por mim em 8538616).
- ctest ui: **207/207 verde** pós-rewiring (drift único mapeado 191/199/200: Leibniz completa
  substitui construção parcial — confirmação cruzada: hypotheses produzem os MESMOS nós que
  formal_differentiation_extend construía nas formas puras).
- tools/check_internal_strings.sh: verde (rc=0).

## [ADIADOS] documentados (anti-bloqueio do dono)
1. Sobrecarga `differentiate(e, v, order_longlong, assumptions)` não existe hoje (apply_order usa
   Assumptions{}): ordem-múltipla sob hypothesis exige o adapter chamar apply_order via loop de
   differentiate(e,v,hyp) — Fechável depois sem flip de golden; fora do ESCOPO mínimo F1-F3.
2. Átomo só-de-ordens com RAIZ COMPOSTA (D(x*y,{1})): FunctionOf casa por raiz exata; raiz composta
   não é declarável hoje → ausência nomeada honesta. Seguimento de apresentação/modelagem.
3. Renderizador legível de Derivative no REPL: formato canônico 'derivative(y,list(n))' permanece;
   precedentes render_* characterized pelo irmão no lote 199 (dump MANTIDO lá com análise) — forma
   'pretty' seria trabalho de ui separado (não trivial: precisa tabela de formas n-ádicas).