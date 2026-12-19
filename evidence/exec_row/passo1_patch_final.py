# Patch FINAL passo 1 (§14.3): remoção de row_atan_numeric + row_atan_general APENAS.
# REVERTIDAS com motivo medido (goldens ui c45/repl_corpus 47): row_atan_symbolic (DEC-29),
# row_atan_radical (QUAD-PARAM/2a), row_log_difference (QUAD-PARAM/2b) — permanecem byte-idênticas.
import io

p = 'src/calculus/integrate.cpp'
src = io.open(p, encoding='utf-8').read()


def cut(start_anchor, end_anchor, replacement=''):
    global src
    i = src.index(start_anchor)
    j = src.index(end_anchor, i) + len(end_anchor)
    src = src[:i] + replacement + src[j:]


# A) ScaledQuadratic + scaled_quadratic_denominator + row_atan_numeric (helper exclusivo da perna)
cut("// Denominador lido como par POSITIVO A + B·u²",
    "return primitive;   // atan: sem fábrica pública no núcleo\n}\n\n")

# B) row_atan_general + comentário BUG-INT grupo 1
cut("/* [BUG-INT/campanha grupo 1] Discriminante GERAL irredutível sobre Q",
    '√T irracional confirmado pelo provador de radicais, sem aproximação");\n  return primitive;\n}\n\n')

# C) dispatcher row_atan: pernas removidas saem; ordem restante preservada (symbolic→radical→logdiff→declsq)
old_disp_start = "// Dispatcher da linha atan: a perna NUMÉRICA (discriminante positivo racional) mantém precedência"
i = src.index(old_disp_start)
j = src.index("  return row_atan_declared_square(e, x, options);\n}\n", i) + len(
    "  return row_atan_declared_square(e, x, options);\n}\n")
new_disp = """/* [EXEC-fusao-row §14.3-passo-1] Dispatcher da linha atan PÓS-FUSÃO: as pernas NUMÉRICA
 * (row_atan_numeric, discriminante positivo racional) e GERAL irredutível (row_atan_general,
 * B²−4AC<0) foram REMOVIDAS — medição da auditoria (variante atanfuse) mostrou zero perdas no
 * corpus de 295 DSLs E nas suítes completas (root 25/25 + ui); a via geral assume com formas
 * equivalentes até constante (re-pin provado em evidence/exec_row/equiv_probe.cpp: D(P_new-P_old)=0 +
 * dupla confirmação do oráculo; pins em tests/integration_campaign_test.cpp). As pernas DEC-29
 * (symbolic), QUAD-PARAM/2a (radical) e 2b (log_difference) estiveram também marcadas para fusão
 * mas foram REVERTIDAS com perda REAL medida nos goldens da casa (ui repl_corpus 47 + c45: formas
 * x*x±param sob sinal declarado e recusa condicional dominio_real_nao_provedo da FTC definida) —
 * o corpus de 295 não cobre essas formas (canal REPL/domínio Real ≠ chamada direta da sonda). */
std::optional<Expression> row_atan_declared_square(const Expression& e, const Expression& x,
                                                  const IntegRun& options);
std::optional<Expression> row_atan(const Expression& e, const Expression& x,
                                   const IntegRun& options) {
  if (const auto symbolic = row_atan_symbolic(e, x, options)) return symbolic;
  /* [QUAD-PARAM/2a] Última perna: paramêtro sob raiz, exigindo positive(p) declarado. Fica DEPOIS das
   * duas anteriores para manter byte-idênticos todos os resultados que já saíam por elas. */
  if (const auto atan_row = row_atan_radical(e, x, options)) return atan_row;
  /* [QUAD-PARAM/2b] Irmã logarítmica: u²-q com q>0 declarado. Só depois de todas as pernas anteriores. */
  if (const auto log_row = row_log_difference(e, x, options)) return log_row;
  /* [BUG-INT/campanha grupo 6] SOMA-DE-QUADRADOS paramétrica por ASSUNÇÕES: mesma forma do
   * DEC-29 (A·u²+b² com b simbólico livre de x), porém o gate vem do canal de hipoteses
   * (positive(b) declarado) em vez do gate options-domain — o contrato DEC-29 permanecce intacto
   * na perna antiga (precedência byte-idêntica). MEDIDO antes (evidence/bugint/g6_probe: confirma=1).
   * Com o sinal POSITIVO declarado o ramo atan é o válido (negativo cairia em log/artanh — outra
   * família); sem declaração nada sai (ausência nomeada anterior preservada). */
  return row_atan_declared_square(e, x, options);
}
"""
src = src[:i] + new_disp + src[j:]

# D) comentário do topo do arquivo: referência à rota remota atualizada
src = src.replace("a rota atan de discriminante negativo simbólico (row_atan_symbolic mais abaixo)",
                  "a rota atan de discriminante negativo simbólico (row_atan_symbolic; pós-fusão §14.3 continua vivo)")

io.open(p, 'w', encoding='utf-8', newline='\n').write(src)
print("patch final passo 1 aplicado")