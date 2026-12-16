# Domínio core — Guia de Testes

Este guia documenta a família **`core`** da suíte de testes do SymMath: nove arquivos de teste que
protegem o contrato fundamental da biblioteca — a construção e representação da AST, a torre numérica
exata (`Integer` ⊂ `Rational` ⊂ complexo ⊂ aproximado opt-in), o formatador canônico (único lugar onde
texto existe, nunca na semântica), as hipóteses/atributos/função de complexidade como valores imutáveis,
o identificador sem heap com gerador alfa, o canal único de orçamento de pilha (D4) e a equivalência
algébrica por canonização real — tudo sob os dois contratos que guiam o código: **puramente funcional**
(sem estado global, ausência representada por `Expression` nula) e **sem strings na semântica**
(igualdade é estrutural). As regras de nomenclatura/metodologia (R1–R6, M1–M5) vêm de
`tests/CONVENTIONS.md`; este documento traduz cada grupo em motivação matemática e casos com esperado.

Todos estes arquivos compilam no binário **`symmath_contract_core`** e rodam sob o alvo ctest
**`contract_core`** (`ctest -R contract_core`), filtrando pela família `"core"`.

## Suítes registradas

| Nome `SYM_MATH_REGISTER` | Família | Arquivo | Alvo ctest |
|---|---|---|---|
| `core_context` | core | `tests/core_context_test.cpp` | `contract_core` |
| `core_expression` | core | `tests/core_expression_test.cpp` | `contract_core` |
| `core_format` | core | `tests/core_format_test.cpp` | `contract_core` |
| `core_cases_c30` | core | `tests/core_foundation_c30_test.cpp` | `contract_core` |
| `core_integrity` | core | `tests/core_integrity_test.cpp` | `contract_core` |
| `core_numbers` | core | `tests/core_numbers_test.cpp` | `contract_core` |
| `core_stack_budget` | core | `tests/core_stack_budget_test.cpp` | `contract_core` |
| `core_symbols` | core | `tests/core_symbols_test.cpp` | `contract_core` |
| `output_serialization_c36` | core | `tests/output_serialization_c36_test.cpp` | `contract_core` |

Convenções de leitura deste guia: `EXPECT_REJECT` = recusa nomeada afirmada (A2: cobre os dois modos
de compilação, host com exceções e embarcado `SYMMATH_NO_EXCEPTIONS`). "Ausência honesta" = o teste
afirma que o sistema NÃO produz valor (nulo, `nullopt`, `false`, status explícito) — isso é
comportamento legítimo, nunca gap silencioso (M3). Valores esperados literais são extraídos do código.

---

## tests/core_context_test.cpp

**Propósito:** valida hipóteses (`Assumptions`), predicados de propriedade de função (lote DEC-33/O1),
atributos de símbolo e função de complexidade. Tudo é valor imutável: `with()` devolve cópia, jamais
muta o original. Inclui o corpus diferencial de bijeção nome↔kind do card SHC-024/GAP-N.

### Grupo `dec33_o1_enum_append_only`
Por quê: garante que a extensão da enumeração `PredicateKind` foi APPEND-ONLY (DEC-33 Q1) — valores
antigos mantêm números exatos (dump PRE medido: Real=0..Periodic=9), novos kinds entram no fim. Isso
preserva golden/saídas binárias e precedentes de renumeração segura.

| Entrada | Esperado | Por quê |
|---|---|---|
| `(int)` dos kinds antigos | Real=0, Integer=1, Positive=2, Nonzero=3, Greater=4, Less=5, Equal=6, Even=7, Odd=8, Periodic=9 | discriminante contra reordenação/renumeração silenciosa |
| Injective/Increasing/Decreasing | 10 / 11 / 12 | novos kinds só no fim da enumeração |
| `predicate_kind_name(...)` | `"injective"`, `"increasing"`, `"decreasing"`, `"periodic"` | nomes seguem convenção dos existentes |

### Grupo `dec33_o1_escopo_recusa_nomeada`
Por quê: predicados de propriedade de função não admitem claim GLOBAL (S1: sin não é injetora em R,
exp não é injetora em C) — o escopo é OBRIGATÓRIO e sua ausência vira recusa nomeada via
`EXPECT_REJECT`, nunca valor silencioso.

| Entrada | Esperado | Por quê |
|---|---|---|
| `injective(f, Expression())` | RECUSADA | domínio implícito-nulo = claim global proibido |
| `injective(Expression(), X())` | RECUSADA | sujeito nulo barrado na fábrica |
| `increasing_on(f, Expression(), N(1))` e `decreasing_on(f, Expression(), N(1))` | RECUSADAS | lhs (limite inferior) não-nulo exigido |
| `increasing_on(f, N(0), Expression())` e `decreasing_on(f, N(0), Expression())` | RECUSADAS | rhs (limite superior) não-nulo exigido |
| `increasing_on(Expression(), N(0), N(1))` / `decreasing_on(...)` | RECUSADAS | sujeito nulo barrado |

### Grupo `dec33_o1_consultas_puras`
Por quê: afirmação-only — o lote tem ZERO consumidores; declara/consulta/imutabilidade, sem inferência
("não há inferência neste estágio"). Casos-chave:

| Entrada | Esperado | Por quê |
|---|---|---|
| `has_injective(custom_function(F,{x}))` sobre `assumptions({injective(f,x)})` | true | casa entre forma aplicada e abstrata (padrão `has_even`) |
| consultas ausentes (`X()`, f sem increasing declarado) | false | consulta pura responde false, não lixo |
| `base.with(increasing_on(f,0,x))` | ativa só no NOVO valor | imutabilidade: original intacto |
| `base && assumptions({decreasing_on(...)})` | ambas as consultas true | conjunção compõe coleções sem inference extra |
| par contraditório `increasing+decreasing` no mesmo intervalo | dupla declarada e INERTE | limite residual documentado: sem consumidor, nada colapsa nem recalcula |
| `assumptions({injective(sin(x), x)}).has_injective(sin(x))` | true | função nativa COM escopo entra como axioma do usuário |

