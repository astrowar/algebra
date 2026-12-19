# 400 — Equilíbrio de estrutura (estática)

**Problema.** Junta carregada com peso W = 100 N suspensa por dois cabos:
T1 a 45° (direção (3/5, 4/5), triângulo 3-4-5) e T2 horizontal. Gabarito:
T1 = 125 N (tração), T2 = −75 N (compressão, sinal indica direção oposta
à admitida); resultante das trações = 145.77… N.

**Encadeamento.** `W` como parâmetro; equilíbrio de forças como sistema
linear 2×2 (`solve`); tensões fixadas como bindings a partir do resultado;
verificação componente a componente (`3/5*T1+T2 = 0`, `4/5*T1 = 100`);
magnitude resultante por `numv(sqrt(T1^2+T2^2))`.

**Resultado.** Correto. O sinal negativo de T2 é interpretado fisicamente
(compressão) — o REPL publica o valor assinado, a leitura é do engenheiro.
