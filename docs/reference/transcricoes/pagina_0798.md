# Integration of Bessel functions
**749** ... **6.792**

2. $$\begin{aligned} \int_0^\infty x^\nu\,[1-\Phi(ax)]\,J_\nu(bx)\,dx &= \sqrt{\frac{2}{\pi}}\;\frac{a^{\frac12-\nu}\,\Gamma\left(\nu+\frac12\right)}{b^{3/2}\,\Gamma\left(\nu+\frac32\right)}\;\exp\left(-\frac{b^2}{8a^2}\right)\;M_{\frac12\nu-\frac14,\,\frac12\nu+\frac14}\left(\frac{b^2}{4a^2}\right) \\ &\quad \left[\,|\arg a| < \frac{\pi}{4},\quad \operatorname{Re}\nu > -\frac12,\quad b>0\,\right] \end{aligned}$$

ET II 92(23)

**6.785** $$\begin{aligned} \int_0^\infty \frac{\exp\left(\frac{a^2}{2x}-x\right)}{x}\;\left[1-\Phi\left(\frac{a}{\sqrt{2x}}\right)\right]K_\nu(x)\,dx &= \frac{\pi^{5/2}}{4}\,\sec(\nu\pi)\,\left\{[J_\nu(a)]^2+[Y_\nu(a)]^2\right\} \\ &\quad \left[\operatorname{Re}a>0,\quad |\operatorname{Re}\nu|<\frac12\right] \end{aligned}$$

ET II 370(46)

**6.786** $$\begin{aligned} \int_0^\infty x^{\nu-2\mu+2n+2}\,e^{x^2}\,\Gamma\left(\mu,x^2\right)\,Y_\nu(bx)\,dx \\ &= (-1)^n\,\frac{\Gamma\left(\frac32-\mu+\nu+n\right)\Gamma\left(\frac32-\mu+n\right)}{b\,\Gamma(1-\mu)}\;\exp\left(\frac{b^2}{8}\right)\;W_{\mu-\frac12\nu-n-1,\,\frac12\nu}\left(\frac{b^2}{4}\right) \\ &\quad \left[n \text{ is an integer},\quad b>0,\quad \operatorname{Re}(\nu-\mu+n) > -\frac32,\quad \operatorname{Re}(-\mu+n) > -\frac32,\quad \operatorname{Re}\nu < \frac12-2n\right] \end{aligned}$$

ET II 108(2)

**6.787** $$\begin{aligned} \int_0^\infty \frac{x^{\nu+2n-\frac12}}{\operatorname{B}(a+x,\,a-x)}\,J_\nu(bx)\,dx &= 0 \\ &\quad \left[\pi \le b < \infty,\quad -1 < \operatorname{Re}\nu < 2a-2n-\frac72\right] \end{aligned}$$

ET II 92(21)

**6.79 Integration of Bessel functions with respect to the order**

**6.791**

1. $$\int_{-\infty}^\infty K_{ix+iy}(a)\,K_{ix+iz}(b)\,dx = \pi\,K_{iy-iz}(a+b) \qquad \left[|\arg a|+|\arg b| < \pi\right]$$

ET II 382(21)

2. $$\int_{-\infty}^\infty J_{\nu-x}(a)\,J_{\mu+x}(a)\,dx = J_{\mu+\nu}(2a) \qquad \left[\operatorname{Re}(\mu+\nu) > 1\right]$$

ET II 379(1)

3. $$\begin{aligned} \int_{-\infty}^\infty J_{\kappa+x}(a)\,J_{\lambda-x}(a)\,J_{\mu+x}(a)\,J_{\nu-x}(a)\,dx \\ &= \frac{\Gamma(\kappa+\lambda+\mu+\nu+1)}{\Gamma(\kappa+\lambda+1)\,\Gamma(\lambda+\mu+1)\,\Gamma(\mu+\nu+1)\,\Gamma(\nu+\kappa+1)} \\ &\quad \times\; {}_4F_5\left(\frac{\kappa+\lambda+\mu+\nu+1}{2},\,\frac{\kappa+\lambda+\mu+\nu+1}{2},\,\frac{\kappa+\lambda+\mu+\nu}{2}+1,\,\frac{\kappa+\lambda+\mu+\nu}{2}+1;\right. \\ &\qquad \left.\kappa+\lambda+\mu+\nu+1,\,\kappa+\lambda+1,\,\lambda+\mu+1,\,\mu+\nu+1,\,\nu+\kappa+1;\,-4a^2\right) \\ &\quad \left[\operatorname{Re}(\kappa+\lambda+\mu+\nu) > -1\right] \end{aligned}$$

ET II 379(3)

**6.792**

1. $$\begin{aligned} \int_{-\infty}^\infty e^{\pi x}\,K_{ix+iy}(a)\,K_{ix+iz}(b)\,dx &= \pi e^{-\pi z}\,K_{i(y-z)}(a-b) \\ &\quad \left[a > b > 0\right] \end{aligned}$$

ET II 382(22)