### Grupo `dec33_o1_nomes_impressos`
Por quê: goldens calculados à mão (M1) pinam a forma impressa dos novos predicados nos campos
existentes (escopo em `lhs`):

| Entrada | Dump esperado |
|---|---|
| `injective(f, x)` | `injective(F(),x)` |
| `increasing_on(f, 0, x)` | `increasing(F(),0,x)` |
| `decreasing_on(f, 1, x)` | `decreasing(F(),1,x)` |
| `injective(f, add(x,1))` | `injective(F(),add(x,1))` |

### Scenarios sem group explícito (cenários do runner)
- `assumptions_consulta` — contexto consultável por predicado específico; predicado ausente responde
  false; `predicate_kind_name(Positive)=="positive"`.
- `assumptions_imutaveis` — `with()` devolve novo valor (original intacto); `operator&&`/`conjunction`
  produzem conjunção por valor (sizes 1→2).
- `assumptions_derivacao` — COR-07: única inferência sound é `greater(x,c)` com c racional ≥ 0 provando
  `positive(x)` (incluindo `greater(x,3/2)`); adversariais: `greater(x,-1)` e cota simbólica não provam
  positivity; igualdade parametrizada consultável sem afetar positivity.
- `power_expand_inferencia` — golden COR-07: sob `greater(x,0)&&positive(y)`,
  `power_expand((x·y)^½) = √x·√y`; com `greater(x,-1)` fica fiel à entrada (adversarial).
- `politicas` — `condition_policy_name(RejectConditional)=="reject-conditional"` (diagnóstico estável).
- `atributos_simbolo` — atributos declarados reconhecidos; ausente=false; `without()` devolve valor novo.
- `complexidade` — custo cresce com a árvore; hoje `node_count_cost` ≡ `leaf_count_cost` (declarado);
  `with_penalty` compõe de forma injetável; avaliação determinística (contrato funcional C1).

### Grupo `shc024_bijecao_nome_kind`
Por quê: card SHC-024/GAP-N — para CADA nome emitido por `catalog_fn_names()`, provar (a) kind único,
(b) reparse por `fn_kind_of`, (c) roundtrip pela forma impressa. Sem este corpus, a API reproduz a
mascaragem que originou o card (and/or/not eram emitidos pelo format e inertes nos dois sentidos).

| Entrada | Esperado | Por quê |
|---|---|---|
| cada nome do catálogo emitido | casa com exatamente UM `FnKind` e `fn_kind_of(name)` devolve esse kind | oráculo independente: `fn_kind_name` é o mesmo switch que imprime |
| corpus amostral (24 entradas) | cardinalidade == nomes emitidos | cobertura total dinâmica — enumeração nova força atualizar o corpus (portão anti-mascaragem) |
| `fn_kind_of("sec"/"cot"/"NaoExiste"/"")` | `FnKind::None` | fora do catálogo segue recusado (sec é açúcar DEC-06=B, não nome) |

### Grupo `shc024_roundtrip_format_impresso`
Por quê: para cada entrada do corpus, o cabeçalho IMPRESSO por `format()` (prefixo até `(`) é reparseado
por `fn_kind_of` e `make_fn` recompõe a expressão original estruturalmente (`expr_equal`). Garante que
emissor e leitor da borda pública são consistentes byte a byte nos 24 nomes medidos.

### Grupo `shc024_card_case_and_or_not`
Por quê: os três casos literais do card (cases_cycle_004.tsv c4_g1_*): `and`/`or`/`not` leem de volta
pelo MESMO formato que os emite (`format(and(==(x,1),not(<(x,0))))`), e `custom_function(Identifier{"and"},…)`
continua barrado — agora por dono NATIVO legível (EvAnd), fechando a zona morta.

---

## tests/core_expression_test.cpp

**Propósito:** constrói a AST, valida operadores, nós especiais, pureza construtiva e o teto defensivo
de profundidade. Valida o CONTRATO do módulo (forma e imutabilidade), não matemática futura. Inclui os
achados críticos F1/F1b da missão de inter-módulos (payloads discriminantes na igualdade) e o lote
CORE-DEPTH-ABORT.

### Cenários básicos (sem group)
- `builders_e_operadores` — `check_dump(add({x,1}), "add(x,1)")`; `make_add==add`, `make_mul==mul`;
  `pow(x,3)` → `pow(x,3)`; `(x+1)*(x−1)` produz `Mul` direto; `1/x` é produto por potência negativa.
- `nos_estruturais` — `type()`, `args()`, `count_nodes(pow(add(x,1),3))==5`, `expression_head`,
  `rebuild` reconstrói o mesmo nó.
- `nos_especiais` — `list` é nó próprio; `hold` preserva forma e variante tipada (`HoldKind::All`);
  `inactive` distinguível de hold.
- `estendidos_e_logicos` — `positive_infinity()` é nó Extended próprio; `indeterminate` distinguível;
  `cond_and` monta valor lógico tipado; `piecewise({cond_greater(x,0)})` incompleto é RECUSADO;
  pares completos produzem `Piecewise` reconhecível e não se confundem com hold/inactive.
- `funcoes_indefinidas_e_lambda` — `custom_function` carrega identidade recuperável; `apply_to_args`
  usa os argumentos do alvo; `lambda` com parâmetros tipados.
- `pureza_construtiva` — três rounds de consumers (`expand(simplify(factor(…)))`) deixam a origem
  byte-idêntica; `symbol("x")==symbol("x")` (determinístico, sem estado global).

### Grupo/scenarios `gr_f1_estendidos_e_payloads` (+ `fn_identity`, `try_fn_kind`)
Por quê: finding F1 (CRÍTICO) — `operator==`/`expr_equal` deve ler payloads discriminantes que
`structural_order` já usava; +∞ nunca pode conflitar com Indeterminate.

