# Rational Functions
**68** ... **2.110**

$$\int \frac{\varphi(x)}{f(x)} \, dx = \frac{M}{D} + \int \frac{N \, dx}{Q}$$
FI II 49

Here, $M$, $N$, $D$, and $Q$ are rational functions of $x$. Specifically, $D$ is the greatest common divisor of the function $f(x)$ and its derivative $f'(x)$; $Q = \frac{f(x)}{D}$; $M$ is a polynomial of degree no higher than $m-1$, where $m$ is the degree of the polynomial $D$; $N$ is a polynomial of degree no higher than $n-1$, where $n$ is the degree of the polynomial $Q$. The coefficients of the polynomials $M$ and $N$ are determined by equating the coefficients of like powers of $x$ in the following identity:

$$\varphi(x) = M'Q - M(T - Q') + ND$$

where $T = \frac{f'(x)}{D}$ and $M'$ and $Q'$ are the derivatives of the polynomials $M$ and $Q$.

## 2.11–2.13 Forms containing the binomial $a + bx^k$

**2.110** Reduction formulas for $z_k = a + bx^k$ and an explicit expression for the general case.

1. $$\begin{aligned} \int x^n z_k^m \, dx &= \frac{x^{n+1} z_k^m}{km + n + 1} + \frac{amk}{km + n + 1} \int x^n z_k^{m-1} \, dx \\ &= \frac{x^{n+1}}{m+1} \sum_{s=0}^{p} \frac{(ak)^s (m+1)m(m-1)\dots(m-s+1) z_k^{m-s}}{[mk+n+1][(m-1)k+n+1]\dots[(m-s)k+n+1]} \\ &\quad + \frac{(ak)^{p+1} m(m-1)\dots(m-p+1)(m-p)}{[mk+n+1][(m-1)k+n+1]\dots[(m-p)k+n+1]} \int x^n z_k^{m-p-1} \, dx \end{aligned}$$
LA 126(4)

2. $$\int x^n z_k^m \, dx = \frac{-x^{n+1} z_k^{m+1}}{ak(m+1)} + \frac{km + k + n + 1}{ak(m+1)} \int x^n z_k^{m+1} \, dx$$
LA 126 (6)

3. $$\int x^n z_k^m \, dx = \frac{x^{n+1} z_k^m}{n+1} - \frac{bkm}{n+1} \int x^{n+k} z_k^{m-1} \, dx$$

4. $$\int x^n z_k^m \, dx = \frac{x^{n+1-k} z_k^{m+1}}{bk(m+1)} - \frac{n+1-k}{bk(m+1)} \int x^{n-k} z_k^{m+1} \, dx$$
LA 125 (2)

5. $$\int x^n z_k^m \, dx = \frac{x^{n+1-k} z_k^{m+1}}{b(km+n+1)} - \frac{a(n+1-k)}{b(km+n+1)} \int x^{n-k} z_k^m \, dx$$
LA 126 (3)

6. $$\int x^n z_k^m \, dx = \frac{x^{n+1} z_k^{m+1}}{a(n+1)} - \frac{b(km+k+n+1)}{a(n+1)} \int x^{n+k} z_k^m \, dx$$
LA 126 (5)

7.\* $$\int x^n \left(nx^b + c\right)^k \, dx = \frac{n^k}{b} \sum_{i=0}^{k} \frac{(-1)^i k! \, \Gamma\left(\frac{a+1}{b}\right) \left(n^b + \frac{c}{n}\right)^{k-i}}{(k-i)! \, \Gamma\left(\frac{a+1}{b} + i + 1\right)} x^{a+1+ib}$$
$[a, b, k \geq 0 \text{ are all integers}]$

8.\* $$\int x^n z_k^m \, dx = \frac{b^m}{k} \sum_{i=0}^{m} \frac{(-1)^i m! J! \left(x^k + \frac{a}{b}\right)^{m-i} x^{k(J+i+1)}}{(m-i)! (J+i+1)!}$$
$$J = \frac{n+1}{k} - 1 \qquad [a, b, k, m, n \text{ real}, \quad k \neq 0, \quad m \geq 0 \text{ an integer}]$$
