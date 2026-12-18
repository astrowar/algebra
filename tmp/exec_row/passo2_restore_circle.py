# REVERTIDO do passo 2 (medido): row_sqrt_circle RESTAURADA byte-idêntica ao HEAD.
# Motivo: tests/calculus_pole_audit_test.cpp (alvo math_calculus) pina ∫√(1−x²)dx Closed sob
# domínio Real + FTC definida [0,1] = pi/4 (SQ-CIRCLE) — perda real que a varredura de corpus
# não detecta (mesmo padrão cego do passo 1: canal domínio Real da suíte ≠ chamada da sonda).
import io
import subprocess

head = subprocess.run(['git', 'show', 'HEAD:src/calculus/integrate.cpp'],
                      capture_output=True).stdout.decode('utf-8')
start = head.index("/* [SQ-CIRCLE] Quarto-de-círculo clássico:")
end_anchor = ('"SQ-CIRCLE: √(1−x²) → (x·√(1−x²)+arcsin x)/2; oráculo confirma no topo");\n'
              '  return primitive;\n}\n\n')
end = head.index(end_anchor, start) + len(end_anchor)
block = head[start:end]

p = 'src/calculus/integrate.cpp'
src = io.open(p, encoding='utf-8').read()

# reinserir antes de row_erf_gauss (posição original: entre sqrt_reciprocal e erf)
anchor = "/* [ERF] Linha gaussiana MÔNICA:"
i = src.index(anchor)
nota = ("/* [EXEC-fusao-row §14.3-passo-2 / REVERTIDO-MEDIDO] A perna SQ-CIRCLE estava marcada para\n"
        " * fusão por \"não disparar em nenhum caso do corpus\" — mas a suíte DA CASA a dispara:\n"
        " * tests/calculus_pole_audit_test.cpp (math_calculus) pina ∫√(1−x²)dx Closed sob domínio Real\n"
        " * e a FTC ∫₀¹ = pi/4. Perda real mensurada com ctest raiz ⇒ linha restaurada.\n"
        " */\n")
src = src[:i] + nota + block + src[i:]

# chamada no dispatcher (Pow), posição original: depois de sqrt_recip, antes de expand_fallback
call_site = ("      if (const auto sqrt_recip = row_sqrt_reciprocal_linear(e, x)) return sqrt_recip;"
             "   // [BUG-INT grupo 6]\n")
assert call_site in src
src = src.replace(call_site, call_site +
                  "      if (const auto circle = row_sqrt_circle(e, x, options)) return circle;"
                  "   // [SQ-CIRCLE] √(p−x²) mônico\n")

io.open(p, 'w', encoding='utf-8', newline='\n').write(src)
print("SQ-CIRCLE restaurada")