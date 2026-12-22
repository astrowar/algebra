# Elliptic Integrals and Functions
**876** ... **8.171**

7. $$\wp(u) = \frac{3g_3}{g_2} - \frac{9g_3}{2g_2}\coth^2\left(u\sqrt{-\frac{9g_3}{2g_2}}\right)$$ SI 148

If $e_1 \neq e_2 = e_3$, then

8. $$\wp(u) = -\frac{3g_3}{2g_2} + \frac{9g_3}{2g_2}\frac{1}{\sin^2\left(u\sqrt{\frac{9g_3}{2g_2}}\right)}$$ SI 149

If $g_2 = g_3 = 0$, then $e_1 = e_2 = e_3 = 0$, and

9. $$\wp(u) = \frac{1}{u^2}$$ SI 149

**8.17 The functions $\zeta(u)$ and $\sigma(u)$**

**8.171** Definitions:

1. $$\zeta(u) = \frac{1}{u} - \int_0^u \left(\wp(z) - \frac{1}{z^2}\right)dz$$ SI 181(45)

2. $$\sigma(u) = u\exp\left\{\int_0^u \left(\wp(z) - \frac{1}{z^2}\right)dz\right\}$$ SI 181(46)

**8.172** Series and infinite-product representation

1. $$\zeta(u) = \frac{1}{u} + \sum_{m,n}'\left(\frac{1}{u - 2m\omega_1 - 2n\omega_2} + \frac{1}{2m\omega_1 + 2n\omega_2} + \frac{u}{(2m\omega_1 - 2n\omega_2)^2}\right)$$ SI 307(8)

2. $$\sigma(u) = u\prod_{mn,}'\left(1 - \frac{u}{2m\omega_1 + 2n\omega_2}\right)\exp\left\{\frac{u}{2m\omega_1 + 2n\omega_2} + \frac{u^2}{2(2m\omega_1 + 2n\omega_2)^2}\right\}$$ SI 308(9)

**8.173**

1. $$\zeta(u) = u - \frac{g_2 u^3}{2^2\cdot 3\cdot 5} - \frac{g_3 u^5}{2^2\cdot 5\cdot 7} - \frac{g_2^2 u^7}{2^4\cdot 3\cdot 5^2\cdot 7} - \frac{3g_2 g_3 u^9}{2^4\cdot 5\cdot 7\cdot 9\cdot 11} - \cdots$$ SI 181(49)

2. $$\sigma(u) = u - \frac{g_2 u^5}{2^4\cdot 3\cdot 5} - \frac{g_3 u^7}{2^3\cdot 3\cdot 5\cdot 7} - \frac{g_2^2 u^9}{2^9\cdot 3^2\cdot 5\cdot 7} - \frac{3g_2 g_3 u^{11}}{2^7\cdot 3^2\cdot 5^2\cdot 7\cdot 11} - \cdots$$ SI 181(49)

**8.174** $$\begin{aligned}\zeta(u) = \frac{\zeta(\omega_1)}{\omega_1}u &+ \frac{\pi}{2\omega_1}\cot\frac{\pi u}{2\omega_1} + \frac{\pi}{2\omega_1}\sum_{n=1}^{\infty}\left\{\cot\left(\frac{\pi u}{2\omega_1} + n\pi\frac{\omega_2}{\omega_1}\right)\right. \\ &\left. + \cot\left(\frac{\pi u}{2\omega_1} - n\pi\frac{\omega_2}{\omega_1}\right)\right\}\end{aligned}$$ MO 154

$$= \frac{\zeta(\omega_1)}{\omega_1}u + \frac{\pi}{2\omega_1}\cot\frac{\pi u}{2\omega_1} + \frac{2\pi}{\omega_1}\sum_{n=1}^{\infty}\frac{q^{2n}}{1 - q^{2n}}\sin\frac{\pi n u}{\omega_1}$$ MO 155

**Functional relations and properties**

**8.175** $$\zeta(u) = -\zeta(-u), \quad \sigma(u) = -\sigma(-u)$$ SI 181

**8.176**

1. $$\zeta(u + 2\omega_1) = \zeta(u) + 2\zeta(\omega_1)$$ SI 184(57)
