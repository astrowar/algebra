# Relatório de bugs — corpus REPL (ui/tests/repl_corpus)

Gerado pela análise IA da suíte de corpus (REPL vs golden da casa vs GT WolframScript).
Nenhum item foi corrigido em src/: disciplina da missão — bug registrado com caso
reprodutível; correção é decisão do dono. Rebuild longo evitado (cpu-bench em paralelo).

Ambiente: branch v2, ui/build-adapter (MinGW Makefiles, SMU_BUILD_ADAPTER=ON,
pretty default ON), libsymmath.a de build/. WolframScript 1.6.0 como oráculo externo.

---

## BUG-1 (apresentação, média): frequência irracional impressa de forma AMBÍGUA que reparseia errado

**Caso:** `37_dsolve_freq_irracional` (`dsolve(D(y,x,2)+0.4*y==0,y)`).

**Os três textos (REPL / expect / GT):**

- REPL (pretty, default):
  `dsolve(D(y,x,2)+0.4*y==0,y)[exato] <constcoef> cos(2/5^1/2 * x) * C1 + sin(2/5^1/2 * x) * C2`
- Expect da casa: idêntico ao REPL (golden reflete o capturado até a correção).
- GT Wolfram (`DSolve[y''[x] + Rationalize[0.4] y[x] == 0, y[x], x]`):
  `{{y[x] -> C[1]*Cos[Sqrt[2/5]*x] + C[2]*Sin[Sqrt[2/5]*x]}}`
- REPL em `format canonical` (prova de que o ÁRVORE está certo):
  `add(mul(cos(mul(pow(2/5,1/2),x)),C1),mul(sin(mul(pow(2/5,1/2),x)),C2))`
  → a AST é pow(2/5, 1/2) = √(2/5) ✓ igual ao Sqrt[2/5] de Mathematica.

**O defeito:** o renderer pretty imprime pow(2/5, 1/2) dentro de função como `2/5^1/2`,
que sob a gramática de ENTRADA reparseia como ((2/5)^1)/2 = 1/5 (medições no próprio REPL:
`simplify(2/5^1/2)` → `2 * 10^(-1)`; `eq((2/5^1/2)^2,2/5)` → `<decidido> falso`).
Ou seja: a saída não round-trips — um usuário que copia a resposta de volta perde a solução.
No topo de linha o mesmo nó é impresso com parênteses (`(2 * 5^(-1))^(1 * 2^(-1))`);
a omissão de parênteses ocorre em subárvores (argumentos de função / fatores de produto).

**Reprodução:**
```
printf 'dsolve(D(y,x,2)+0.4*y==0,y)\n' | ui/build-adapter/smu_adapter.exe
simplify(2/5^1/2)   # mostra o valor reparseado: 1/5, não sqrt(2/5)
```

**Suspeito:** camada de apresentação (ui/src/render_pretty.c ou o format() da biblioteca que
ele consome) — parêntese de precedência omitido para Pow com base Mul quando aninhado.

---

## BUG-2 (apresentação, baixa): faces solve/dsolve publicam dump canônico sob pretty default

**Casos:** `39_dsolve_linear_classe`, `43_dsolve_homog_implicita`, e observe também
`solve(x^2-a==0,x)` → `x=mul(add(0,mul(-1,pow(mul(4,a),1/2))),1/2)`.

- REPL (39): `dsolve(linear,2/x,x^2)[exato] <generic> mul(mul(pow(x,-2)),add(mul(1/5,pow(x,5)),C1))`
- GT Wolfram: `{{y[x] -> x^3/5 + C[1]/x^2}}` — MESMA família (x⁻²·(C₁+x⁵/5) = x³/5 + C₁/x²),
  só que ilegível na face REPL enquanto diff/intg/eval saem infixados.
- Mathmaticamente correto; é inconsistência de apresentação entre portas (algumas caem em
  verbatim `add/mul/pow` quando a forma aninha Add dentro de Mul).

**Reprodução:** `printf 'dsolve(linear,2/x,x^2)\nsolve(x^2-a==0,x)\n' | ui/build-adapter/smu_adapter.exe`

---

## BUG-3 (diagnóstico, média-baixa): qualifier da lista de classes TRUNCADO no meio

**Caso:** `45_dsolve_classe_invalida` (`dsolve(talmint,void,1)`).

- REPL: `recusado: entrada invalida para esta operacao <classes:direct,separable,linear>`
- A string construída em op_deq é `"classes:direct,separable,linear,constcoef,exact,homog,bernoulli"`
  (57 chars) mas o canal SYM_UI_MAX_QUAL (32 com NUL) corta em exatamente
  `"classes:direct,separable,linear"` (31+NUL). O comentário do código promete "nota curta
  o bastante para nunca chegar TRUNCADA no meio de uma palavra" — aqui chega truncada no
  meio de uma LISTA que se anuncia como vocabulário completo: quem lê acha que só existem
  3 classes. Ausência de nome não vira texto inventado; aqui vira texto INCOMPLETO.