| Entrada | Esperado | Por quê |
|---|---|---|
| `positive_infinity()` vs `indeterminate()`, `-inf` vs `+inf`, `complex-inf` vs `+inf` | todos DISTINTOS | payload discrimina extendeds |
| `approx(Numeric{0.5})` vs `approx(Numeric{0.25})` | distintos; roundtrips iguais | payload Numeric comparado dentro e fora de nó composto |
| NaN com bits idênticos | igual a si mesmo; ≠ zero | reflexividade contratual (equivalence.hpp) |
| `custom_function(f,{x})` vs `{g}`, vs args diferentes | distintos; f[x]==f[x] | fn_identity discriminante |
| `structural_order(a,b)==0` ⇔ `a==b` | sobre payloads Numeric e fn_identity | igualdade ACOMPANHA structural_order nos adversariais do finding |
| `custom_function(f,{x}).fn_kind()` | presente com `FnKind::None` explícito; não-Fn ⇒ `try_fn_kind()` sem valor | contrato F1b: custom fn é Fn com None explícito — distingue "desconhecido" de malformado |

### Scenarios CORE-DEPTH-ABORT (dentro / acima / largura)
Por quê: teto defensivo LIDO DO CANAL ÚNICO `internal::stack_budget_max_depth()` (D4, sem espelho
manual): host exercita 512 auditado; árvore com nó a profundidade ≥ teto não aceita mais filhos — a
tentativa vira REJEIÇÃO NOMEADA (`reject_overflow`), jamais abort por stack overflow nem parcial
silencioso.

| Entrada | Esperado | Por quê |
|---|---|---|
| cadeia esquerda de 5 somas | constrói; `expand` = `6·x` EXATO contra montagem à mão (M1); dump pinado `add(add(add(add(add(x,x),x),x),x),x)` | canal (ii): forma canônica confere independentemente |
| árvore NA profundidade = teto | constrói inteira (teto INCLUSIVO); destruição sobrevive | fronteira inclusiva + risco #2 (destruição recursiva) |
| um nível além do teto | `EXPECT_REJECT`; prefixo anterior permanece íntegro | rejeição nomeada nunca publica parcial |
| árvore LARGA (200 termos, prof. 1) | intocada; `expand(1..200)=20100` EXATO (soma de Gauss, M1); shallow `add(x,x)` byte-idêntica | regressão do regime dos goldens COR-02: largura sem profundidade não regrediu |

---

## tests/core_format_test.cpp

**Propósito:** impressão canônica, `format_into` sem alocação e nomes de diagnóstico. Texto existe AQUI
e em `src/internal/text.cpp` — a semântica nunca compara strings (D4). Cobre o fix CPL-07 (denominador
da parte imaginária negativa), a guarda-de-escala SHC-186 (colapso-a-zero-silencioso morto na fonte),
e o guard-no-dump DEC-52/SHC-073 (excedente de aridade nunca descartado em silêncio).

### Cenários base (sem group)
- `formas_canonicas` — dumps: `add(x,1)`, `mul(x,y)`, `pow(x,3)`, `rational(-1,2)` → `-1/2`,
  `complex_number(3,-4)` → `3-4i`.
- `format_into_sem_alocacao` — buffer de pilha de 64B: tamanho devolvido bate com `format()` padrão,
  conteúdo idêntico com NUL; capacidade zero serve para sondar; capacidade menor NÃO produz output
  parcial silencioso (devolve o exigido). Motivação: o alvo embarçado chama exatamente esta forma.
- `join_e_hipoteses` — `join({x,y},", ")=="x, y"`; impressão de hipóteses existe;
  `approximate(Numeric{0.5})` → `~0.500000` (aproximado marcado com `~`).
- `nomes_de_diagnostico` / `ponteiros_estaveis` — `node_type_name`, `fn_kind_name`, `failure_kind_name`,
  `index_kind_name`, `order_result_name`, `symmath_version()` disponíveis; `const char*` de diagnóstico
  sobrevive à chamada (static storage); `fn_kind_of("NaoExiste")==None`.

### Grupos CPL-07 (scenarios `cpl07_denominador_preservado`, `cpl07_borda_sem_leitor`, `cpl07_controles_i_opaco`)
Por quê: antes do fix, `format(complex_number(1/2,−3/4))` devolvia `"1/2-3i"` — denominador perdido,
forma lossy. Agora a magnitude sai exata em ℚ. E a AUSÊNCIA do parser de literal complexo é pinada
(D-complex-9): a AST não carrega strings; o writer existe, o reader NÃO.

| Entrada | Esperado | Por quê |
|---|---|---|
| `complex_number(1/2, -3/4)` | dump `1/2-3/4i`; round-trip de partes ℚ bate com os literais | fix CPL-07: denominador preservado, sem aproximação decimal |
| `complex_number(3, 3/4)` / `complex_number(3,-4)` / `(3,0)` / `(3,x)` | `3+3/4i` / `3-4i` / `3` / `3+xi` | caminhos vizinhos INTACTOS: positiva fracionária, caminho histórico, im=0 colapsa, im não-literal não inventa forma (D28) |
| `symbol("3+4i")` | permanece Símbolo opaco; `equivalent()` recusa a ponte → Complex | D-complex-9: ausência > palpite (não há leitor textual na library) |
| `symbol("3+4 i")` | Símbolo opaco | literal malformado também opaco |
| `imaginary_unit()` vs `symbol("i")` | tipos distintos (Constant vs Symbol), dumps diferem | DEC-02: política de átomos preservada |
| `(x+i)(x−i)` vs `x²+1` em `equivalent()` | NÃO equivalente | controle negativo D-complex-6 registrado |
| `complex_number(3,0).type()` | `NodeType::Complex` | colapso seria transform, não fábrica |

### Grupos SHC-186 (`shc186_guard_d6`, `shc186_guard_d18_drift`, `shc186_canal_honesto_janela_arredondamento`)
Por quê: defecto-medido-pré-fix por probe próprio — o caminho-exato estreitava `|x|·10^d+0.5` em u64
SEM guarda ⇒ COLAPSO-A-ZERO-silencioso acima de `floor((2^64−1)/10^d)` (ex.: `approximate(1e15)` virava
`~0.000000`). Pós-guarda, a reserva-documentada imprime o dígito-verdadeiro sob `~`. Pins de drift-zero
provam que magnitudes pequenas NÃO foram tocadas.

