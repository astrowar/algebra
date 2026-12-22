# Bessel functions, exponentials, and powers
**705** ... **6.628**

5.$^{10}$
$$\begin{aligned}
\int_0^\infty x^{\nu-\mu+2n} e^{-zx} J_\mu(\alpha x) J_\nu(\rho x)\, dx &= \frac{1}{\sqrt{\pi}} \left(\frac{a}{2}\right)^{\mu-\nu-2n-1} \left(\frac{\rho}{a}\right)^\nu \\
&\quad \times \frac{1}{\Gamma\left(\mu-\nu-n+\frac{1}{2}\right)} \sum_{q=0}^\infty \frac{\Gamma\left(\nu+n+q+\frac{1}{2}\right) \left(\nu-\mu+n+\frac{1}{2}\right)_q}{q!\, \Gamma\left(\nu+q+\frac{1}{2}\right)} \\
&\quad \times a^{-2q} \int_0^{\ell_1/\rho} \frac{dx}{\sqrt{1-x^2}} x^{2\nu+2q} \left(\rho^2+\frac{z^2}{1-x^2}\right)^q
\end{aligned}$$

where $\ell_1 = \frac{1}{2}\left[\sqrt{(a+\rho)^2+z^2} - \sqrt{(a-\rho)^2+z^2}\right] \quad \left[\mu > \nu+2n, \quad n=0,1,\ldots, \quad \nu > -\frac{1}{2}\right]$

**6.627** $$\int_0^\infty \frac{x^{-1/2}}{x+a} e^{-x} K_\nu(x)\, dx = \frac{\pi e^a K_\nu(a)}{\sqrt{a}\cos(\nu\pi)} \qquad \left[|\arg a| < \pi, \quad |\operatorname{Re}\nu| < \frac{1}{2}\right] \qquad \text{ET II 368(29)}$$

**6.628**

1. $$\begin{aligned}
\int_0^\infty e^{-x\cos\beta} J_{-\nu}(x\sin\beta)\, x^\mu\, dx &= \Gamma(\mu-\nu+1) P_\mu^\nu(\cos\beta) \\
&\quad \left[0 < \beta < \frac{\pi}{2}, \quad \operatorname{Re}(\mu-\nu) > -1\right]
\end{aligned}$$
WA 424(3), WH

2. $$\begin{aligned}
\int_0^\infty e^{-x\cos\beta} Y_\nu(x\sin\beta)\, x^\mu\, dx &= -\frac{\sin\mu\pi}{\sin(\mu+\nu)\pi} \frac{\Gamma(\mu-\nu+1)}{\pi} \\
&\quad \times \left[Q_\mu^\nu(\cos\beta+0\cdot i) e^{\frac{1}{2}\nu\pi i} + Q_\mu^\nu(\cos\beta-0\cdot i) e^{-\frac{1}{2}\nu\pi i}\right] \\
&\quad \left[\operatorname{Re}(\mu+\nu) > -1, \quad 0 < \beta < \frac{\pi}{2}\right]
\end{aligned}$$
WA 424(4)

3. $$\int_0^1 e^{\frac{xu}{2}} (1-x)^{2\nu-1} x^{\mu-\nu} J_{\mu-\nu}\left(\frac{i x u}{2}\right) dx = 2^{2(\nu-\mu)} e^{\frac{\pi}{2}(\mu-\nu)i} \frac{\operatorname{B}(2\nu, 2\mu-2\nu+1)}{\Gamma(\mu-\nu+1)} \frac{e^{\frac{u}{2}}}{u^{\nu+\frac{1}{2}}} M_{\nu,\mu}(u)$$
MO 118a

4.$^{8}$ $$\begin{aligned}
\int_0^\infty e^{-x\cosh\alpha} I_\nu(x\sinh\alpha)\, x^\mu\, dx &= \Gamma(\nu+\mu+1) P_\mu^{-\nu}(\cosh\alpha) \\
&\quad \left[\operatorname{Re}(\mu+\nu) > -1, \quad |\operatorname{Im}\alpha| < \frac{1}{2}\pi\right]
\end{aligned}$$
WA 423(1)

5. $$\begin{aligned}
\int_0^\infty e^{-x\cosh\alpha} K_\nu(x\sinh\alpha)\, x^\mu\, dx &= \frac{\sin\mu\pi}{\sin(\nu+\mu)\pi} \Gamma(\mu-\nu+1) Q_\mu^\nu(\cosh\alpha) \\
&\quad \left[\operatorname{Re}(\mu+1) > |\operatorname{Re}\nu|\right]
\end{aligned}$$
WA 423(2)

6. $$\begin{aligned}
\int_0^\infty e^{-x\cosh\alpha} I_\nu(x) x^{\mu-1}\, dx &= \frac{\cos\nu\pi}{\sin(\mu+\nu)\pi} \frac{Q_\mu^{\nu-\frac{1}{2}}(\cosh\alpha)}{\sqrt{\frac{\pi}{2}} (\sinh\alpha)^{\mu-\frac{1}{2}}} \\
&\quad \left[\operatorname{Re}(\mu+\nu) > 0, \quad \operatorname{Re}(\cosh\alpha) > 1\right]
\end{aligned}$$
WA 424(6)

7. $$\begin{aligned}
\int_0^\infty e^{-x\cosh\alpha} K_\nu(x) x^{\mu-1}\, dx &= \sqrt{\frac{\pi}{2}} \Gamma(\mu-\nu)\Gamma(\mu+\nu) \frac{P_{\nu-\frac{1}{2}}^{\frac{1}{2}-\mu}(\cosh\alpha)}{(\sinh\alpha)^{\mu-\frac{1}{2}}} \\
&\quad \left[\operatorname{Re}\mu > |\operatorname{Re}\nu|, \quad \operatorname{Re}(\cosh\alpha) > -1\right]
\end{aligned}$$
WA 424(7)
