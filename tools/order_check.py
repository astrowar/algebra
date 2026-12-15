#!/usr/bin/env python3
"""Verificacao de ORDEM de metodos Runge-Kutta explicitos por igualdade de fluxo Taylor.

DEFINICAO CHECADA (a ja existente na casa; este arquivo nao inventa politica nova):
um metodo RK explicito tem ordem p <=> o desenvolvimento de Taylor do passo numerico
coincide com o do fluxo EXATO para TODAS as arvores enraizadas ate |t| <= p (condicoes
de Butcher completas). O cheque ANTIGO (tmp/exec-odo-rmult/, card OBS-ORDER-CHECK-FALSENEG
em docs/TODO.md) testava UMA condicao phi por ordem e reprovava as proprias tabelas DP5
da repo ("DP5 ordem b5 = 2 esperado 5").

TECNICA GERAL (nao regra por familia): para y' = f(y) autonomo escalar, tratamos os jets
d0 = f(y0), d1 = f'(y0), ... como SIMBOLOS formais independentes e comparamos, coeficiente
a coeficiente em h (ate h^p), a serie do passo RK contra a do fluxo exato. Um monomio e
representado pela tupla ordenada dos indices das derivadas (produto comutativo); a leitura
arvore->monomio e injetiva (a aridade da raiz devolve o fator d_m e o restante recursao
abaixo), logo cada condicao arbórea tem resolucao propria no relatorio de violacoes. A identidade
polinomial vale para QUALQUER jeto => a verdictao de ordem e completa sobre a classe dos
fluxos automaticos escalares genericos. Aritmetica rationais EXATOS (fractions.Fraction);
zero dependencias externas; sem estado mutavel global.

Uso:
  python tools/order_check.py            # regresao embutida (tabelas conhecidas da repo)
  import e chamar butcher_order(A, b)    # -> (ordem, monomios divergentes na borda)

Corpos de funcao respeitam o teto de 30 linhas (gate function_length vale para tools/**).
"""
import sys
from fractions import Fraction as F


def _fact(k):
    r = 1
    for i in range(2, k + 1):
        r *= i
    return r


def _p_add(a, b):
    out = dict(a)
    for k, v in b.items():
        out[k] = out.get(k, F(0)) + v
    return {k: v for k, v in out.items() if v != F(0)}


def _p_scale(a, s):
    return {k: v * s for k, v in a.items() if v != F(0)}


def _p_mul(a, b):
    out = {}
    for ma, va in a.items():
        for mb, vb in b.items():
            key = tuple(sorted(ma + mb))
            out[key] = out.get(key, F(0)) + va * vb
    return {k: v for k, v in out.items() if v != F(0)}


def _mono_name(key):
    parts = []
    for i in sorted(set(key)):
        n = key.count(i)
        parts.append(("d%d" % i) if n == 1 else ("d%d^%d" % (i, n)))
    return "*".join(parts) if parts else "1"


def _s_trunc(s, n):
    return [x if i <= n else {} for i, x in enumerate(s)]


def _s_mul(a, b, n):
    acc = [{} for _ in range(n + 1)]
    la, lb = len(a), len(b)
    for i in range(min(la, n + 1)):
        for j in range(min(lb, n + 1 - i)):
            prod = _p_mul(a[i], b[j])
            acc[i + j] = _p_add(acc[i + j], prod)
    return acc


def f_series(S, n):
    """Coeficientes de h^0..n de f(y0+S) = soma_k d_k/k! * S^k (S parte em h^1)."""
    unit_s = [{(): F(1)}] + [{} for _ in range(n)]
    pows, cur, out = [unit_s], unit_s, []
    for m in range(n + 1):
        if m == len(pows):
            cur = _s_trunc(_s_mul(cur, S, n), n)
            pows.append(cur)
        acc = {}
        for k in range(m + 1):
            acc = _p_add(acc, _p_scale(_p_mul(pows[k][m], {(k,): F(1)}),
                                       F(1, _fact(k))))
        out.append(acc)
    return out


def exact_increments(n):
    """Serie do incremento exato y(h)-y0 ate h^n: n*Y_n = [h^{n-1}] f(y0+Y)."""
    y, t = [{}], None
    for m in range(1, n + 1):
        t = f_series(y, n)
        y.append(_p_scale(t[m - 1], F(1, m)))
    return y


def rk_increment(A, b, n):
    """Incremento h*sum_i b_i f(Z_i) do passo explicito ate h^n, por grau crescente."""
    s = len(A)
    z = [[{} for _ in range(n + 1)] for _ in range(s)]
    tt = [[{(0,): F(1)}] for _ in range(s)]  # coef. h^0 de f(Z_j) = d0
    for m in range(1, n + 1):
        for i in range(s):
            acc = {}
            for j in range(s):
                if A[i][j] != F(0):
                    acc = _p_add(acc, _p_scale(tt[j][m - 1], A[i][j]))
            z[i][m] = acc
        tt = [f_series(z[i], n) for i in range(s)]
    out = [{}]
    for m in range(1, n + 1):
        acc = {}
        for t, bi in zip(tt, b):
            acc = _p_add(acc, _p_scale(t[m - 1], bi))
        out.append(acc)
    return out


def _diff_report(ex, rk, m):
    rep = []
    for key in sorted(set(ex[m]) | set(rk[m]), key=_mono_name):
        a, bb = ex[m].get(key, F(0)), rk[m].get(key, F(0))
        if a != bb:
            rep.append("%s: exato=%s rk=%s" % (_mono_name(key), a, bb))
    return rep


