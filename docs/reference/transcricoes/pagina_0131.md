# Algebraic Functions
**82** ... **2.201**

3. $$\int \frac{z^m \, dx}{R^n} = \frac{\beta}{(m-2n+1)c} \frac{z^{m-1}}{R^{n-1}} - \frac{(m-n)B}{(m-2n+1)c} \int \frac{z^{m-1} \, dx}{R^n} - \frac{(m-1)A}{(m-2n+1)c} \int \frac{z^{m-2} \, dx}{R^n}$$
LA 147 (1)
$$= \frac{b+2cx}{(n-1)\Delta} \frac{z^m}{R^{n-1}} - \frac{2(m-2n+3)c}{(n-1)\Delta} \int \frac{z^m \, dx}{R^{n-1}} - \frac{Bm}{(n-1)\Delta} \int \frac{z^{m-1} \, dx}{R^{n-1}}$$
LA 148 (3)

4.$^3$ $$\int \frac{dx}{z^m R^n} = -\frac{\beta}{(m-1)A} \frac{1}{z^{m-1}R^{n-1}} - \frac{(m+n-2)B}{(m-1)A} \int \frac{dx}{z^{m-1}R^n} - \frac{(m+2n-3)c}{(m-1)A} \int \frac{dx}{z^{m-2}R^n}$$
LA 148 (7)
$$= \frac{\beta}{2(n-1)A} \frac{1}{z^{m-1}R^{n-1}} - \frac{B}{2A} \int \frac{dx}{z^{m-1}R^n} + \frac{(m+2n-3)\beta^2}{2(n-1)A} \int \frac{dx}{z^m R^{n-1}}$$
LA 148 (8)

For $m = 1$ and $n = 1$
$$\int \frac{dx}{zR} = \frac{\beta}{2A} \ln \frac{z^2}{R} - \frac{B}{2A} \int \frac{dx}{R}$$
For $A = 0$
$$\int \frac{dx}{z^m R^n} = -\frac{\beta}{(m+n-1)B} \frac{1}{z^m R^{n-1}} - \frac{(m+2n-2)c}{(m+n-1)B} \int \frac{dx}{z^{m-1}R^n}$$
LA 148 (9)

## 2.2 Algebraic Functions

### 2.20 Introduction

**2.201** The integrals $\int R\left(x, \left(\frac{\alpha x + \beta}{\gamma x + \delta}\right)^r, \left(\frac{\alpha x + \beta}{\gamma x + \delta}\right)^s, \dots\right) dx$, where $r, s, \dots$ are rational numbers, can be reduced to integrals of rational functions by means of the substitution
$$\frac{\alpha x + \beta}{\gamma x + \delta} = t^m,$$
FI II 57
where $m$ is the common denominator of the fractions $r, s, \dots$.

**2.202** Integrals of the form $\int x^m (a+bx^n)^p \, dx,^*$ where $m, n,$ and $p$ are rational numbers, can be expressed in terms of elementary functions only in the following cases:

(a) When $p$ is an integer; then, this integral takes the form of a sum of the integrals shown in **2.201**;

(b) When $\frac{m+1}{n}$ is an integer: by means of the substitution $x^n = z$, this integral can be transformed to the form $\frac{1}{n} \int (a+bz)^p z^{\frac{m+1}{n}-1} \, dz$, which we considered in **2.201**;

(c) When $\frac{m+1}{n} + p$ is an integer; by means of the same substitution $x^n = z$, this integral can be reduced to an integral of the form $\frac{1}{n} \int \left(\frac{a+bz}{z}\right)^p z^{\frac{m+1}{n}+p-1} \, dz$, considered in **2.201**;

For reduction formulas for integrals of binomial differentials, see **2.110**.

*Translator: The authors term such integrals “integrals of binomial differentials.”
