# Thomson functions
**761** ... **6.871**

**6.867**

1. $$\begin{aligned} \int_0^{\pi/2} &\cos(2\mu x)\, S_{2\mu-1,2\nu}(a\cos x)\, dx \\ &= \frac{\pi 2^{2\mu-3} a^{2\mu} \operatorname{cosec}(2\nu\pi)}{\Gamma(1-\mu-\nu)\,\Gamma(1-\mu+\nu)} \left[ J_{\mu+\nu}\left(\frac{a}{2}\right) Y_{\mu-\nu}\left(\frac{a}{2}\right) - J_{\mu-\nu}\left(\frac{a}{2}\right) Y_{\mu+\nu}\left(\frac{a}{2}\right) \right] \end{aligned}$$
$$[\operatorname{Re}\mu > -2,\quad |\operatorname{Re}\nu| < 1] \quad \text{ET II 388(29)}$$

2. $$\int_0^{\pi/2} \cos[(\mu+1)x]\, s_{\mu,\nu}(a\cos x)\, dx = 2^{\mu-2}\pi\,\Gamma(\varrho)\,\Gamma(\sigma)\, J_\varrho\left(\frac{a}{2}\right) J_\sigma\left(\frac{a}{2}\right)$$
$$2\varrho = \mu+\nu+1,\quad 2\sigma = \mu-\nu+1 \quad [\operatorname{Re}\mu > -2] \quad \text{ET II 386(21)}$$

**6.868**

$$\int_0^{\pi/2} \frac{\cos(2\mu x)}{\cos x}\, S_{2\mu,2\nu}(a\sec x)\, dx = \frac{\pi 2^{2\mu-1}}{a}\, W_{\mu,\nu}\left(a e^{i\frac{\pi}{2}}\right) W_{\mu,\nu}\left(a e^{-i\frac{\pi}{2}}\right)$$
$$[|\arg a| < \pi,\quad \operatorname{Re}\mu < 1] \quad \text{ET II 388(30)}$$

**6.869**

1. $$\int_0^{\infty} x^{1-\mu-\nu} J_\nu(ax)\, S_{\mu,-\mu-2\nu}(x)\, dx = \frac{\sqrt{\pi}\, a^{\nu-1}\, \Gamma(1-\mu-\nu)}{2^{\mu+2\nu}\, \Gamma\left(\nu+\frac{1}{2}\right)}\, (a^2-1)^{\frac{1}{2}(\mu+\nu-1)}\, P_{\mu+\nu}^{\mu+\nu-1}(a)$$
$$[a>1,\quad \operatorname{Re}\nu > -\frac{1}{2},\quad \operatorname{Re}(\mu+\nu) < 1]$$
$$\text{ET II 388(28)}$$

2. $$\begin{aligned} \int_0^{\infty} &x^{-\mu} J_\nu(ax)\, s_{\nu+\mu,-\nu+\mu+1}(x)\, dx \\ &= 2^{\nu-1}\Gamma(\nu) a^{-\nu} (1-a^2)^{\mu} \quad [0<a<1,\quad \operatorname{Re}\mu > -1,\quad -1e < \operatorname{Re}\nu < \tfrac{3}{2}] \\ &= 0 \quad [1<a,\quad \operatorname{Re}\mu > -1,\quad -1 < \operatorname{Re}\nu < \tfrac{3}{2}] \end{aligned}$$
$$\text{ET II 388(28)}$$

3. $$\int_0^{\infty} x\, K_\nu(bx)\, s_{\mu,\frac{1}{2}\nu}(ax^2)\, dx = \frac{1}{4a}\, \Gamma\left(\mu+\frac{1}{2}\nu+1\right) \Gamma\left(\mu-\frac{1}{2}\nu+1\right) S_{-\mu-1,\frac{1}{2}\nu}\left(\frac{b^2}{4a}\right)$$
$$[\operatorname{Re}\mu > \tfrac{1}{2}|\operatorname{Re}\nu| - 2,\quad a>0,\quad \operatorname{Re} b > 0] \quad \text{ET II 151(78)}$$

**6.87 Thomson functions**

**6.871**

1. $$\int_0^{\infty} e^{-\beta x}\, \operatorname{ber} x\, dx = \frac{\left(\sqrt{\beta^4+1}+\beta^2\right)^{1/2}}{\sqrt{2}\,(\beta^4+1)} \quad \text{ME 40}$$

2. $$\int_0^{\infty} e^{-\beta x}\, \operatorname{bei} x\, dx = \frac{\left(\sqrt{\beta^4+1}-\beta^2\right)^{1/2}}{\sqrt{2}\,(\beta^4+1)} \quad \text{ME 40}$$
