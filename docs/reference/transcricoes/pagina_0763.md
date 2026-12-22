# Bessel Functions
**714** ... **6.663**

alternatively, with $a = \gamma$, $b = \beta$, $c = \alpha$,

$$\int_0^\infty \cosh(bx)\, K_0(cx)\, J_0(ax)\, dx = \frac{\boldsymbol{K}(k)}{\sqrt{\ell_2^2 - \ell_1^2}}$$

$$k^2 = \frac{\ell_2^2 - c^2}{\ell_2^2 - \ell_1^2}, \qquad [\operatorname{Re} c > |\operatorname{Re} b|, \quad a > 0]$$

2.$^{10}$ $$\int_0^\infty \sinh(\beta x)\, K_1(\alpha x)\, J_0(\gamma x)\, dx = a^{-1} \left[ u\, \boldsymbol{E}(k) - \boldsymbol{K}(k)\, \boldsymbol{E}(u) + \frac{\boldsymbol{K}(k)\, \operatorname{sn} u\, \operatorname{dn} u}{\operatorname{cn} u} \right]$$

$$\operatorname{cn}^2 u = 2\gamma^2 \left\{ \left[ (\alpha^2 + \beta^2 + \gamma^2)^2 - 4\alpha^2\beta^2 \right]^{\frac{1}{2}} - \alpha^2 + \beta^2 + \gamma^2 \right\}^{-1}$$

$$k^2 = \frac{1}{2} \left\{ 1 - (\alpha^2 - \beta^2 - \gamma^2) \left[ (\alpha^2 + \beta^2 + \gamma^2)^2 - 4\alpha^2\beta^2 \right]^{-\frac{1}{2}} \right\}$$

$$[\operatorname{Re} \alpha > |\operatorname{Re} \beta|, \quad \gamma > 0]$$

ET II 15(24)

alternatively, with $a = \gamma$, $b = \beta$, $c = \alpha$,

$$\int_0^\infty \sinh(bx)\, K_1(cx)\, J_0(ax)\, dx = c^{-1} \left[ u\, \boldsymbol{E}(k) - \boldsymbol{K}(k)\, \boldsymbol{E}(u) + \frac{\boldsymbol{K}(k)\, \operatorname{sn} u\, \operatorname{dn} u}{\operatorname{cn} u} \right]$$

$$\operatorname{cn}^2 u = \frac{a^2}{\ell_2^2 - c^2}, \quad k^2 = \frac{\ell_2^2 - c^2}{\ell_2^2 - \ell_1^2} \qquad [\operatorname{Re} c > |\operatorname{Re} b|, \quad a > 0]$$

**6.663**

1. $$\int_0^\infty K_{\nu\pm\mu}(2z \cosh t) \cosh\left[ (\mu \mp \nu)\, t \right]\, dt = \frac{1}{2}\, K_\mu(z)\, K_\nu(z)$$

$$[\operatorname{Re} z > 0] \qquad \text{WA 484(1), EH II 54(39)}$$

2. $$\int_0^\infty Y_{\mu+\nu}(2z \cosh t) \cosh[(\mu - \nu)t]\, dt = \frac{\pi}{4}\left[ J_\mu(z)\, J_\nu(z) - Y_\mu(z)\, Y_\nu(z) \right]$$

$$[z > 0] \qquad \text{EH II 96(64)}$$

3. $$\int_0^\infty J_{\mu+\nu}(2z \cosh t) \cosh[(\mu - \nu)t]\, dt = -\frac{\pi}{4}\left[ J_\mu(z)\, Y_\nu(z) + J_\nu(z)\, Y_\mu(z) \right]$$

$$[z > 0] \qquad \text{EH II 97(65)}$$

4. $$\int_0^\infty J_{\mu+\nu}(2z \sinh t) \cosh[(\mu - \nu)t]\, dt = \frac{1}{2}\left[ I_\nu(z)\, K_\mu(z) + I_\mu(z)\, K_\nu(z) \right]$$

$$[\operatorname{Re}(\nu+\mu) > -1, \quad |\operatorname{Re}(\mu-\nu)| < \tfrac{3}{2}, \quad z > 0] \qquad \text{EH II 97(71)}$$

5. $$\int_0^\infty J_{\mu+\nu}(2z \sinh t) \sinh[(\mu - \nu)t]\, dt = \frac{1}{2}\left[ I_\nu(z)\, K_\mu(z) - I_\mu(z)\, K_\nu(z) \right]$$

$$[\operatorname{Re}(\nu+\mu) > -1, \quad |\operatorname{Re}(\mu-\nu)| < \tfrac{3}{2}, \quad z > 0] \qquad \text{EH II 97(72)}$$

**6.664**

1. $$\int_0^\infty J_0(2z \sinh t) \sinh(2\nu t)\, dt = \frac{\sin(\nu\pi)}{\pi}\left[ K_\nu(z) \right]^2 \qquad [|\operatorname{Re}\nu| < \tfrac{3}{4}, \quad z > 0] \qquad \text{EH II 97(69)}$$