| Entrada | Esperado | Por quê |
|---|---|---|
| `format(approximate(1e15))` | `~1000000000000000.000000` | dígito verdadeiro publicado, colapso morto |
| `Numeric{-2.5e13}.to_string(6)` | `-25000000000000.000000` | negativo-grande, sinal preservado |
| `Numeric{18446744073709.0}.to_string(6)` | `18446744073709.000704` | teto-exato (d=6) segue caminho exato — artefato double honesto |
| `Numeric{18446744073711.0}.to_string(6)` | `18446744073711.000000` | primeiro-u64-overflow cai na reserva com dígito verdadeiro |
| `Numeric{19.0}.to_string(18)` / `Numeric{18.0}` | `19.000...0` / `18.000...0` | d=18: fronteira \|x\|=19 publica verdadeiro; interior byte-idêntico |
| `format(approximate(0.5))`, `Numeric{1/3}.to_string(4)`, `~-2.5` | `~0.500000`, `0.3333`, `~-2.500000` | drift-zero: ablação-B2/intactos — a guarda nunca dispara para magnitudes pequenas |
| `format(approximate(1e30))` | `~1000000000000000019884624838656.000000` | [HARDEN F-1] expectativa EXATA medida (probe): disjunção anterior era infalsificável; aqui qualquer dígito/truncamento/zero-silencioso falha |
| `Numeric{18446744073709.55}.to_string(6)` e dump | `18446744073709.550781` / `~18446744073709.550781` | [HARDEN F-2] janela de arredondamento exatamente em 2^64 — sabotagem da comparação da guarda regrediria só aqui |

### Grupos DEC-52 (`dec52_guard_no_dump`, `dec52_wrappers_intactos`)
Por quê: excedente de aridade nunca é descartado em silêncio — recusa-nomeada espelha a disciplina dos
acessores complex. Esperados `[exact]`: contrato-de-espécie fixa Pow/Derivative/RootOf/Complex = 2
operandos; bem-formado permanece byte-idêntico. (Caso FALTA fora daqui de propósito: abort
determinístico derrubaria o runner — evidência medida por subprocesso isolado.)

| Entrada | Dump esperado | Por quê |
|---|---|---|
| `rebuild(Pow, {x,x,x})` | `<pow-fora-de-arity:3>` | antes: `pow(x,x)` lossy |
| `rebuild(Derivative, {x,list(1),x})` | `<derivative-fora-de-arity:3>` | 3º operando não some |
| `rebuild(RootOf, {x^5,2,x})` / `rebuild(Complex,{1,2,3})` | `<rootof-fora-de-arity:3>` / `<complex-fora-de-arity:3>` | idem complex (antes `1+2i` lossy) |
| wrappers bem-formados | `pow(x,3)`, `rootof(pow(x,5),2)`, `derivative(x,list(1))`, `3-4i`, `sin(x)` | drift-zero: a guarda só toca o malformado |
| `rebuild(Fn,{make_fn(Sin,{}),x})` / `make_fn(None,{x})` | `<fn-sem-cabecalho>` | AUSÊNCIA rotulada (antes `(sin(),x)` / `(x)`); invariante já reportava violação |

---

## tests/core_foundation_c30_test.cpp

**Propósito:** conversão-a-regressão das 62 verificações da camada-core do TSV ciclo-30
(`shc_cycle_030_cases.tsv`). Tudo RE-MEDIDO localmente pré-conversão contra a lib PRISTINA — os pins
assertam o MEDIDO. Dedup documentado no cabeçalho: colisões com suites existentes ficam lá (só deltas
entraram aqui). Nota: o registro ctest é `core_cases_c30` (nome ≠ filename).

### Grupo `cases_c30_factory_parity`
Por quê: `rational` normaliza em ponto único e o SINAL vive no numerador.

| Entrada | Esperado | Por quê |
|---|---|---|
| `rational(4,2)` | ≡ `number(2)`, dump `2` | normalização única (verificado Python-Fraction no ciclo, M1) |
| `rational(-4,-2)` / `rational(0,5)` / `rational(3,-2)` | `2` / `0` / `-3/2` | sinal sempre no numerador (convenção do header) |

### Grupo `cases_c30_integer_roundtrip`
Por quê: `Integer::from_decimal → to_decimal` BYTE-IDÊNTICO ×9 casos — bordas ±2^63, 2^63+1 e ∓40
dígitos, verificados contra Python-int (M1). Bignum não perde dígito nem trunca.

### Grupo `cases_c30_null_e_gates`
Por quê: documenta quirrel conhecido e gates ruidosos de símbolo.

| Entrada | Esperado | Por quê |
|---|---|---|
| `Expression{}` (nulo) | `type()==Rational`, valor 0, MAS `try_rational()==nullopt` | quirrel-documentado-do-header (try_* defensivos): state medido, observado sem cartão |
| `symbol("#bad")` | EXPECT_REJECT | marcador pertence ao gerador — recusa nomeada |
| `symbol(40×'a')` | EXPECT_REJECT | excesso de comprimento recusado, sem truncamento silencioso |
| `symbol("")` | CONSTRÓI mas `node_invariants_hold` declara VIOLATION | gate-diagnóstico ativo: ausência > presunção (nada lançado na fábrica) |

### Grupo `cases_c30_display_collision`
Por quê: reconfirma colisões de display conhecidas (SHC-112/SHC-130-A3) no HEAD — identidade perdida
por impressão é o risco medido:

| Par | expr_equal | dump | Por quê |
|---|---|---|---|
| `complex_number(3,0)` vs `number(3)` | FALS | ambos `3` | colisão conhecida reconfirmada |
| `symbol("pi")` vs `pi()` | FALS | ambos `pi` | mesma classe (staleness-ok medido) |

### Grupo `cases_c30_bignum_arith`
Por quê: aritmética-exata-vs-Python-int (M1) em pares ~29 dígitos:

| Operação | Resultado esperado (literal) |
|---|---|
| `big_a + big_b` | `111111111011111111101111111110` |
| `big_a − big_b` | `-86419753208641975320864197532` |
| `big_a × big_b` | `1219326311370217952261850327336229233322374638011112635269` |
| `big_a < big_b` | true |

(Onde `big_a=12345678901234567890123456789`, `big_b=98765432109876543210987654321`.) Sem overflow silencioso.