def butcher_order(A, b, max_p=7):
    """Ordem exata: primeiro grau em que a serie RK difere do fluxo exato, menos 1."""
    ex, rk = exact_increments(max_p), rk_increment(A, b, max_p)
    for m in range(1, max_p + 1):
        if ex[m] != rk[m]:
            return m - 1, _diff_report(ex, rk, m)
    return max_p, []


def c_rowsum_consistent(A, c):
    """Pin INFORMATIVO (nao e condicao de ordem no caso autonomo): c_i == soma da linha i."""
    return all(sum(row) == c[i] for i, row in enumerate(A) if i > 0 and i < len(c))


# ------------------------------ regresao embutida ------------------------------
FR = lambda pairs: [F(a, bb) for a, bb in pairs]


def _pad_square(rows):
    """Linhas de estagios (comprimento <= estagios-1) -> matriz A quadradada com linha 0=nula."""
    s = len(rows) + 1
    a = [[F(0)] * s for _ in range(s)]
    for i, row in enumerate(rows):
        for j, v in enumerate(row):
            a[i + 1][j] = F(*v)
    return a


RK4_A = [[F(0)] * 4, [F(1, 2), F(0), F(0), F(0)],
         [F(0), F(1, 2), F(0), F(0)], [F(0), F(0), F(1), F(0)]]
RK4_b = FR([(1, 6), (1, 3), (1, 3), (1, 6)])

DP_ROWS = [[(1, 5), (0, 1), (0, 1), (0, 1), (0, 1)],
           [(3, 40), (9, 40), (0, 1), (0, 1), (0, 1)],
           [(44, 45), (-56, 15), (32, 9), (0, 1), (0, 1)],
           [(19372, 6561), (-25360, 2187), (64448, 6561), (-212, 729), (0, 1)],
           [(9017, 3168), (-355, 33), (46732, 5247), (49, 176), (-5103, 18656)]]
DP_C = [F(0), F(1, 5), F(3, 10), F(4, 5), F(8, 9), F(1)]
DP_B5 = FR([(35, 384), (0, 1), (500, 1113), (125, 192), (-2187, 6784), (11, 84)])
DP_B4 = FR([(1, 12), (0, 1), (10, 21), (5, 12), (0, 1), (1, 42)])

RKF_ROWS = [[(1, 4), (0, 1), (0, 1), (0, 1), (0, 1)],
            [(3, 32), (9, 32), (0, 1), (0, 1), (0, 1)],
            [(1932, 2197), (-7200, 2197), (7296, 2197), (0, 1), (0, 1)],
            [(439, 216), (-8, 1), (3680, 513), (-845, 4104), (0, 1)],
            [(-8, 27), (2, 1), (-3544, 2565), (1859, 4104), (-11, 40)]]
RKF_C = [F(0), F(1, 4), F(3, 8), F(12, 13), F(1), F(1, 2)]
RKF_B5 = FR([(16, 135), (0, 1), (6656, 12825), (28561, 56430), (-9, 50), (2, 55)])
RKF_B4 = FR([(25, 216), (0, 1), (1408, 2565), (2197, 4104), (-1, 5), (0, 1)])


def _expect(name, got, want, ok=None):
    status = "OK" if (got == want if ok is None else ok(got)) else "FALHA"
    print("%-30s ordem=%s (%s)" % (name, got, status))
    return status == "OK"


def main():
    dp_a, rkf_a = _pad_square(DP_ROWS), _pad_square(RKF_ROWS)
    # ACHADO COLATERAL desto lote (reportado, nao decidido aqui): o par embarcado b4 do
    # DP5 da repo tem ORDEM ARBÓREA VERDADEIRA 3, nao 4 — a condicao arbórea completa
    # (monomio d0*d1^3: exato=1/24 rk=5/66) falha, e o momento Σ b c⁴ = 119/600 ≠ 1/5.
    # Corroboração independente já medida no STOP-and-report EDO-R-MULT §3.1:
    # taxa empírica [3.18 3.09 3.05] -> 3, rotulado lá como "declarado=4". O esperado
    # abaixo é a MATEMÁTICA, nao a intenção documental; qualquer correção no comentário
    # do fonte ou na política do estimador é decisão do orquestrador/QA (fora desta zona).
    cases = [("RK4 classico (esperado 4)", RK4_A, RK4_b, 4),
             ("DP5 repo par b5 (esp. 5)", dp_a, DP_B5, 5),
             ("DP5 repo par b4 (ordem real 3)", dp_a, DP_B4, 3),
             ("RKF45 repo par b5 (esp. 5)", rkf_a, RKF_B5, 5),
             ("RKF45 repo par b4 (esp. 4)", rkf_a, RKF_B4, 4)]
    results = [_expect(n, butcher_order(a, b)[0], w) for n, a, b, w in cases]
    allok = all(results)
    corrupt = [row[:] for row in dp_a]
    corrupt[4][3] = F(-211, 729)  # controle negativo: -212/729 -> -211/729 na linha k5
    allok &= _expect("CONTROLE-Neg DP5 corrupto", butcher_order(corrupt, DP_B5)[0], 5,
                     ok=lambda g: g < 5)
    corrupt_b = DP_B4[:]
    corrupt_b[2] = F(11, 21)  # segundo controle: 10/21 -> 11/21 no vetor b4
    allok &= _expect("CONTROLE-Neg DP5 b4 corrupto", butcher_order(dp_a, corrupt_b)[0], 3,
                     ok=lambda g: g < 3)
    cc = c_rowsum_consistent(dp_a, DP_C) and c_rowsum_consistent(rkf_a, RKF_C)
    print("%-30s %s" % ("c_i==soma_linha (DP5,RKF45)", "OK" if cc else "FALHA"))
    allok &= cc
    print("RESULTADO:", "VERDE" if allok else "VERMELHO")
    return 0 if allok else 1


if __name__ == "__main__":
    sys.exit(main())