**Reprodução:** `printf 'dsolve(talmint,void,1)\n' | ui/build-adapter/smu_adapter.exe`

---

## Observações menores (não viram bug separável, registradas no INDEX)

- `40_dsolve_separavel`: condições duplicadas `nonzero(y), nonzero(y)` — ruído cosmético.
- `43_dsolve_homog_implicita`: as condições vazam o símbolo interno do spec (`nonzero(v)`)
  que não aparece na solução publicada.
- `17_solve_raiz_dupla`: Wolfram enumera a raiz dupla duas vezes (multiplicidade); a casa
  publica o conjunto {0} — semântica de CONJUNTO é a correta para solve.
- `find_root`/`n_sum` NÃO existem na superfície de dispatch do REPL (só `numv`→n_evaluate);
  registrado no INDEX para não gerar expectativa falsa. Famílias CauchyEuler/Riccati/
  Clairaut/Autonomous também ainda não têm face (grep em include/symmath não encontra).
---

## BUG-4 (diagnóstico numérico, média-baixa): aviso goal-above-working-precision dispara por DEFAULT em toda n_integrate convergida

**Caso:** `n_integrate(sin(x^2),x,0,1)[aproximado] <converged>` publica
`aviso:goal-above-working-precision` mesmo com resultado que confere dígito a dígito
com Wolfram (0.3102683017233811... == NIntegrate WorkingPrecision 20 até a casa decimal
do racional publicado).

**Causa raiz (MEDIDA, src/numeric/integrate.cpp:94):**
```cpp
bool precision_capped(const NumericOptions& options) {
  return options.goals.accuracy_digits.value_or(options.working_digits) > 15;
}
```
Com opções DEFAULT (working_digits=16, NENHUMA meta explícita), `value_or(16) > 15` é
sempre verdadeiro ⇒ o aviso é empurrado em TODA chamada convergida, inclusive integrais
triviais exatos. Sonda tmp/probe_warn.cpp mede os três regimes:
- default           → converged, 1 aviso [goal-above-working-precision];
- meta explícita 10 → converged, SEM aviso (o mecanismo funciona quando há pedido real);
- ∫₀² x dx = 2      → converged com valor EXATO 2/1 e AINDA assim leva o aviso.

**Leitura:** o gate tem intenção legítima (kernel amostra via double ⇒ ~15 dígitos_significativos
máximo), mas `value_or(working_digits)` confunde "ausência de meta" com "meta = teto". Quem lê
a face vê umalarme sobre um resultado bom — ruído que ensina a desconfiar dos avisos todos
(exatamente o que a política de warnings-como-dados quer evitar).

**Fix sugerido (1 linha + pin, requer decisão do dono — território src/numeric compartilhado):**
disparar só havendo meta EXPLÍCITA acima da capacidade:
`return options.goals.accuracy_digits.has_value() && *options.goals.accuracy_digits > 15;`
(se precision_digits também conta como meta, decidir qual prevalece — semântica do struct Goals).
Impacto de regressão medido: nenhum teste da lib referencia GoalAboveWorkingPrecision (grep em
tests/ vazio); o corpus 77 pinta o aviso atual e seria atualizado junto (expect perde a linha
de condicoes).

**Reprodução:** `printf 'n_integrate(x,x,0,2)\n' | ui/build-adapter/smu_adapter.exe` — integral
exata com aviso esquisito. Status: NÃO corrigido aqui (decisão do dono; lib só-leve nesta missão).

---

## Lote de expansão do corpus (casos 119–149) — novas findings [BUG-REPL-nn]

Numeração continua a dos BUGs históricos deste arquivo (BUG-1..3 já corrigidos/resolvidos);
as novas usem o prefixo BUG-REPL conforme pedido do dono. Todas com characterization pin VERDE
no corpus (golden = comportamento atual, nunca vermelho). Corpus: ui/tests/repl_corpus/.

### BUG-REPL-4 — vocabulário de classes dsolve truncado silenciosamente (recidiva do BUG-3)

