# BUG-INT — progresso da campanha de correção (não versionado)

Missão: corrigir os 66 pins [BUG-INT-nn] em groups; um commit por grupo.
Base verde inicial: ctest raiz 23/23, integration_campaign 295 checks verdes.

## GRUPO 1 — escala em formas circulares (commit 1)
RESOLVIDOS (4): rat017/BUG-INT-01, rat019/BUG-INT-02, rat020/BUG-INT-03, inv005/BUG-INT-32.
  * Mecanismo A: row_atan_general em integrate.cpp — den irredutível B²−4AC<0 →
    N·(2/√T)·atan((2Ax+B)/√T), T=4AC−B²; √T exato como pow(T,-1/2). Última perna do
    dispatcher row_atan (saídas existentes byte-idênticas). MEDIDO antes (tmp/bugint/g_probe3):
    provador prova T=3, 23, 84.
  * Mecanismo B: absorção de bases escaladas em integ_radical.cpp — bases proporcionais por
    c=d² racional positivo colapsam em família única ANTES da coleta (destrava d/dx arcsin(x/a)
    vs 1/√(a²−x²)). proportional_scale movida para calc_detail (única regra de proporção).
NOTA: pin invertido primeiro (vermelho medido), depois fix, depois verde — disciplinaRED-first
cumprida; para o grupo 2 a medição vermelha veio do próprio run pós-fix (pins de recusa detectando
o fechamento novo) e foi invertida em seguida, antes do commit do grupo 2.