### Grupo `cases_c30_divmod_sinal`
Por quê: convenção trunc-zero — resto SEGUE o sinal do DIVIDENDO nos 6 sinais de operandos:

| a, b | q | r |
|---|---|---|
| −7, 2 | −3 | −1 |
| 7, −2 | −3 | 1 |
| −7, −2 | 3 | −1 |
| 7, 2 | 3 | 1 |
| 0, 5 | 0 | 0 |
| −1, 3 | 0 | −1 |

Delta bignum: `LLONG_MIN / −1` ⇒ q=`9223372036854775808` (=2^63), r=0 — divmod vive em bignum onde
long-long estouraria (guarda-de-conversão separa o canal nomeado; divisor zero segue EXPECT_REJECT).

### Grupo `cases_c30_comparacao`
Por quê: `compare_values` decide racionais gigantes cross-forma SEM overflow (`10^12/3·10^12` ≡ `1/3`,
match Fraction Python); e o total-order é honesto: aproximado e complexo ⇒ `NotComparable` TIPADO
(honest-absence — só racionais são ordenáveis).

### Grupo `cases_c30_parsing_bordas`
Por quê: deltas complementares ao teto já pinado em `api_shape_test`:

| Entrada | Esperado | Por quê |
|---|---|---|
| `fits_long_long()` em 2^63−1; `to_long_long()` em −2^63 | verdadeiro; OK | borda complementar do guard de conversão único-canal |
| `from_decimal("")`, `" +"`, `"-"`, `"1a"`, `" 1"`, `"--1"`, `"1 "`, `"+-1"` | EXPECT_REJECT ×8 | parsing hostil recusa-nomeado (medido no probe pré-conversão) |
| `from_decimal("+0012")` | `12` | zerozeled tolerado documentado |
| `gcd(0,5)` / `gcd(-9,6)` | 5 / 3 | deltas da contratación (básicos pinados em core_numbers) |

### Grupo `cases_c30_nan_e_mixed_paths`
Por quê: total-order POR-BITS consistente com o declarado (dois NaN de bits distintos: `expr_equal`=FALS,
ordem≠0); e divergência POR-DESIGN de caminho: `make_mul(2,3)≡6` (T) porém `rational(6,4)` vs
`number(6)/number(4)` dá `==` FALS com `equivalent` TRUE — construtor-fold-vs-operador diverge porque
"operator== nunca simplifica" (insumo SHC-100-canonical, pinado como estado-medido-hoje).

---

## tests/core_integrity_test.cpp

**Propósito:** equivalência por CANONIZAÇÃO REAL (goldens portados de `algebra_old` e da matriz
FORMULA_MANIPULATION_TEST_MATRIX.csv), ordem total estrutural sobre TODOS os NodeTypes, invariantes por
espécie, cabeçalhos, índices, motivos de falha e trap. Tudo EXATO (inteiros/racionais arbitrários) —
não há epsilon porque a prova é algébrica, não numérica.

### Cenários de equivalência (sem group)
- `igualdade_estavel` — `expr_equal(x^2, x*x)` estável e não consome operandos; `equivalent(l,l)` aceita
  forma idêntica.
- `equivalencia_canonica` — EQ-01..04 + PL-01: comutatividade `x+y≡y+x`, associatividade, `x+0≡x`,
  `x·1≡x`, dupla negação `−(−x)≡x`, AC misto `2x+xy≡xy+2x`, produto triplo reordenado; PL-01: reexecução
  dá mesmo resultado (função pura, sem cache/estado).
- `equivalencia_polinomial` — EQ-05..08, EQ-27: `x·x≡x²`, `(x+1)²≡x²+2x+1`, `(x+y)(x−y)≡x²−y²`,
  `2x+3x≡5x`, distributividade; `x+x≡2x`; `1/2·x≡x·1/2`; PL-11/NS-04 `1/3+1/6≡1/2` em racionais EXATOS.
  Inclui os pins DEC-09=A (abaixo).
- `nao_equivalencias` — disequivalências DECIDIDAS pela diferença não-nula (prova, não falha): `x²+1`
  vs `x²+2`, `x²` vs `x`, `x+y` vs `x+z`, `x²y` vs `xy²`, `sin(x)` vs `sin(y)`; EQ-23: aplicação de
  função é OPACA no núcleo — `f(x+y)` vs `f(y+x)` não provado.

#### Pins DEC-09=A (expoente zero)
Motivação: `x^0≡1` SEM hipótese é a convenção do produto vazio; a política exige `Nonzero(base)` — em
x=0, 0⁰ é indeterminado (mesmo princípio de x/x ≢ 1 sem condição). Sem hipótese é AUSÊNCIA honesta:

| Entrada | Esperado | Por quê |
|---|---|---|
| `equivalent(x^0, 1)` | FALSE | 0⁰ indeterminado — ausência honesta, não convenção |
| `equivalent(x^0, 1, {nonzero(x)})` | TRUE | identidade vale condicionalmente |
| `differentiate(x,x)` / `differentiate(x^3,x)` | `1` / `3x²` sem hipótese | adversarial: fold sintático de `tidy` dobra pow(_,0) ANTES do kernel (caminho distinto do equivalent) |

### Cenário `equivalencia_dominio` + `torre_soundness_pins`
Motivação: divisão não é polynomializável; fusão de torre `(u^r)^n → u^{r·n}` é sound só com expoente
EXTERNO inteiro (log principal não cruza ramo) — o limite fica pinado nos dois lados.