**Medido:** `dsolve(logistic,...)` ou qualquer classe fora do vocabulário recusa com qualifier
`<classes:direct,separable,linear,constcoef,exact,homog,bernoulli>` — TERMINA em 'bernoulli'.
A string real no código (ui/adapter/symmath_adapter.cpp:2074) tem 71 chars incluindo ',riccati';
SYM_UI_MAX_QUAL=64 (ui/include/sym/config.h) comporta 63+NUL ⇒ ',riccati' cai fora SEM elipse.
O INDEX atribuía o problema do caso 45 a MAX_QUAL=32 e registrava "lista inteira legível" — a
medida mostra que 64 ainda não basta para 71. Diagnóstico incompleto: quem erra o nome não vê
que 'riccati' EXISTE como classe declarada (caso 66 funciona!).
**Reprodução:** `printf 'dsolve(foo,y)\nq\n' | ui/build-adapter/smu_adapter.exe`.
**Fix sugerido (decisão do dono):** encurtar a mensagem ('classes: direct separable linear ...'
sem prefixo repetido), ou subir MAX_QUAL para 96, ou imprimir com elipse '...' quando trunca.
Pins atuais: corpus 45 + 141 (characterization verde do atual).

### BUG-REPL-5 — list(...) aninhado recusado; dumps publicados NÃO round-tripam

**Medido:** `list(list(1,2),3)` e `eval(list(1,2))` → `erro[nome-desconhecido] coluna 6` —
o açúcar list() só é reconhecido NO TOPO da linha; em qualquer posição aninhada o token 'list'
cai no catálogo fechado de funções (onde não existe). Consequência: faces públicas PUBLICAM
`list(a,b,..)` como dump canônico (solval 85, at-family 134, map 130/131) mas esse texto não
reparseia — viola a regra fdf8d19 (apresentação deve round-tripar) e impede colar-saída-de-volta
na própria sessão. Bônus: o canal de sugestão responde "did you mean 'lim'?" para 'list'.
**Reprodução:** `printf 'list(list(1,2),3)\neval(list(1,2))\nq\n' | ui/build-adapter/smu_adapter.exe`.
**Fix sugerido (decisão do dono; território parser/session — agente irmão sprint2 avisa antes
de tocar):** aceitar list() como forma-expressão na gramática (nó List já existe na lib) OU
trocar o dump para convenção reparseável. Pin characterization: corpus 133 (verde).

### BUG-REPL-6 — bytes non-ASCII descartados em silêncio mudam o significado da entrada

**Medido:** `π+1` avalia como `+1` → `[exato] 1` (o caractere π simplesmente some); `λx` vira
`x`. Nenhuma mensagem. A casa tem contrato forte de cortes HONRADOS ('tamanho:' nomeado, 51/53
DIAG-STDIN); aqui o corte é silencioso e SEMÂNTICO — o usuário acha que digitou pi e recebe 1.
Suspeita: filtro ascii da camada de host/lineedit antes do parser.
**Reprodução:** `printf 'π+1\nq\n' | ui/build-adapter/smu_adapter.exe` (qualquer terminal que
envie UTF-8). **Fix sugerido (decisão do dono):** erro nomeado por byte inválido (mesma família
do 'unexpected character' do parser) ou transliteração declareda; nunca descarte mudo.
Pin characterization: corpus 148 (verde).

### BUG-REPL-7 — linha > SYM_UI_MAX_LINE: descartes repetidos por chunk e sem ressync

**Medido:** linha de 514 bytes produz NOVE mensagens 'tamanho: linha excede o buffer do hospede'
(uma por chunk de leitura — O(chunks) ruído por UM evento), ecoa fragmentos no EOF e ENGOLE as
linhas seguintes: `1+1` e `q` posteriores NUNCA são avaliados (sem volta à próxima newline; a
sessão termina no diagnostico stdin-vazio do caso 53). Uma única linha gigante mata o resto da
sessão. É determinístico (fracionamento fixo do mesmo stdin) porém ruidoso e sem recovery.
**Reprodução:** `python -c "print('x='+'1+'*256)" | ...` ou ver corpus 145.
**Fix sugerido (decisão do dono; território session.c):** ao estourar, consumir até '\n'
(resync) e emitir UMA mensagem por linha lógica. Pin characterization: corpus 145 (verde).

### Observações menores (não viram BUG numerado)

- Binding limit SYM_UI_MAX_VARS=8 aceita 9 nomes distintos medidos (guard dispara do 10º);
  atribuição além do limite imprime PRIMEIRO `[exato] RHS` e depois o erro — eco que parece
  sucesso mas não vincula nada (corpus 146 pinado). Candidato a limpeza cosmética.
- Cauchy-Euler raiz dupla publica fatores `x^0` não podados (corpus 140): identidade estrita,
  presentation nunca recalcula (fdf8d19) — nota cosmética.
- Erro de delimitador aberto aponta a posição do EOF, não do '(' original (corpus 143:
  "input line 3, column 1" para '(' na linha 1). Diagnóstico correto-no-tipo, posição questionável.
