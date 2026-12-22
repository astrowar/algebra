# Elliptic Integrals and Functions
**874** ... **8.161**

3. $$\frac{d}{du}\,\wp(u) = -2\sum_{m,n} \frac{1}{(u - 2m\omega_1 - 2n\omega_2)^3},$$
where the summation is made over all integral values of $m$ and $n$.
The series **8.160** 1 and **8.160** 3 converge everywhere except at the poles, that is, at the points $2m\omega_1 + 2n\omega_2$ (where $m$ and $n$ are integers).

4. The function $\wp(u)$ is a *doubly periodic function* and has *one second-order pole* in a period parallelogram.
SI 306

**8.161** The function $\wp(u)$ satisfies the differential equation

1. $$\left[\frac{d\,\wp(u)}{du}\right]^2 = 4\,\wp^3(u) - g_2\,\wp(u) - g_3,$$
SI 142, 310, WH
where

2. $$g_2 = 60\sum_{m,n}^{\prime} (m\omega_1 + n\omega_2)^{-4}; \qquad g_3 = 140\sum_{m,n}^{\prime} (m\omega_1 + n\omega_2)^{-6}$$
WH, SI 310
The functions $g_2$ and $g_3$ are called the *invariants* of the function $\wp(u)$.

**8.162** $$u = \int_{\wp(u)}^{\infty} \frac{dz}{\sqrt{4z^3 - g_2 z - g_3}} = \int_{\wp(u)}^{\infty} \frac{dz}{\sqrt{4\,(z - e_1)(z - e_2)(z - e_3)}},$$
where $e_1$, $e_2$, and $e_3$ are the roots of the equation $4z^3 - g_2 z - g_3 = 0$; that is,
$$e_1 + e_2 + e_3 = 0, \quad e_1 e_2 + e_2 e_3 + e_3 e_1 = -\frac{g_2}{4}, \quad e_1 e_2 e_3 = \frac{g_3}{4}$$
SI 142, 143, 144

**8.163** $\wp(\omega_1) = e_1$, $\wp(\omega_1) + \omega_2 = e_2$, $\wp(\omega_2) = e_3$. Here, it is assumed that if $e_1$, $e_2$, and $e_3$ lie on a straight line in the complex plane, $e_2$ lies between $e_1$ and $e_3$.

**8.164** The number $\Delta = g_2^3 - 27 g_3^2$ is called the *discriminant* of the function $\wp(u)$. If $\Delta > 0$, all roots $e_1$, $e_2$, and $e_3$ of the equation $4z^3 - g_2 z - g_3 = 0$ (where $g_2$ and $g_3$ are real numbers) are *real*. In this case, the roots $e_1$, $e_2$, and $e_3$ are numbered in such a way that $e_1 > e_2 > e_3$.

1. If $\Delta > 0$, then
$$\omega_1 = \int_{e_1}^{\infty} \frac{dz}{\sqrt{4z^3 - g_2 z - g_3}}, \qquad \omega_2 = i \int_{-\infty}^{e_3} \frac{dz}{\sqrt{g_3 + g_2 z - 4z^3}},$$
where $\omega_1$ is real and $\omega_2$ is a purely imaginary number. Here, the values of the radical in the integrand are chosen in such a way that $\omega_1$ and $\frac{\omega_2}{i}$ will be positive.

2. If $\Delta < 0$, the root $e_2$ of the equation $4z^3 - g_2 z - g_3 = 0$ is *real*, and the remaining two roots ($e_1$ and $e_3$) are *complex conjugates*. Suppose that $e_1 = \alpha + i\beta$, and $e_3 = \alpha - i\beta$. In this case, it is convenient to take
$$\omega' = \int_{e_1}^{\infty} \frac{dz}{\sqrt{4z^3 - g_2 z - g_3}} \quad \text{and} \quad \omega'' = \int_{e_3}^{\infty} \frac{dz}{\sqrt{4z^3 - g_2 z - g_3}}$$
as basic semiperiods.

In the first integral, the integration is taken over a path lying entirely in the upper half-plane and in the second over a path lying entirely in the lower half-plane.
SI 151(21, 22)