| Entrada | Esperado | Por quê |
|---|---|---|
| `equivalent(x/x, 1)` | FALSE | D01/D02: DEC-01(B) mantém contrato BOOL intacto; porta aditiva `rational_equivalent` prova sob Nonzero(x) publicadamente |
| `equivalent(log(xy), log(x)+log(y))` | FALSE | D03: quebra para x,y<0 |
| `equivalent(0·(1/x), 0)` | FALSE | D04: normalizador valida TODOS os fatores antes do zero absorver |
| `sqrt(x²)` vs `x`: sem hipótese / só nonzero / positive | FALSE / FALSE / TRUE | radix classic: `sqrt(x²)=\|x\|`; hipótese habilita regra segura |
| `equivalent(approx(0.5), rational(1,2))` | FALSE | NS-05: ilha aproximada NEVER entra em raciocínio exato |
| `x²·10^18·10^18` vs 0 | FALSE decidido | NS-07: coeficiente além de int64 — Integer arbitrário decide sem overflow |
| `equivalent(0^0, 1)` | FALSE | 0⁰ indeterminado, nunca 1 disfarçado |
| `equivalent((x²)^{1/2}, x)` | FALSE | expoente externo fracionário NÃO funde (\|x\|≠x sem hipótese) |
| `canon_rat_functions_equal(Q^{-1/2}, (√Q)^{-1})` | TRUE | Torre: prova na camada canônica (destrava provas L6) |

### Cenário `matriz_formulas`
A01–A06 da matriz FORMULA_MANIPULATION: expansão/fatoração prováveis provadas —
`(x+1)(x+2)≡x²+3x+2`, `(x+y)³≡x³+3x²y+3xy²+y³`, `x²−1≡(x−1)(x+1)`, `6x²+9x≡3x(2x+3)`. A05/A06
(`1/x+1/y` vs `(x+y)/(xy)` etc.) permanecem NÃO-provados no `equivalent()` BOOL por DEC-01=B; desde lá
existem PROVADOS pelo canal aditivo `rational_equivalent` (goldens em `algebra_simplify_rational_test`).

### Cenário `equivalencia_budget`
Motivação: degradação graciosa — orçamento esgotado produz AUSÊNCIA (false), nunca palpite:

| Consulta | Esperado | Por quê |
|---|---|---|
| `equivalent(x+y, y+x, budget 4 nodes)` | FALSE | orçamento interno esgota → ausência |
| igualdade estrutural com max_nodes=0 | TRUE | identidade bypassa orçamento (já é prova) |
| `equivalent(x+y, y+x, max_nodes=0)` | FALSE | vedação: formas distintas ficam não-provadas |
| `x^100000` vs `x^99999` | FALSE | expoente gigante decide/aborta por orçamento sem explosionar memória |

### Cenários de ordem
- `ordem_de_valores` — `compare_values`: racionais ordenam exato; complexo → `NotComparable` (ordem mentirosa
  recusada), com diagnóstico `"not-comparable"`.
- `ordem_estrutural` — antissimetria nos símbolos; Hold discrimina modo tipado; RootOf discrimina índice;
  Fn discrimina FnKind; Extended discrimina ExtendedKind.
- `ordem_total_node_types` — varredura: um representante por NodeType (18 nós), par completo checado
  contra reflexividade (empata consigo), antissimetria estrita (`order(i,j)==-order(j,i)≠0`) e
  transitividade amostrada nas pontas.

### Cenários de invariantes/cabeçalhos/índices/motivos
- `invariantes` — nós do núcleo satisfazem invariantes; ausência satisfai trivialmente; apertadas por
  espécie: Lambda exige corpo (params vazia ok); Apply com termo aplicado; Hold rejeita modo fora do
  enumerador ou ausente; Add/Mul exigem arity≥1 no contrato-de-espécie (a camada canônica publiciza
  `add({})≡0`/`mul({})≡1` — ver dec52 abaixo); List aceita sequência vazia; RootOf exige índice literal
  numérico; Piecewise exige ≥1 par.
- `cabecalhos` — Head estrutural/simbólico/funcional carregam tipo/identidade/termo;
  `head_kind_name(Structural)=="structural"`.
- `indices_e_traps` — `position(0)` RECUSADO (índice base 1); `from_end(-2)` RECUSADO; espécies de índice
  nunca se confundem (`position(1)` ≠ `from_end(1)`; span distinguível).
- `motivos_de_falha` — `FailureKind::None` não é falha; NotSupported/ResourceLimit são falhas explícitas;
  InvalidArgument tem nome próprio.
- `gr_f2_cabeca_ausencia_e_lookup` — gr-F2: `head(nulo)` é TRAP na fábrica (ausência não se disfarça de
  Rational); head(7) é Structural Rational legítimo; dispatch planejado alcança tabela; GAP F2 fixado
  (head de fn custom permanece Functional); F11: regras User não casam com ids Generated (Origin entra
  na identidade).

### Grupo `dec52_convencao_aridade_vazia`
Por quê: DEC-52/GAP-AM — forma-c: DOCUMENTAR, não endurecer. Esperado `[exact]` por álgebra de anel:
soma vazia é identidade aditiva (0), produto vazio é identidade multiplicativa (1). O detector estrutural
CONTINUA reportando violação — as duas verdades convivem; recusa é contrato para AUSÊNCIA-de-suporte,
nunca para identidade-algébrica-provada.

| Entrada | Esperado | Por quê |
|---|---|---|
| `equivalent(make_add({}), 0)` | TRUE | identidade de anel na canon/equivalência |
| `equivalent(make_mul({}), 1)` | TRUE | idem multiplicativa |
| `expand(make_mul({make_add({}), x}))` | dump `0` | contexto propaga a convenção |

### Grupo `dec52_rootof_indices`
Por quê: DEC-52/SHC-075 — gate NO invariante, regime único: fábricas permanecem permissivas (blast-radius
vetado); o DETECTOR passa a nomear índice negativo como violação.

| Entrada | Esperado | Por quê |
|---|---|---|
| `node_invariants_hold(root_of(p,-2))` | false | índice negativo viola (detecção apenas) |
| `node_invariants_hold(root_of(p,0))` / `root_of(p,3)` | true | k=0 na fronteira permanece válido; gate não estreitou o legítimo |

---

## tests/core_numbers_test.cpp

**Propósito:** Integer arbitrário, Rational normalizado e Numeric aproximado. A torre inteira é EXATA
até a fronteira opt-in de double (D7/D29).

### Cenários (sem group)
- `integer_aritmetica` — −2^63 ainda cabe em long long; `3·4=12`; `2^10=1024`; `gcd(12,18)=6`;
  `gcd(0,0)=0` declarado no contrato; abs/sign coerentes.
