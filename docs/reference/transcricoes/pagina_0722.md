# Bessel functions and rational functions
**673** ... **6.544**

3.$^8$ $$\begin{aligned} \int_0^\infty \frac{x^{\alpha-1}}{(x^2+z^2)^\rho} J_\mu(cx)\, J_\nu(cx)\, dx &= \frac{1}{2} \left(\frac{c}{2}\right)^{2\rho-\alpha} \\ &\quad \times \Gamma\left[ \begin{matrix} (\mu+\nu+\alpha)/2-\rho,\ 1+2\rho-\alpha \\ (\mu-\nu-\alpha)/2+\rho+1,\ (\mu+\nu-\alpha)/2+\rho+1,\ (\nu-\mu-\alpha)/2+\rho+1 \end{matrix} \right] \\ &\quad \times {}_3F_4\biggl( \frac{1-\alpha}{2}+\rho,\ 1-\frac{\alpha}{2}+\rho,\ \rho;\ \rho+1-\frac{\mu+\nu+\alpha}{2},\ \rho+1+\frac{\mu-\nu-\alpha}{2}, \\ &\quad\quad \rho+1+\frac{\mu+\nu-\alpha}{2},\ \rho+1+\frac{\nu-\mu-\alpha}{2};\ c^2 z^2 \biggr) + \frac{z^{\alpha-2\rho}}{2} \left(\frac{cz}{2}\right)^{\mu+\nu}, \\ &\quad \Gamma\left[ \begin{matrix} \rho-(\alpha+\mu+\nu)/2,\ (\alpha+\mu+\nu)/2 \\ \rho,\ \mu+1,\ \nu+1 \end{matrix} \right] {}_3F_4\biggl( \frac{1+\mu+\nu}{2},\ 1+\frac{\mu+\nu}{2} \\ &\quad\quad \frac{\alpha+\mu+\nu}{2};\ 1-\rho+\frac{\alpha+\mu+\nu}{2},\ \mu+1,\ \nu+1,\ \mu+\nu+1;\ c^2 z^2 \biggr) \\ &\quad \left[ \Gamma\left[ \begin{matrix} a_1,\ldots,a_p \\ b_1,\ldots,b_q \end{matrix} \right] = \frac{\Gamma(a_1)\ldots\Gamma(a_p)}{\Gamma(b_1)\ldots\Gamma(b_q)}, \quad c>0, \quad \operatorname{Re} z>0, \quad \operatorname{Re}(\alpha+\mu+\nu)>0;\ \ \operatorname{Re}(\alpha-2\rho)>1 \right] \end{aligned}$$

**6.542** $$\int_0^\infty \frac{J_\nu(ax)\, Y_\nu(bx) - J_\nu(bx)\, Y_\nu(ax)}{x\, \{[J_\nu(bx)]^2 + [Y_\nu(bx)]^2\}}\, dx = -\frac{\pi}{2} \left(\frac{b}{a}\right)^\nu \qquad [0<b<a]$$ ET II 352(16)

**6.543** $$\begin{aligned} \int_0^\infty J_\mu(bx) \left\{ \cos\left[\frac{1}{2}(\nu-\mu)\pi\right] J_\nu(ax) - \sin\left[\frac{1}{2}(\nu-\mu)\pi\right] Y_\nu(ax) \right\} \frac{x\, dx}{x^2+r^2} &= I_\mu(br)\, K_\nu(ar) \\ &\quad [\operatorname{Re} r>0,\quad a\geq b>0,\quad \operatorname{Re}\mu>|\operatorname{Re}\nu|-2] \end{aligned}$$

**6.544**

1. $$\begin{aligned} \int_0^\infty J_\nu\left(\frac{a}{x}\right) Y_\nu\left(\frac{x}{b}\right) \frac{dx}{x^2} &= -\frac{1}{a} \left[ \frac{2}{\pi} K_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}}\right) - Y_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}}\right) \right] \\ &\quad [a>0,\quad b>0,\quad |\operatorname{Re}\nu|<\tfrac{1}{2}] \end{aligned}$$ EI II 357(47)

2. $$\begin{aligned} \int_0^\infty J_\nu\left(\frac{a}{x}\right) J_\nu\left(\frac{x}{b}\right) \frac{dx}{x^2} &= \frac{1}{a} J_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}}\right) \\ &\quad [a>0,\quad b>0,\quad \operatorname{Re}\nu>-\tfrac{1}{2}] \end{aligned}$$ ET II 57(10)

3. $$\begin{aligned} \int_0^\infty J_\nu\left(\frac{a}{x}\right) K_\nu\left(\frac{x}{b}\right) \frac{dx}{x^2} &= \frac{1}{a} e^{\frac{1}{2} i\nu\pi} K_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}} e^{\frac{1}{4} i\pi}\right) + \frac{1}{a} e^{-\frac{1}{2} i\nu\pi} K_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}} e^{-\frac{1}{4} i\pi}\right) \\ &\quad [\operatorname{Re} b>0,\quad a>0,\quad |\operatorname{Re}\nu|<\tfrac{1}{2}] \end{aligned}$$ ET II 142(32)

4. $$\begin{aligned} \int_0^\infty Y_\nu\left(\frac{a}{x}\right) J_\nu\left(\frac{x}{b}\right) \frac{dx}{x^2} &= \frac{2}{a\pi} \left[ K_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}}\right) + \frac{\pi}{2} Y_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}}\right) \right] \\ &\quad [a>0,\quad b>0,\quad |\operatorname{Re}\nu|<\tfrac{1}{2}] \end{aligned}$$ ET II 62(38)

5. $$\begin{aligned} \int_0^\infty Y_\nu\left(\frac{a}{x}\right) K_\nu\left(\frac{x}{b}\right) \frac{dx}{x^2} &= \frac{4}{a} \left[ e^{\frac{1}{2} i(\nu+1)\pi} K_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}} e^{\frac{1}{4} i\pi}\right) + e^{-\frac{1}{2} i(\nu+1)\pi} K_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}} e^{-\frac{1}{4} i\pi}\right) \right] \\ &\quad [\operatorname{Re} b>0,\quad a>0,\quad |\operatorname{Re}\nu|<\tfrac{1}{2}] \end{aligned}$$ ET II 143(38)
