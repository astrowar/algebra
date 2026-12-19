# Patch passo 2 (§14.3): remoção da trinceta morta — row_sqrt_circle, row_fn_param_linear,
# row_log_ratio. Helpers compartilhados (split_reciprocal, proportional_scale_expr) PERMANECEM:
# servem outras rotas (parciais/recíprocas e jacobiana paramétrica da fatia Fn).
import io

p = 'src/calculus/integrate.cpp'
src = io.open(p, encoding='utf-8').read()


def cut(start_anchor, end_anchor, replacement=''):
    global src
    i = src.index(start_anchor)
    j = src.index(end_anchor, i) + len(end_anchor)
    src = src[:i] + replacement + src[j:]


# 1) row_log_ratio (comentário + função)
cut("// Fórmula ∫f'/f = log(f) com f polinomial: cobre ∫dx/x,",
    '"regra f\'/f = log(f): numerador proporcional a d/dx do denominador");\n  return primitive;\n}\n\n')

# 2) chamada do dispatcher (Mul e Pow)
assert src.count("      if (const auto ratio = row_log_ratio(e, x, options)) return ratio;\n") == 2
src = src.replace("      if (const auto ratio = row_log_ratio(e, x, options)) return ratio;\n", "")

# 3) row_sqrt_circle + comentário + chamada
cut("/* [SQ-CIRCLE] Quarto-de-círculo clássico:",
    '"SQ-CIRCLE: √(1−x²) → (x·√(1−x²)+arcsin x)/2; oráculo confirma no topo");\n  return primitive;\n}\n\n')
call = ("      if (const auto circle = row_sqrt_circle(e, x, options)) return circle;"
        "   // [SQ-CIRCLE] √(p−x²) mônico\n")
assert call in src
src = src.replace(call, "")

# 4) row_fn_param_linear + comentário + chamada (+commento-guia do sítio de chamada)
cut("/* [BUG-INT/campanha grupo 6] Jacobiana PARAMÉTRICA para as Fn inteiras do catálogo:",
    '"BUG-INT grupo 6: K(m·x+b) → K-primitiva/m sob jacobiana simbólica constante");\n  return primitive;\n}\n\n')
old_site = """      if (!body) {
        /* [BUG-INT grupo 6] antes da ausência: jacobiana paramétrica simbólica (sin/cos/exp de
         * m·x+b com m livre de x) — MEDIDO antes (evidence/bugint/g6_probe). Saídas existentes intactas. */
        if (const auto prm = row_fn_param_linear(e, x)) return prm;
        if (const auto alone = ibp_alone_row(e, x, depth, trail, options)) return alone;"""
new_site = """      if (!body) {
        if (const auto alone = ibp_alone_row(e, x, depth, trail, options)) return alone;"""
assert old_site in src
src = src.replace(old_site, new_site)

# 5) nota histórica: o comentário de aposentadoria da coth citava row_log_ratio como mecanismo vivo
src = src.replace(
    " * normalização de entrada + row_log_ratio vigente (f'/f = log). Composições escaladas herdam SEM\n"
    " * regra nova (MEDIDO: ∫3coth(3x)=log(sinh(3x)) e ∫cosh(5x)/sinh(5x)=log(sinh(5x))/5 — casos-extra\n"
    " * do dono pinados na suíte). Regra específica aposentada; regressões antigas seguem pinadas. */",
    " * normalização de entrada + row_log_ratio vigente (f'/f = log). Composições escaladas herdam SEM\n"
    " * regra nova (MEDIDO: ∫3coth(3x)=log(sinh(3x)) e ∫cosh(5x)/sinh(5x)=log(sinh(5x))/5 — casos-extra\n"
    " * do dono pinados na suíte). Regra específica aposentada; regressões antigas seguem pinadas.\n"
    " * [EXEC-fusao-row §14.3-passo-2] row_log_ratio foi REMOVIDA na trinceta morta; as composições\n"
    " * acima seguem fechando pelas rotas gerais (medido: âncoras da campanha verdes + corpus 295 sem\n"
    " * perdas — formas byte-idênticas nestes casos). */")

io.open(p, 'w', encoding='utf-8', newline='\n').write(src)
print("trinceta removida")