- `integer_divisao` — `divmod(17,5)` → q=3, r=2; divisor zero é EXPECT_REJECT; conversão estourada
  (`2^63−1 squared .to_long_long()`) LANÇA em vez de truncar; `1208925819614629174706176` (2^80) tem
  bit_length > 64.
- `integer_ordem` — ordem exata além da precisão de double (−2^63 < 2^63−1); `is_zero` sem sinal falso;
  inversão involutiva; hash determinístico (contrato de mapa).
- `racional_normalizacao` — `Rational{2,4}` normaliza para 1/2 (gcd na construção); ordem por
  multiplicação cruzada EXATA; frações próximas (2^63±1) distinguíveis — double colapsaria ambas em 1.0;
  zero padrão e integralidade; `igcd` na borda.
- `numeric_aproximado` — `0.1+0.2 != 0.3` (honestidade binária mantida); `approximately_equal` exige
  tolerância explícita e funciona; tolerância apertada (1e-20) recusa; finitude é consulta do próprio
  tipo; `to_string(4)` de 1/3 = `"0.3333"`.
- `ponte_com_ast` — dumps `3` e `1/2`; literal arbitrário entra como Rational exato com formatação lida;
  `estimate_footprint` cobra o excedente no orçamento de memória; payload racional recuperável sem
  pattern matching manual.

---

## tests/core_stack_budget_test.cpp

**Propósito:** caracterização do canal ÚNICO de teto de profundidade (D4, `src/internal/stack_budget.hpp`,
frames origens `docs/size_ledger.md §8`). Pina o CONTRATO do accessor; a AUSÊNCIA HONESTA antes de
estourar vive no consumidor (lote CORE-DEPTH-ABORT, pineada em `core_expression_test.cpp`) — aqui o
canal não pode divergir por construção. Cobertura dos DOIS RAMOS: build host espera 512; build
embarcado (`SYMMATH_NO_EXCEPTIONS`+`SYMMATH_NO_IO`) espera PROVISORIAMENTE 512 também (o valor derivado
de bytes-HWM, 16, foi medido INSUFICIENTE para cargas legítimas — bisseção falhava até N=128;
recalibração pendente).

### Cenários (sem group)
- `contrato_do_accessor` — estável entre chamadas (função pura C1); positivo em qualquer modo; nunca
  excede o máximo auditado no host (512); valor esperado do modo corrente fixado pelo `#if`.
- `helpers_de_orcamento` — frame por nível positivo; `reserved_bytes == max_depth × frame` por construção
  (leitura pronta p/ HWM, sem refazer conta).

---

## tests/core_symbols_test.cpp

**Propósito:** Identifier sem heap, gerador alfa, símbolos e constantes nomeadas.

### Cenários (sem group)
- `identifier_limites` — nome no limite exato aceito inteiro; limite+1 RECUSADO (nunca truncado);
  `data()` sempre terminada em NUL; `identifier_text` expõe texto sem cópia.
- `origens_e_ordenacao` — origem User/Generated distinguível no tipo; ordenação textual determinística;
  igualdade textual-exata, não por ponteiro.
- `gerador_alfa` — primeiro token `x#0` (marcador documentado); `advance` é puro; dois geradores iguais
  produzem o mesmo token (sem estado global); `symbol("x#1")` ESCITO À MÃO é RECUSADO — usuário não
  consegue escrever o marcador do gerador.
- `simbolos` — `symbol()` cria nó Symbol atômico sem operandos; igualdade estrutural por identidade;
  `"xy"` ≠ `x·y` (sem ambiguidade de parser); satisface invariantes.
- `constantes_e_catalogo` — constante é nó próprio com identidade; `is_constant_named` só casa a correta;
  `fn_kind_of("sin")==Sin`, `fn_kind_name(Cos)=="cos"`; catálogo exposto para ferramentas.
- `funcao_indefinida` — identidade viaja no nó; nomes reservados do catálogo e de tipo nativo
  (`custom_function("sin"/"complex",…)`) são RECUSADOS.
- `abstract_function_fase1` — [ABSTRACT] Fase 1 (DEC-A=A1): fábrica aditiva da função abstrata — assento
  Fn+fn_identity sem argumentos delegando no MESMO gate; `abstract_function("sin")` e `("add")` RECUSADOS
  com motivo nomeado.
- `gr_f11_gates_simetricos_pos_renomeacao` — F11: após renomeação alfa, tokens gerados (`x#0`, `f#0`)
  podem continuar como símbolo E receber definição (pipeline renomear→definir não é beco sem saída);
  procedência Origin sobrevive; texto escrito à mão com `#` continua barrado nos dois portões; token
  gerado sobre nome de catálogo NÃO colide (`f[sin#0]` ≠ `sin(x)` — identidade, não texto).

---

## tests/output_serialization_c36_test.cpp

**Propósito:** pins de regressão permanente da auditoria ciclo-36 da camada de output/serialização
(`format()`/`operator<</to_string/to_decimal` × todos os node types; honestidade de round-trip
cross-type). Cada pin foi RE-MEDIDO pré-conversão contra a lib PRISTINA, rotulado conforme Directive 2:
**CONTRACT** (promessa contratual da library) ou **CHARACTERIZATION** (comportamento medido sem promessa,
com comentário TRIPWIRE dizendo o que uma virada significaria). Exclusões: emissão crua de identificadores
pertencentes ao bug aberto B-10/SHC-187 não é pineada (codificar superfície em disputa como correta é
proibido enquanto a direção de fix não está decidida); duplicatas de suites existentes puladas com
file:line registrados.

### Grupo `c36_rational_integer_exact_emission` (R01–R09, CONTRACT)
Por quê: emissão exacta Integer/Rational nunca trunca; dígitos de precisão arbitrária saem verbatim.

| Entrada | Dump esperado |
|---|---|
| `number(0)` / `number(-7)` | `0` / `-7` |
| `rational(3,2)` / `rational(-7,3)` | `3/2` / `-7/3` |
| `rational(1,-4)` | `-1/4` (sinal normalizado no numerador) |
| `number(LONG_MAX)` | `2147483647` |
| `rational(9·10^17, 7)` | `900000000000000000/7` |
| `number(2^80)` / negativo | `1208925819614629174706176` / `-1208925819614629174706176` (25 dígitos verbatim) |