NÃO RESOLVIDOS no grupo 1 (3): inv009/BUG-INT-33 (√(1−x²)), inv010/BUG-INT-34 (√(4−x²)),
rad015/BUG-INT-47 (x²/√(4−x²)). MOTIVO: a linha SQ-CIRCLE (e a rota asin genérica de publicação
direta) exige gate AntiderivativeDomain::Real por decisão documentada ("branches de arcsen em C
ficam fora desta fatia"); a campanha testa integrate() sob domínio padrão Complex. Generalizar a
fórmula p-arbitrary (primitiva (x√(p−x²)+p·arcsin(x/√p))/2) além disso é mudança de contrato de
gate = arbitragem do dono (precedente: "não introduza Gaussian sem arbitragem"). Pins seguem como
estão; registrado para arbitragem. (A prova simbólica já é capaz desde a absorção — falta só a
decisão de gate.)

## GRUPO 2 — base-a exponencial (commit 2)
RESOLVIDOS (6): exp007/BUG-INT-06, exp008/07, exp009/08, exp010/09, exp017/11, exp020/14.
  * Mecanismo: row_pow_base_a em integrate.cpp — a^(mx+b), a racional >0 ≠1, expoente afim m≠0 →
    a^(mx+b)/(m·ln a) (G&R 2.31x). Differentiate público já deriva pow(a,u); oráculo confirma nos
    6 casos (MEDIDO tmp/bugint/g_probe3). Fail-closed: base simbólica/≤0/=1, expoente não-afim.
NÃO RESOLVIDOS no grupo 2 (fora da lista ordenada do dono; pins intactos): exp015/10 e exp019/13
((e^x)^n sem fold para exp(nx) — exigiria fold de torre/normalização core), exp018/12 (expansão
polinômica em e^x), exp022/15 (pow(e,x)→exp(x) no parser/canon — normalização core).

## Estado dos guards
tools/check_internal_strings.sh verde após cada commit; ctest raiz completo 23/23 após cada commit.
Goldens outros: nenhum golden antigo mudou (só recusas viraram fechamentos; suítes verdes).

## Pendentes (ordem sugerida)
Grupo 3 (sec/csc/cot² com log), Grupo 4 (reduções trig/hyp), Grupo 5 (parciais grau≥3 — exige
fatoração; i-complexity arbitrada pelo dono se exigir Q(i)), Grupo 6 (radicais G&R 2.2xx + par00x).
## GRUPO 3 — sec/csc/cot² com log (commit 3)
RESOLVIDOS (2): trig018/BUG-INT-18 (∫csc² = −cos/sin estrutural), trig019/BUG-INT-19
(∫cot² = −x−cos/sin). MECANISMO: row_csc_squared + row_cot_squared em integrate.cpp, irmãs da
fila DEC-06=B (sec² já fechava; simetria csc² restaurada). Sem enum Cot novo — cot é forma
estrutural cos·sin^(−1); confirmação pelo oráculo via perna de base-de-potências. MEDIDO antes
(tmp/bugint/g3_dbg): ambos confirmam=1 ANTES da linha escrita. RED-first: pins invertidos
(4 falhas medidas), fix, verde (307 checks, ctest raiz 23/23).

NÃO RESOLVIDOS no grupo 3 (2): trig014/BUG-INT-16 (∫sec) e trig015/BUG-INT-17 (∫csc) — formas de
LOG clássicas. MOTIVO: todas as formas candidatas medidas (log(1+sin)−log(cos), forma GT de meio-
ângulo do oráculo, unificados) FRACASSAM na verificação d/dx(F)=f: a prova exige a RELAÇÃO
pitagórica sen²+cos²=1 sobre átomos sin(x)/cos(x) misturados com divisão — o provador vigente só
cobre potências puras de sin/cos (perna base-de-potências), não relações transcendentais.
Medido: equivalent((1+sin)/cos, tan(x/2+π/4)) = false (tmp/bugint/g3_pyth). Extensão = novo
provador Q(s,c)[s²+c²−1] — core caro; anti-bloqueio do dono ⇒ pin fica, motivo registrado.

## GRUPO 4 — reduções trig/hiperbólicas (commit 4)
RESOLVIDOS (3): trig025/BUG-INT-20 (cos^4), trig047/BUG-INT-28 (cos^5), hyp004/BUG-INT-55 (coth).
  * Mecanismo A: piragráfica ESPELHO (sen²→1−cos², sinh²→cosh²−1) como tentativa C aditiva em
    power_basis_equal (integ_trigpow.cpp). A assimetria cos⁴/sin⁴ vivia NA PROVA: d/dx das
    recorrências U5 de ∫cosⁿ produz cos·cos³→cos⁴ que a piragráfica direta não reduzia.
    MEDIDO antes (tmp/bugint/g4_dbg3): primitiva U5 de cos^4 confirmava 0 → após espelho, 1.
    Provas A/B existentes intactas (ordem preservada; ctest completo verde).
  * Mecanismo B: row_coth_log (∫tanh^{-1} = log(sinh)) em integrate.cpp; MEDIDO confirma=1 antes.
NÃO RESOLVIDOS no grupo 4 (5): trig043/BUG-INT-25 (tan^3), trig044/26 (sec^3), trig045/27 (csc^3),
hyp014/BUG-INT-56 (sech), hyp015/BUG-INT-57 (tanh^3). MOTIVO (medido — tmp/bugint/g4_probe2):
  - tan^3: candidatas log(cos)+sec²/2 e variantes confirmam 0 — prova exige relação tan=sin/cos
    ou piragráfica dentro de fração racional mista (átonos distintos); fora do provador vigente.
  - sec^3/csc^3: GT em meio-ângulo (sen(x/2)/cos(x/2)); identidades envolverm múltiplos de ângulo
    dentro de LOG/fração — mesma parede (relações transcendenciais entre átomos). Alta dificuldade
    já sinalizada na campanha.
  - sech (hyp014): 2·atan(e^x) (forma equivalente válida em R) e 2·atan(tanh(x/2)) confirmam 0 —
    atan/exp/tanh não relacionados pelo oráculo.
  - tanh^3 (hyp015): −log(cosh)−1/(2cosh²) confirma 0 — lado f mantém átomo tanh enquanto o lado
    F converte p/ exp via conversão definicional; mismatch de átomos. Exige linha própria de redução
    hiperbólica + prova com relação — anti-bloqueio aplica (parcial medido > bloqueio).

## GRUPO 5 — parciais grau ≥3 (commit 5)
RESOLVIDOS (1): rat037/BUG-INT-05 (1/(x^3+1)). MECANISMO: x³+1=(x+1)(x²−x+1) — a raiz racional já
saía pelo cover-up vigente; o gargalo era piece_antiderivative exigir √T RACIONAL no ramo atan.
NOVA perna atan_piece_radical (integ_detail.cpp): T=4AC−B²>0 não-quadrado-perfeito entra como
radical simbólico T^(−1/2) na mesma fórmula G&R 2.103-5; confirmação pelo provador de radicais
(família única √T). MEDIDO antes (tmp/bugint/g5_probe): primitiva completa confirma=1. Perna com
raiz exata mantém precedência byte-idêntica. RED-first cumprido (pin invertido → fix → verde,
ctest raiz 24/24, guard verde).

NÃO RESOLVIDOS no grupo 5 (1): rat036/BUG-INT-04 (1/(1+x^4)). MOTIVO: exige fatorar x⁴+1 sobre Q
IMPOSSÍVEL — as duas metades reais (x²±√2·x+1) vivem em Q(√2), camada aritmética FORA do cover-up
racional vigente. Regra explícita do dono nesta missão: "se exigir i, use recusa nomeada honesta
até lá — não introduza Gaussian na integral sem arbitragem" (análogo vale para Q(√2)): pin fica
como está aguardando arbitragem do dono. Recusa continua honesta (Unevaluated + NotSupported).

## GRUPO 6 — radicais G&R + paramétricas (commit 6)
RESOLVIDOS (9): rad003/BUG-INT-42, rad018/BUG-INT-49, par001/58, par003/59, par004/60,
par005/61, par007/63, par009/65, par010/66.
Mecanismos (todos MEDIDOS antes — tmp/bugint/g6_probe/g6_trace):
* FIX raiz (monomial_ratio_scale em integrate.cpp): `sign * entry.second` com uint32 promovia a
  UNSIGNED — expoente −1 virava pow(a,4294967295) NÃO-diferenciável; toda escala paramétrica
  simbólica morria na verificação (medido via build -DSYMMATH_TRACE=ON: proposals corretas REJEITADAS
  por esse nó). Corrigido com aritmética long long ANTES de number(). Destravou as linhas VIGENTES
  (row_log_ratio/composite/SHC-098 row_pow_parametric) → par004/005/007/010 fecham sem linha nova.
* row_atan_declared_square: A·u²+b² sob positive(b) no canal de ASSUNÇÕES (gate DEC-29 de options
  intacto com precedência byte-idêntica) → par001/009.
* row_pow_base_a generalizada à base simbólica com positive(a) declarado → par003.
* row_sqrt_reciprocal_linear: duas fatias MÔNICAS fail-closed — arcsec 2.27x (base x²−1 exata →
  atan√(x²−1), rad018) e log 2.263 (base x+c mônico com c=r² quadrado-perfeito racional → rad003).
* Defensive extras registrados no dispatcher (row_fn_param_linear, row_pow_param_affine): só rodam
  quando as vigentes falham; oráculo confirma tudo no topo.
RED-first cumprido (9 pins invertidos → 18 falhas medidas → fix → 320 checks verdes).

NÃO RESOLVIDOS no grupo 6 (pins intactos; motivos em geral nos grupos 1/4 acima + este):
demais radicais (rad001/002, rad006-rad015 exceto os citados, rad017/019/022/025/026/027 etc.) —
formas artanh/log de dois radicais ou reduções clássicas cuja prova exige famílias múltiplas ou
substituições estruturais fora da fatia atual; par002 já era PASS; par006 (1/√(a²−x²)) esbarra na
mesma parede de átomos transcendentais de trig014/015; par008 (x·e^{ax}) exige partes paramétricas.
Anti-bloqueio do dono aplicado: parcial medido vale mais que bloqueio.

## ARQUITETURA-INT (arbitragem do dono §3) — grupos 3/4 reconstruídos por mecanismos gerais
Princípio registrado: "o conhecimento matemático deve estar nos MECANISMOS GERAIS, não espalhado
em centenas de regras específicas". Posição do integrador nas camadas do dono (§3): estruturais →
gerais → avançados → VERIFICAÇÃO POR DIFERENCIAÇÃO (oráculo). Nossas correções aterram em:
* MECANISMO GERAL 1 (açúcar definicional): pow(tanh(u),−1) ≡ cosh(u)·sinh(u)^{−1} na normalização
  de entrada (structural_desugar_rule junto à regra de torre) + row_log_ratio vigente (f'/f=log).
  ∫coth = log(sinh); composições escaladas DO DONO pinadas e fechando SEM regra nova:
  ∫3coth(3x)=log(sinh(3x)), ∫cosh(5x)/sinh(5x)=log(sinh(5x))/5.
* MECANISMO GERAL 2 (completudão da família de recíprocos ao quadrado): row_sech_squared passa a
  cobrir as QUATRO bases PartnerFirst {sin,cos,sinh,cosh} numa linha de catálogo; sin/sinh saem em
  forma estrutural −partner/fn (sinais uniformes; oráculo rejeitaria sinal errado). Pernas
  Cos/Cosh byte-idênticas (regressões antigas intactas).
* APOSENTADAS (specificity removida): row_csc_squared, row_cot_squared, row_coth_log — casos
  migrados para os mecanismos acima ou [ADIADO].
* [ADIADO] trig019/BUG-INT-19 (∫cot²): plano de mecanismo geral = passo de IDENTIDADES
  PROPOSITIVAS no proponente (reescritaspir Piragráfica/squared_reciprocal_of já existem na camada
  de PROVA em integ_trigpow.cpp — portá-las para o lado PROPONENTE com linearidade fecha cot² via
  csc²−1). Registrado como próximo passo arquitetural, não casuísmo rápido.
Grupo 4 (piragráfica espelho no PROVADOR) permanece válido: é mecanismo geral de verificação, não
regra por identidade. Grupo 6 pré-arquitetural: gates de ASSUNÇÕES/catalog rows paramétricas —
generalizações de gate, mantidas.
Estado: campaign 321 checks verdes; PASS campanha 244; BUG-INT restantes 42.
