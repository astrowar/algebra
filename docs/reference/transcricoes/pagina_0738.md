# Powers and Bessel functions of complicated arguments
**689** ... **6.591**

5.8
$$
\int_0^\infty \left[ \prod_{j=1}^{n} J_{\mu_j} (b_n x) \right] \left\{ \cos \left[ \frac{1}{2} \left( \varrho + \sum_j \mu_j - \nu \right) \pi \right] J_\nu(ax) \right.
$$
$$
\left. + \sin \left[ \frac{1}{2} \left( \varrho + \sum_j \mu_j - \nu \right) \pi \right] Y_\nu(ax) \right\} \frac{x^{\varrho-1}}{x^2+k^2} \, dx
$$
$$
= - \left[ \prod_{j=1}^{n} I_{\mu_j} (b_n k) \right] K_\nu(ak) k^{\varrho-2}
$$
$$
\left[ \operatorname{Re} k > 0, \quad a > \sum_j |\operatorname{Re} b_j|, \quad \operatorname{Re} \left( \varrho + \sum_j \mu_j \right) > |\operatorname{Re} \nu| \right] \quad \text{WA 472(9)}
$$

**6.59 Combinations of powers and Bessel functions of more complicated arguments**

**6.591**

1. $$
\int_0^\infty x^{2\nu+\frac{1}{2}} J_{\nu+\frac{1}{2}} \left( \frac{a}{x} \right) K_\nu(bx) \, dx = \sqrt{2\pi} b^{-\nu-1} a^{\nu+\frac{1}{2}} J_{1+2\nu} \left( \sqrt{2ab} \right) K_{1+2\nu} \left( \sqrt{2ab} \right)
$$
$$
[a > 0, \quad \operatorname{Re} b > 0, \quad \operatorname{Re} \nu > -1] \quad \text{ET II 142(35)}
$$

2. $$
\int_0^\infty x^{2\nu+\frac{1}{2}} Y_{\nu+\frac{1}{2}} \left( \frac{a}{x} \right) K_\nu(bx) \, dx = \sqrt{2\pi} b^{-\nu-1} a^{\nu+\frac{1}{2}} Y_{2\nu+1} \left( \sqrt{2ab} \right) K_{2\nu+1} \left( \sqrt{2ab} \right)
$$
$$
[a > 0, \quad \operatorname{Re} b > 0, \quad \operatorname{Re} \nu > -1] \quad \text{ET II 143(41)}
$$

3. $$
\int_0^\infty x^{2\nu+\frac{1}{2}} K_{\nu+\frac{1}{2}} \left( \frac{a}{x} \right) K_\nu(bx) \, dx = \sqrt{2\pi} b^{-\nu-1} a^{\nu+\frac{1}{2}} K_{2\nu+1} \left( e^{\frac{1}{4}i\pi} \sqrt{2ab} \right) K_{2\nu+1} \left( e^{-\frac{1}{4}i\pi} \sqrt{2ab} \right)
$$
$$
[\operatorname{Re} a > 0, \quad \operatorname{Re} b > 0] \quad \text{ET II 146(56)}
$$

4. $$
\int_0^\infty x^{-2\nu+\frac{1}{2}} J_{\nu-\frac{1}{2}} \left( \frac{a}{x} \right) K_\nu(bx) \, dx = \sqrt{2\pi} b^{\nu-1} a^{\frac{1}{2}-\nu} K_{2\nu-1} \left( \sqrt{2ab} \right)
$$
$$
\times \left[ \sin(\nu\pi) J_{2\nu-1} \left( \sqrt{2ab} \right) + \cos(\nu\pi) Y_{2\nu-1} \left( \sqrt{2ab} \right) \right]
$$
$$
[a > 0, \quad \operatorname{Re} b > 0, \quad \operatorname{Re} \nu < 1] \quad \text{ET II 142(34)}
$$

5. $$
\int_0^\infty x^{-2\nu+\frac{1}{2}} Y_{\nu-\frac{1}{2}} \left( \frac{a}{x} \right) K_\nu(bx) \, dx = -\sqrt{\frac{\pi}{2}} b^{\nu-1} a^{\frac{1}{2}-\nu} \sec(\nu\pi) K_{2\nu-1} \left( \sqrt{2ab} \right)
$$
$$
\times \left[ J_{2\nu-1} \left( \sqrt{2ab} \right) - J_{1-2\nu} \left( \sqrt{2ab} \right) \right]
$$
$$
[a > 0, \quad \operatorname{Re} \nu < 1] \quad \text{ET II 143(40)}
$$

6. $$
\int_0^\infty x^{-2\nu+\frac{1}{2}} J_{\frac{1}{2}-\nu} \left( \frac{a}{x} \right) J_\nu(bx) \, dx
$$
$$
= -\frac{1}{2} i \operatorname{cosec}(2\nu\pi) b^{\nu-1} a^{\frac{1}{2}-\nu} \left[ e^{2\nu\pi i} J_{1-2\nu}(u) J_{2\nu-1}(v) - e^{-2\nu\pi i} J_{2\nu-1}(u) J_{1-2\nu}(v) \right]
$$
$$
\left[ u = \left( \frac{1}{2}ab \right)^{\frac{1}{2}} e^{\frac{1}{4}\pi i}, \quad v = \left( \frac{1}{2}ab \right)^{\frac{1}{2}} e^{-\frac{1}{4}\pi i}, \quad a > 0, \quad b > 0, \quad -\frac{1}{2} < \operatorname{Re} \nu < 3 \right] \quad \text{ET II 58(12)}
$$
