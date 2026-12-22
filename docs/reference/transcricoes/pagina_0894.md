# Parabolic cylinder and Bessel functions
**845** ... **7.752**

4. $$\int_0^\infty x^{2\rho-1} \cos(ax) e^{\frac{x^2}{4}}\, D_{2\nu}(x)\, dx = \frac{2^{\rho-\nu-2}}{\Gamma(-2\nu)}\, G^{22}_{23}\left( \frac{a^2}{2} \;\middle|\; \begin{matrix} \frac{1}{2}-\rho,\; 1-\rho \\ -\rho-\nu,\; 0,\; \frac{1}{2} \end{matrix} \right)$$
$$\left[a > 0,\quad \operatorname{Re}\rho > 0,\quad \operatorname{Re}(\rho+\nu) < \tfrac{1}{2}\right]$$
ET II 396(11)

**7.743** $$\int_0^{\pi/2} (\cos x)^{-\mu-2} (\sin x)^{-\nu}\, D_\nu(a\sin x)\, D_\mu(a\cos x)\, dx = -\left(\tfrac{1}{2}\pi\right)^{1/2} (1+\mu)^{-1}\, D_{\mu+\nu+1}(a)$$
$$[\operatorname{Re}\nu < 1,\quad \operatorname{Re}\mu < -1]$$
ET II 397(19)

**7.744**

1. $$\begin{aligned} \int_0^\infty \sin(bx) &\left[ D_{-\nu-\frac{1}{2}}\left(\sqrt{2x}\right) - D_{-\nu-\frac{1}{2}}\left(-\sqrt{2x}\right) \right] D_{\nu-\frac{1}{2}}\left(\sqrt{2x}\right)\, dx \\ &= -\sqrt{2\pi}\, \sin\left[\left(\tfrac{1}{4}+\tfrac{1}{2}\nu\right)\pi\right] b^{-\nu-\frac{1}{2}}\, \frac{\left(1+\sqrt{1+b^2}\right)^\nu}{\sqrt{1+b^2}} \end{aligned}$$
$$[b > 0]$$
ET I 115(4)

2. $$\begin{aligned} \int_0^\infty \cos(bx) &\left[ D_{-2\nu-\frac{1}{2}}\left(\sqrt{2x}\right) + D_{-2\nu-\frac{1}{2}}\left(-\sqrt{2x}\right) \right] D_{2\nu-\frac{1}{2}}\left(\sqrt{2x}\right)\, dx \\ &= -\frac{\sqrt{\pi}\, \sin\left[\left(\nu-\tfrac{1}{4}\right)\pi\right] \left(1+\sqrt{1+b^2}\right)^{2\nu}}{\sqrt{1+b^2}\, b^{2\nu+\frac{1}{2}}} \end{aligned}$$
$$[b > 0]$$
ET I 60(3)

**7.75 Combinations of parabolic cylinder and Bessel functions**

**7.751**

1. $$\int_0^\infty \left[D_n(ax)\right]^2 J_1(xy)\, dx = (-1)^{n-1} y^{-1} \left[D_n\left(\frac{y}{a}\right)\right]^2 \qquad [y > 0]$$
ET II 20(24)

2. $$\int_0^\infty J_0(xy)\, D_n(ax)\, D_{n+1}(ax)\, dx = (-1)^n y^{-1}\, D_n\left(\frac{y}{a}\right) D_{n+1}\left(\frac{y}{a}\right)$$
$$\left[y > 0,\quad |\arg a| < \tfrac{1}{4}\pi\right]$$
ET II 17(42)

3. $$\int_0^\infty J_0(xy)\, D_\nu(x)\, D_{\nu+1}(x)\, dx = 2^{-1} y^{-1} \left[D_\nu(-y)\, D_{\nu+1}(y) - D_{\nu+1}(-y)\, D_\nu(y)\right]$$
ET II 397(17)a

**7.752**

1. $$\int_0^\infty x^\nu e^{-\frac{1}{4}x^2}\, D_{2\nu-1}(x)\, J_\nu(xy)\, dx = -\frac{1}{2}\sec(\nu\pi)\, y^{\nu-1} e^{-\frac{1}{4}y^2} \left[D_{2\nu-1}(y) - D_{2\nu-1}(-y)\right]$$
$$\left[y > 0,\quad \operatorname{Re}\nu > -\tfrac{1}{2}\right]$$
ET II 76(1), MO 183

2. $$\int_0^\infty x^\nu e^{\frac{1}{4}x^2}\, D_{2\nu-1}(x)\, J_\nu(xy)\, dx = 2^{\frac{1}{2}-\nu}\pi \sin(\nu\pi)\, y^{-\nu}\, \Gamma(2\nu)\, e^{\frac{1}{4}y^2}\, K_\nu\left(\tfrac{1}{4}y^2\right)$$
$$\left[y > 0,\quad -\tfrac{1}{2} < \operatorname{Re}\nu < \tfrac{1}{2}\right]$$
ET II 77(4)

3. $$\int_0^\infty x^{\nu+1} e^{-\frac{1}{4}x^2}\, D_{2\nu}(x)\, J_\nu(xy)\, dx = \frac{1}{2}\sec(\nu\pi)\, y^{\nu-1} e^{-\frac{1}{4}y^2} \left[D_{2\nu+1}(y) - D_{2\nu+1}(-y)\right]$$
$$\left[y > 0,\quad \operatorname{Re}\nu > -1\right]$$
ET II 78(13)