### Grupo `c36_numeric_magnitudes_pos_guard` (N02/N04–N12, CONTRACT)
Por quê: magnitudes Numeric sob a guarda-de-escala SHC-186 (fix 47ae900). A banda mentirosa pré-fix
(~0.000000 para 1.9e13..1e18) está morta na fonte; TRIPWIRE: qualquer retorno a `~0.000000` é
regressão de silent-lies-about-value.

| Valor | Dump esperado |
|---|---|
| π | `~3.141593` |
| 1e12 / 1.8e13 / 1.9e13 | `~1000000000000.000000` / `~18000000000000.000000` / `~19000000000000.000000` |
| 1e17 / 1e18 / 9.99e17 | `~100000000000000000.000000` / `~1000000000000000000.000000` / `~999000000000000000.000000` |
| −1e15 / 1e19 | `~-1000000000000000.000000` / `~10000000000000000000.000000` |

### Grupo `c36_labels_absences_null` (N13–N17/O18, misto)
Por quê: rótulos honestos e ausências em valores extremos e no nó nulo.

| Entrada | Dump esperado | Por quê |
|---|---|---|
| `approximate(1e60)` | `<numeric-fora-de-range>` | além de qualquer representação publica o rótulo de AUSÊNCIA nomeada, nunca um dígito |
| NaN / +∞ / −∞ | `~nan` / `~inf` / `~-inf` | rótulos sob o marcador de aproximação |
| `approximate(-0.0)` | `~0.000000` | CHARACTERIZATION c36-OBS: sinal de zero-negativo não preservado — observação registrada, não defeito; flip = revisar a OBS, não a matemática |
| `format(Expression())` | `<null>` | AUSÊNCIA visível rotulada, nunca número inventado |

### Grupo `c36_u64_ceiling_e2e` (BND1/BND2/E2E1, misto)
Por quê: vizinhança do teto u64 exato e alcance end-to-end do caminho honesto pela API pública.

| Entrada | Esperado | Por quê |
|---|---|---|
| `Numeric{18446744072999.999488}.to_string(6)` | `18446744072999.999488` | CHARACTERIZATION: ulp artifact (~5e-17 rel) é ruído de representação registrado, fora de qualquer banda de colapso |
| `Numeric{18446744074000.0}.to_string(6)` | `18446744074000.000000` | TRIPWIRE: pré-fix isto colapsava silenciosamente para `0.000000` (defecto SHC-186) |
| `evaluate_numeric(exp(35))` | dump `~1586013452313430.750000` | E2E pela API pública; prefixo de verdade `1586013452313430` byte-exato (mpmath .17g = …430.8; double expande a …430.75) — M1 |

### Grupo `c36_internal_channel_parity` (PAR1–PAR4, CONTRACT)
Por quê: uma fonte única de regra numérica, quatro canais:

| Canal | Paridade |
|---|---|
| PAR1 | `operator<<(Expression)` delega `format()` byte-idêntico |
| PAR2 | stream de Integer == `to_decimal` (fonte única integer.cpp) |
| PAR3 | stream de Rational == dump do nó (fonte única rational_value.cpp) |
| PAR4 | `Numeric.to_string(6)` == `format(approximate)` sem o marcador `~` (núcleo compartilhado) |

### Grupo `c36_defensive_depth_limit` (D100/D1000, CONTRACT)
Por quê: o orçamento defensivo de profundidade recusa construção profunda POR NOME antes de qualquer
formatador rodar (guard do stack_budget; estabilidade medida a 1000/5000/…/100000 — aqui os dois
profundidades-flanking pinadas).

| Entrada | Esperado |
|---|---|
| profundidade ~100 (99 wrapping) | formata com sucesso (tamanho byte 694) |
| profundidade 1000 | EXPECT_REJECT (`std::overflow_error`, limite defensivo) antes do formatador |

### Grupo `c36_canonical_operator_dumps` (O06/O07/O10/O15/O16/O17, CHARACTERIZATION)
Por quê: dumps canônicos library-side de nós compostos que a gramática de texto do ui não expressa;
TRIPWIRE global: são rótulos da casa SEM contrato de reparse (DEC-50: dump não é linguagem) — flip
significa que o vocabulário de emissão mudou; atualizar deliberadamente, não em silêncio.

| Entrada | Dump esperado |
|---|---|
| `cond_equal(x,y)` | `==(x,y)` |
| `cond_and({x,y})` | `and(x,y)` |
| `hold(HoldKind::All,{x,y})` | `hold(1,x,y)` (modo via numeral puro; obs. c21-A5-OBS) |
| piecewise com 2 pares + default | `piecewise(>(x,0),1,<(mul(-1,x),0),-1,0)` |
| `lambda({t}, add(x,y))` | `lambda(t,add(x,y))` |
| `apply(sin(x),1,2)` | `apply(sin(x),1,2)` |

### Grupo `c36_complex_emission_complements` (X03/X05/X07/X11, CONTRACT)
Por quê: formas de emissão Complex ainda não pineadas (X01–X10 pares são duplicatas dos pins CPL-07 em
`core_format_test.cpp`).

| Entrada | Dump esperado | Por quê |
|---|---|---|
| `complex(0,4)` | `0+4i` | zero real mantém o zero líder |
| `complex(-3,4)` | `-3+4i` | real negativo com imaginária positiva |
| `complex(3,-3/4)` | `3-3/4i` | família CPL-07, nova shape de bytes |
| `complex(0, 41152263004115226300411522630/1)` | `0+41152263004115226300411522630i` | bignum 30 dígitos verbatim em Complex |

### Grupo `c36_safe_names_constants` (S01/S05/C01/C02, CONTRACT controles)
Por quê: emissão grammar-safe de nomes nus permanece estável; a constante mantém identidade through
emissão (nenhum valor fabricado). Imunes à decisão de escaping B-10/D17, servem de controle positivo:
`symbol("x")→x`, `symbol("sin")→sin` (não vira Fn), `constant("pi")→pi`, `constant("i")→i`.