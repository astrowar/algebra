# Bessel functions, exponentials, and powers
**699** ... **6.621**

2. $$\int_0^\infty e^{-\alpha x^2} Y_\nu(\beta x)\, dx = -\frac{\sqrt{\pi}}{2\sqrt{\alpha}} \exp\left(-\frac{\beta^2}{8\alpha}\right) \left[\tan\frac{\nu\pi}{2}\, I_{\frac{1}{2}\nu}\left(\frac{\beta^2}{8\alpha}\right) + \frac{1}{\pi}\sec\left(\frac{\nu\pi}{2}\right) K_{\frac{1}{2}\nu}\left(\frac{\beta^2}{8\alpha}\right)\right]$$
$$[\operatorname{Re}\alpha > 0,\quad \beta > 0,\quad |\operatorname{Re}\nu| < 1]$$
WA 432(6), ET II 106(3)

3. $$\int_0^\infty e^{-\alpha x^2} K_\nu(\beta x)\, dx = \frac{1}{4}\sec\left(\frac{\nu\pi}{2}\right) \frac{\sqrt{\pi}}{\sqrt{\alpha}} \exp\left(\frac{\beta^2}{8\alpha}\right) K_{\frac{1}{2}\nu}\left(\frac{\beta^2}{8\alpha}\right)$$
$$[\operatorname{Re}\alpha > 0,\quad |\operatorname{Re}\nu| < 1]$$
EH II 51(28), ET II 132(24)

4. $$\int_0^\infty e^{-\alpha x^2} I_\nu(\beta x)\, dx = \frac{\sqrt{\pi}}{2\sqrt{\alpha}} \exp\left(\frac{\beta^2}{8\alpha}\right) I_{\frac{1}{2}\nu}\left(\frac{\beta^2}{8\alpha}\right) \qquad [\operatorname{Re}\nu > -1,\quad \operatorname{Re}\alpha > 0] \qquad \text{EH II 92(27)}$$

5. $$\int_0^\infty e^{-\alpha x^2} J_\mu(\beta x)\, J_\nu(\beta x)\, dx$$
$$= 2^{-\nu-\mu-1}\alpha^{-\frac{\nu+\mu+1}{2}} \beta^{\nu+\mu} \frac{\Gamma\left(\frac{\mu+\nu+1}{2}\right)}{\Gamma(\mu+1)\,\Gamma(\nu+1)}$$
$$\times\; {}_3F_3\left(\frac{\nu+\mu+1}{2}, \frac{\nu+\mu+2}{2}, \frac{\nu+\mu+1}{2};\; \mu+1, \nu+1, \nu+\mu+1;\; -\frac{\beta^2}{\alpha}\right)$$
$$[\operatorname{Re}(\nu+\mu) > -1,\quad \operatorname{Re}\alpha > 0] \qquad \text{EH II 50(21)a}$$

**6.62–6.63 Combinations of Bessel functions, exponentials, and powers**

**6.621** Notation:

$$\ell_1 = \frac{1}{2}\left[\sqrt{(a+\rho)^2 + z^2} - \sqrt{(a-\rho)^2 + z^2}\right], \quad \ell_2 = \frac{1}{2}\left[\sqrt{(a+\rho)^2 + z^2} + \sqrt{(a-\rho)^2 + z^2}\right]$$

1. $$\int_0^\infty e^{-\alpha x} J_\nu(\beta x)\, x^{\mu-1}\, dx$$
$$= \frac{\left(\frac{\beta}{2\alpha}\right)^\nu \Gamma(\nu+\mu)}{\alpha^\mu\, \Gamma(\nu+1)}\; F\left(\frac{\nu+\mu}{2}, \frac{\nu+\mu+1}{2};\; \nu+1;\; -\frac{\beta^2}{\alpha^2}\right)$$
WA 421(2)
$$= \frac{\left(\frac{\beta}{2\alpha}\right)^\nu \Gamma(\nu+\mu)}{\alpha^\mu\, \Gamma(\nu+1)} \left(1+\frac{\beta^2}{\alpha^2}\right)^{\frac{1}{2}-\mu} F\left(\frac{\nu-\mu+1}{2}, \frac{\nu-\mu}{2}+1;\; \nu+1;\; -\frac{\beta^2}{\alpha^2}\right)$$
WA 421(3)
$$= \frac{\left(\frac{\beta}{2}\right)^\nu \Gamma(\nu+\mu)}{\sqrt{(\alpha^2+\beta^2)^{\nu+\mu}}\; \Gamma(\nu+1)}\; F\left(\frac{\nu+\mu}{2}, \frac{1-\mu+\nu}{2};\; \nu+1;\; \frac{\beta^2}{\alpha^2+\beta^2}\right)$$
$$[\operatorname{Re}(\nu+\mu) > 0,\quad \operatorname{Re}(\alpha+i\beta) > 0,\quad \operatorname{Re}(\alpha-i\beta) > 0]$$
WA 421(3)
$$= (\alpha^2+\beta^2)^{-\frac{1}{2}\mu}\, \Gamma(\nu+\mu)\, P_{\mu-1}^{-\nu}\left[\alpha\left(\alpha^2+\beta^2\right)^{-\frac{1}{2}}\right]$$
$$[\alpha > 0,\quad \beta > 0,\quad \operatorname{Re}(\nu+\mu) > 0]$$
ET II 29(6)
