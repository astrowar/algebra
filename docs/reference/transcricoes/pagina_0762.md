# Bessel, hyperbolic, and exponential functions
**713** ... **6.662**

**6.654** $$\int_0^\infty x^{-\frac{1}{2}} e^{-\frac{\beta^2}{8x} - \alpha x} K_\nu\left(\frac{\beta^2}{8x}\right) dx = \sqrt{4\pi}\, \alpha^{-\frac{1}{2}} K_{2\nu}\left(\beta\sqrt{\alpha}\right)$$ ME 39

**6.655** $$\int_0^\infty x \left(\beta^2 + x^2\right)^{-\frac{1}{2}} \exp\left(-\frac{\alpha^2 \beta}{\beta^2 + x^2}\right) J_\nu\left(\frac{\alpha^2 x}{\beta^2 + x^2}\right) J_\nu(\gamma x)\, dx = \gamma^{-1} e^{-\beta\gamma} J_{2\nu}\left(2\alpha\sqrt{\gamma}\right)$$
$$\left[\operatorname{Re}\beta > 0, \quad \gamma > 0, \quad \operatorname{Re}\nu > -\frac{1}{2}\right]$$ ET II 58(14)

**6.656**

1. $$\int_0^\infty e^{-(\xi - z)\cosh t} J_{2\nu}\left[2(z\xi)^{\frac{1}{2}} \sinh t\right] dt = I_\nu(z) K_\nu(\xi)$$
$$\left[\operatorname{Re}\nu > -\frac{1}{2}, \quad \operatorname{Re}(\xi - z) > 0\right]$$ ET II 98(78)

2. $$\int_0^\infty e^{-(\xi + z)\cosh t} K_{2\nu}\left[2(z\xi)^{\frac{1}{2}} \sinh t\right] dt = \frac{1}{2} K_\nu(z) K_\nu(\xi) \sec(\nu\pi)$$
$$\left[|\operatorname{Re}\nu| < \frac{1}{2}, \quad \operatorname{Re}\left(z^{\frac{1}{2}} + \xi^{\frac{1}{2}}\right)^2 \geq 0\right]$$ ET II 98(79)

**6.66 Combinations of Bessel, hyperbolic, and exponential functions**

**Bessel and hyperbolic functions**

**6.661**

1. $$\int_0^\infty \sinh(ax) K_\nu(bx)\, dx = \frac{\pi}{2} \frac{\operatorname{cosec}\left(\frac{\nu\pi}{2}\right) \sin\left[\nu \arcsin\left(\frac{a}{b}\right)\right]}{\sqrt{b^2 - a^2}}$$
$$[\operatorname{Re} b > |\operatorname{Re} a|, \quad |\operatorname{Re} \nu| < 2]$$ ET II 133(32)

2. $$\int_0^\infty \cosh(ax) K_\nu(bx)\, dx = \frac{\pi \cos\left[\nu \arcsin\left(\frac{a}{b}\right)\right]}{2\sqrt{b^2 - a^2} \cos\left(\frac{\nu\pi}{2}\right)}$$
$$[\operatorname{Re} b > |\operatorname{Re} a|, \quad |\operatorname{Re} \nu| < 1]$$ ET II 134(33)

**6.662** Notation:

$$\ell_1 = \frac{1}{2}\left[\sqrt{(b+c)^2 + a^2} - \sqrt{(b-c)^2 + a^2}\right], \qquad \ell_2 = \frac{1}{2}\left[\sqrt{(b+c)^2 + a^2} + \sqrt{(b-c)^2 + a^2}\right]$$

1.$^{10}$ $$\int_0^\infty \cosh(\beta x) K_0(\alpha x) J_0(\gamma x)\, dx = \frac{\boldsymbol{K}(k)}{\sqrt{u+v}}$$
$$u = \frac{1}{2}\left\{\sqrt{(\alpha^2 + \beta^2 + \gamma^2)^2 - 4\alpha^2\beta^2}\right\} + \alpha^2 - \beta^2 - \gamma^2$$
$$v = \frac{1}{2}\left\{\sqrt{(\alpha^2 + \beta^2 + \gamma^2)^2 - 4\alpha^2\beta^2}\right\} - \alpha^2 + \beta^2 + \gamma^2$$
$$k^2 = v(u+v)^{-1} \qquad [\operatorname{Re}\alpha > |\operatorname{Re}\beta|, \quad \gamma > 0]$$ ET II 15(23)
