# 8–9 Special Functions
**859** ... **8.11**

## 8.1 Elliptic Integrals and Functions
## 8.11 Elliptic integrals

**8.110**

1. Every integral of the form $\int R\left(x, \sqrt{P(x)}\right)\, dx$, where $P(x)$ is a third- or fourth-degree polynomial, can be reduced to a linear combination of integrals leading to elementary functions and the following three integrals:

$$\int \frac{dx}{\sqrt{(1-x^2)(1-k^2x^2)}}, \qquad \int \frac{\sqrt{1-k^2x^2}}{\sqrt{1-x^2}}\, dx, \qquad \int \frac{dx}{(1-nx^2)\sqrt{(1-x^2)(1-k^2x^2)}},$$

which are called respectively *elliptic integrals of the first, second, and third kind in the Legendre normal form*. The results of this reduction for the more frequently encountered integrals are given in **3.13–3.17**. The number $k$ is called the *modulus*\* of these integrals; the number $k' = \sqrt{1-k^2}$ is called the complementary modulus, and the number $n$ is called the parameter of the integral of the third kind.
BY (110.04)

2. By means of the substitution $x = \sin\varphi$, elliptic integrals can be reduced to the normal trigonometric forms

$$\int \frac{d\varphi}{\sqrt{1-k^2\sin^2\varphi}}, \qquad \int \sqrt{1-k^2\sin^2\varphi}\, d\varphi, \qquad \int \frac{d\varphi}{(1-n\sin^2\varphi)\sqrt{1-k^2\sin^2\varphi}}.$$
BY (110.04)

The results of reducing integrals of trigonometric functions to normal form are given in **2.58–2.62**.

3.$^{11}$ Elliptic integrals from 0 to 1 in the **8.110 1** formulation (or from 0 to $\frac{\pi}{2}$ in the **8.110 2** formulation) are called *complete elliptic integrals*.

4.\* Take note that in mathematical software, and elsewhere, the notation for elliptic integrals is often modified by replacing the parameter $k^2$ that is used here with $k$.

**8.111**

Notations:

1. $$\Delta\varphi = \sqrt{1-k^2\sin^2\varphi}; \quad k' = \sqrt{1-k^2}; \quad k^2 < 1$$

\*The quantity $k$ is sometimes called the *module* of the functions.

859
