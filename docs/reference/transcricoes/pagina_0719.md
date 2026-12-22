# Bessel Functions
**670** ... **6.528**

**6.528**
$$\int_0^\infty x\, K_{\frac{1}{4}\nu}\left(\frac{x^2}{4}\right) I_{\frac{1}{4}\nu}\left(\frac{x^2}{4}\right) J_\nu(bx)\, dx = K_{\frac{1}{4}\nu}\left(\frac{x^2}{4}\right) I_{\frac{1}{4}\nu}\left(\frac{b^2}{4}\right)$$
$$[b > 0,\quad \nu > -1]$$
MO 183a

**6.529**

1. $$\int_0^\infty x\, J_\nu\left(2\sqrt{ax}\right) K_\nu\left(2\sqrt{ax}\right) J_\nu(bx)\, dx = \frac{1}{2} b^{-2} e^{-\frac{2a}{b}} \qquad [\operatorname{Re} a > 0,\quad b > 0,\quad \operatorname{Re} \nu > -1]$$
ET II 70(23)

2. $$\begin{aligned} \int_0^a x\, J_\lambda(2a)\, I_\lambda(2x)\, J_\mu\left(2\sqrt{a^2 - x^2}\right) I_\mu\left(2\sqrt{a^2 - x^2}\right)\, dx \\ = \frac{a^{2\lambda+2\mu+2}}{2\Gamma(\lambda+1)\Gamma(\mu+1)\Gamma(\lambda+\mu+2)} \\ \times\, {}_1F_4\left(\frac{\lambda+\mu+1}{2};\ \lambda+1,\ \mu+1,\ \lambda+\mu+1,\ \frac{\lambda+\mu+3}{2};\ -a^4\right) \end{aligned}$$
$$[\operatorname{Re} \lambda > -1,\quad \operatorname{Re} \mu > -1]$$
ET II 376(31)

**6.53–6.54 Combinations of Bessel functions and rational functions**

**6.531**

1.$^{10}$ $$\begin{aligned} \int_0^\infty \frac{Y_\nu(bx)}{x+a}\, dx \\ = -\pi\, J_\nu(ab)\cot(\pi\nu)\operatorname{cosec}(\pi\nu) - \pi\, J_{-\nu}(ab)\operatorname{cosec}^2(\pi\nu) + \frac{1}{\nu}\cot\frac{\pi\nu}{2}\ {}_1F_2\left(1;\ \frac{2-\nu}{2},\ \frac{2+\nu}{2};\ -\frac{a^2b^2}{4}\right) \\ + \frac{ab}{\nu^2-1}\ {}_1F_2\left(1;\ \frac{3-\nu}{2},\ \frac{3+\nu}{2};\ -\frac{a^2b^2}{4}\right)\tan\frac{\pi\nu}{2} \end{aligned}$$
$$[\operatorname{Re} \nu < 1,\quad \arg a \neq \pi,\quad b > 0]$$
MC

2. $$\int_0^\infty \frac{Y_\nu(bx)}{x-a}\, dx = \pi\left\{\cot(\nu\pi)\left[Y_\nu(ab) + \mathbf{E}_\nu(ab)\right] + \mathbf{J}_\nu(ab) + 2\left[\cot(\nu\pi)\right]^2\left[\mathbf{J}_\nu(ab) - J_\nu(ab)\right]\right\}$$
$$[b > 0,\quad a > 0,\quad |\operatorname{Re} \nu| < 1]$$
ET II 98(9)

3. $$\int_0^\infty \frac{K_\nu(bx)}{x+a}\, dx = \frac{\pi^2}{2}\left[\operatorname{cosec}(\nu\pi)\right]^2\left[I_\nu(ab) + I_{-\nu}(ab) - e^{-\frac{1}{2}i\nu\pi}\mathbf{J}_\nu(iab) - e^{\frac{1}{2}i\nu\pi}\mathbf{J}_{-\nu}(iab)\right]$$
$$[\operatorname{Re} b > 0,\quad |\arg a| < \pi,\quad |\operatorname{Re} \nu| < 1]$$
ET II 128(5)

**6.532**

1.$^{11}$ $$\int_0^\infty \frac{J_\nu(x)}{x^2+a^2}\, dx = \frac{i}{a}\left[S_{0,\nu}(ia) - e^{-i\nu\pi/2}K_\nu(a)\right] = \frac{1}{a}\left[i\, s_{0,\nu}(ia) + \frac{\pi}{2}\sec\left(\frac{\nu\pi}{2}\right) I_\nu(a)\right]$$
$$[\operatorname{Re} a > 0,\quad \operatorname{Re} \nu > -1]$$
