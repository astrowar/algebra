# REVERTIDO ampliado (medido nos goldens da casa): restaurar row_atan_radical (2a, já reinserida)
# E row_log_difference (2b) + cadeia de apoio + dispatcher enxuto row_atan(radical→logdiff→declsq).
# Ficam REMOVIDOS de fato: row_atan_numeric, row_atan_symbolic, row_atan_general
# (+ scaled_quadratic_denominator/ScaledQuadratic/canonical..., sem uso残留 após esta patch).
import io
import subprocess

head = subprocess.run(['git', 'show', 'HEAD:src/calculus/integrate.cpp'],
                      capture_output=True).stdout.decode('utf-8')


def head_slice(start_anchor, end_anchor):
    i = head.index(start_anchor)
    j = head.index(end_anchor, i) + len(end_anchor)
    return head[i:j]


# 2b: comentário da família + LogDifferenceDen + reader + row_log_difference (contíguos em HEAD,
# exceto que assumption_declares_negative vive no meio — extrair em duas metades)
half_a = head_slice("/* [QUAD-PARAM/2b] Familia LOG",
                    "bool assumption_declares_negative")
# (só o comentário pré-detector; a metade funcional começa no struct)
half_b = head_slice("struct LogDifferenceDen {",
                    'pelo oráculo (provador de radicais). Sem declaração de sinal a linha não sai.");\n'
                    '  return primitive;\n}\n\n')
half_c = head_slice("/* Escala padrão da família log:",
                    "return make_mul({rational(1, 2), make_pow(q, rational(-1, 2))});\n}\n\n")

p = 'src/calculus/integrate.cpp'
src = io.open(p, encoding='utf-8').read()

# 1) comentário da família 2b volta antes do detector de sinal
anchor_det = ("// Detector de declaração explícita 'expr < 0' no canal de hipóteses")
i = src.index(anchor_det)
src = src[:i] + half_a.rstrip('\n') + "\n\n" + src[i:]

# 2) cadeia log-difference depois do detector (ordem original: detector primeiro)
anchor_after_det = ("  return false;\n}\n")
i = src.index(anchor_after_det, src.index(anchor_det)) + len(anchor_after_det)
src = src[:i] + "\n" + half_c + "\n" + half_b + src[i:]

# 3) dispatcher enxuto: row_atan(radical → logdiff → declsq) no lugar da chamada direta
old_call = "if (const auto atan_row = row_atan_declared_square(e, x, options)) return atan_row;"
assert src.count(old_call) == 2
new_call = "if (const auto atan_row = row_atan(e, x, options)) return atan_row;"
src = src.replace(old_call, new_call)

disp_anchor = ("/* [BUG-INT/campanha grupo 6 / EXEC-fusao-row §14.3-passo-1]")
i = src.index(disp_anchor)
dispatcher = """/* [EXEC-fusao-row §14.3-passo-1] Dispatcher da linha atan PÓS-FUSÃO: pernas removidas numeric/
 * symbolic/general (zero perdas medidos no corpus de 295 + suítes completas); permanecem as pernas
 * com perda real medida nos goldens da casa (revertidas) e a perna de limitationação de sinal. */
std::optional<Expression> row_atan_declared_square(const Expression& e, const Expression& x,
                                                  const IntegRun& options);
std::optional<Expression> row_atan(const Expression& e, const Expression& x,
                                   const IntegRun& options) {
  /* [QUAD-PARAM/2a] REVERTIDA-MEDIDA: única rota p/ parâmetro NÃO-quadrado sob u·u (x*x+a);
   * goldens ui 47/c45 dependem dela (ver nota acima da definição). */
  if (const auto atan_row = row_atan_radical(e, x, options)) return atan_row;
  /* [QUAD-PARAM/2b] REVERTIDA-MEDIDA: família log u²−q com sinal declarado; goldens ui c45
   * pinam as formas log(pow(q,-1/2)). */
  if (const auto log_row = row_log_difference(e, x, options)) return log_row;
  return row_atan_declared_square(e, x, options);
}

"""
src = src[:i] + dispatcher + src[i:]

# 4) atualiza a nota REVERTIDO da 2a para refletir o escopo final
src = src.replace(
    " * ctest do adapter). O resto da família (numeric/symbolic/log_difference/general) seguiu\n"
    " * removido com zero perdas medidos nos 295 + suítes completas.\n",
    " * ctest do adapter). A irmã log (QUAD-PARAM/2b) foi REVERTIDA pelo mesmo motivo (formas log\n"
    " * pinadas em c45). Removidos de fato apenas numeric/symbolic/general — zero perdas medidos\n"
    " * nos 295 + suítes completas (root/ui).\n")

io.open(p, 'w', encoding='utf-8', newline='\n').write(src)
print("patch ok")