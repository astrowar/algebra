# Bessel Functions
**684** ... **6.576**

**6.576**

1. $$\int_0^\infty x^{\mu-\nu+1} J_\mu(x) K_\nu(x)\, dx = \frac{1}{2}\,\Gamma(\mu-\nu+1) \qquad [\operatorname{Re}\mu > -1,\quad \operatorname{Re}(\mu-\nu) > -1]$$
ET II 370(47)

2.$^{11}$ $$\begin{aligned} \int_0^\infty x^{-\lambda} J_\nu(ax) J_\nu(bx)\, dx &= \frac{a^\nu b^\nu\,\Gamma\left(\nu + \frac{1-\lambda}{2}\right)}{2^\lambda (a+b)^{2\nu-\lambda+1}\,\Gamma(\nu+1)\,\Gamma\left(\frac{1+\lambda}{2}\right)} \\ &\quad\times F\left(\nu + \frac{1-\lambda}{2},\, \nu + \frac{1}{2};\, 2\nu+1;\, \frac{4ab}{(a+b)^2}\right) \\ &\quad [\,a > 0,\quad b > 0,\quad 2\operatorname{Re}\nu + 1 > \operatorname{Re}\lambda > -1\,] \end{aligned}$$ ET II 47(4)

3. $$\begin{aligned} \int_0^\infty x^{-\lambda} K_\mu(ax) J_\nu(bx)\, dx &= \frac{b^\nu\,\Gamma\left(\frac{\nu-\lambda+\mu+1}{2}\right)\Gamma\left(\frac{\nu-\lambda-\mu+1}{2}\right)}{2^{\lambda+1} a^{\nu-\lambda+1}\,\Gamma(1+\nu)} \\ &\quad\times F\left(\frac{\nu-\lambda+\mu+1}{2},\, \frac{\nu-\lambda-\mu+1}{2};\, \nu+1;\, -\frac{b^2}{a^2}\right) \\ &\quad [\operatorname{Re}(a \pm ib) > 0,\quad \operatorname{Re}(\nu-\lambda+1) > |\operatorname{Re}\mu|] \end{aligned}$$ EH II 52(31), ET II 63(4), WA 449(1)

4. $$\begin{aligned} \int_0^\infty x^{-\lambda} K_\mu(ax) K_\nu(bx)\, dx &= \frac{2^{-2-\lambda} a^{-\nu+\lambda-1} b^\nu}{\Gamma(1-\lambda)}\,\Gamma\left(\frac{1-\lambda+\mu+\nu}{2}\right)\Gamma\left(\frac{1-\lambda-\mu+\nu}{2}\right) \\ &\quad\times \Gamma\left(\frac{1-\lambda+\mu-\nu}{2}\right)\Gamma\left(\frac{1-\lambda-\mu-\nu}{2}\right) \\ &\quad\times F\left(\frac{1-\lambda+\mu+\nu}{2},\, \frac{1-\lambda-\mu+\nu}{2};\, 1-\lambda;\, 1-\frac{b^2}{a^2}\right) \\ &\quad [\operatorname{Re} a + b > 0,\quad \operatorname{Re}\lambda < 1 - |\operatorname{Re}\mu| - |\operatorname{Re}\nu|] \end{aligned}$$ ET II 145(49), EH II 93(36)

5. $$\begin{aligned} \int_0^\infty x^{-\lambda} K_\mu(ax) I_\nu(bx)\, dx &= \frac{b^\nu\,\Gamma\left(\frac{1}{2}-\frac{1}{2}\lambda+\frac{1}{2}\mu+\frac{1}{2}\nu\right)\Gamma\left(\frac{1}{2}-\frac{1}{2}\lambda-\frac{1}{2}\mu+\frac{1}{2}\nu\right)}{2^{\lambda+1}\,\Gamma(\nu+1)\,a^{-\lambda+\nu+1}} \\ &\quad\times F\left(\frac{1}{2}-\frac{1}{2}\lambda+\frac{1}{2}\mu+\frac{1}{2}\nu,\, \frac{1}{2}-\frac{1}{2}\lambda-\frac{1}{2}\mu+\frac{1}{2}\nu;\, \nu+1;\, \frac{b^2}{a^2}\right) \\ &\quad [\operatorname{Re}(\nu+1-\lambda\pm\mu) > 0,\quad a > b] \end{aligned}$$ EH II 93(35)

6. $$\begin{aligned} \int_0^\infty x^{-\lambda} Y_\mu(ax) J_\nu(bx)\, dx &= \frac{2}{\pi}\,\sin\frac{\pi(\nu-\mu-\lambda)}{2} \int_0^\infty x^{-\lambda} K_\mu(ax) I_\nu(bx)\, dx \\ &\quad [a > b,\quad \operatorname{Re}\lambda > -1,\quad \operatorname{Re}(\nu-\lambda+1\pm\mu) > 0] \qquad (\text{see } \mathbf{6.576}\ 5) \end{aligned}$$ EH II 93(37)

7.$^{8}$ $$\begin{aligned} \int_0^\infty x^{\mu+\nu+1} J_\mu(ax) K_\nu(bx)\, dx &= 2^{\mu+\nu} a^\mu b^\nu\, \frac{\Gamma(\mu+\nu+1)}{(a^2+b^2)^{\mu+\nu+1}} \\ &\quad [\operatorname{Re}\mu > |\operatorname{Re}\nu| - 1,\quad \operatorname{Re} b > |\operatorname{Im} a|] \end{aligned}$$ ET 137(16), EH II 93(36)
