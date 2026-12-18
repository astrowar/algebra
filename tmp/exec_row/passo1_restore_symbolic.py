# REVERTIDO #3 (medido): row_atan_symbolic (DEC-29) restaurada — ui/test_regressions_c45.cpp:397-399
# pinam intg(1/(x*x+b^2),x,1,2) sob b!=0: no HEAD a perna DEC-29 fecha a indefinida e a FTC
# publicada sai rotulada dominio_real_nao_provedo; sem ela a recusa vira outro canal (invoke!=OK).
# Ficam removidos de fato APENAS row_atan_numeric e row_atan_general (+helper exclusivo deles).
import io
import subprocess

head = subprocess.run(['git', 'show', 'HEAD:src/calculus/integrate.cpp'],
                      capture_output=True).stdout.decode('utf-8')
start = head.index("std::optional<Expression> row_atan_symbolic")
end_anchor = ('DEC-29: discriminante negativo A·u²+b² → atan(√A·u/b)/(√A·slope·b) sob '
              'nonzero(b)+Real");\n  return primitive;\n}\n\n')
end = head.index(end_anchor, start) + len(end_anchor)
block = head[start:end]

p = 'src/calculus/integrate.cpp'
src = io.open(p, encoding='utf-8').read()

# insere a perna DEC-29 logo após o fim de read_symbolic_square_den (antes do bloco QUAD-PARAM/2a)
anchor = "/* [EXEC-fusao-row §14.3-passo-1 / REVERTIDO-MEDIDO] A perna QUAD-PARAM/2a"
nota_antiga_end = src.index(" */\n", src.index(anchor)) + len(" */\n")
nota = ("\n/* [EXEC-fusao-row §14.3-passo-1 / REVERTIDO-MEDIDO #3] A perna DEC-29 ORIGINALMENTE marcada\n"
        " * para fusão FOI RESTAURADA: ui/tests/test_regressions_c45.cpp (linhas ~397) pinam\n"
        " * intg(1/(x*x+b^2),x,1,2) sob b!=0 — no HEAD a indefinida fecha pela rota DEC-29 e a FTC\n"
        " * definida publica a premissa como dominio_real_nao_provedo; sem esta perna o resultado cai em\n"
        " * outro canal de recusa (regressão mensurada com ctest do adapter). */\n")
src = src[:nota_antiga_end] + nota + "\n" + block + src[nota_antiga_end:]

# dispatcher: DEC-29 volta antes da perna 2a (precedência HEAD: numeric→symbolic→radical→logdiff→general→declsq;
# removidas numeric/general ⇒ symbolic→radical→logdiff→declsq)
old = """std::optional<Expression> row_atan(const Expression& e, const Expression& x,
                                   const IntegRun& options) {
  /* [QUAD-PARAM/2a] REVERTIDA-MEDIDA: única rota p/ parâmetro NÃO-quadrado sob u·u (x*x+a);"""
new = """std::optional<Expression> row_atan(const Expression& e, const Expression& x,
                                   const IntegRun& options) {
  /* [DEC-29] REVERTIDA-MEDIDA: gate Real+nonzero(b) para soma-de-quadrados simbólica; goldens
   * ui c45 dependem desta rota (recusa condicional publicada na FTC definida). */
  if (const auto symbolic = row_atan_symbolic(e, x, options)) return symbolic;
  /* [QUAD-PARAM/2a] REVERTIDA-MEDIDA: única rota p/ parâmetro NÃO-quadrado sob u·u (x*x+a);"""
assert old in src
src = src.replace(old, new)

src = src.replace(" * pinadas em c45). Removidos de fato apenas numeric/symbolic/general — zero perdas medidos\n"
                  " * nos 295 + suítes completas (root/ui).\n",
                  " * pinadas em c45), assim como a perna DEC-29 (symbolic, logo abaixo): goldens ui\n"
                  " * c45 pinam sua recusa condicional publicada. Removidos de fato APENAS numeric e\n"
                  " * general — zero perdas medidos nos 295 + suítes completas (root/ui).\n")

io.open(p, 'w', encoding='utf-8', newline='\n').write(src)
print("DEC-29 restaurada")