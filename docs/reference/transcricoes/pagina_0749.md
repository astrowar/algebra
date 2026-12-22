# Bessel Functions
**700** ... **6.621**

2. $$\begin{aligned}
\int_0^\infty e^{-\alpha x}\, Y_\nu(\beta x)\, x^{\mu-1}\, dx
&= \cot\nu\pi\, \frac{\left(\frac{\beta}{2}\right)^{\nu} \Gamma(\nu+\mu)}{\sqrt{(\alpha^2+\beta^2)^{\nu+\mu}}\; \Gamma(\nu+1)}\; F\left(\frac{\nu+\mu}{2}, \frac{\nu-\mu+1}{2}; \nu+1; \frac{\beta^2}{\alpha^2+\beta^2}\right) \\
&\quad - \operatorname{cosec}\nu\pi\, \frac{\left(\frac{\beta}{2}\right)^{-\nu} \Gamma(\mu-\nu)}{\sqrt{(\alpha^2+\beta^2)^{\mu-\nu}}\; \Gamma(1-\nu)}\; F\left(\frac{\mu-\nu}{2}, \frac{1-\nu-\mu}{2}; 1-\nu; \frac{\beta^2}{\alpha^2+\beta^2}\right) \\
&\quad [\operatorname{Re}\mu \geq |\operatorname{Re}\nu|, \quad \operatorname{Re}(\alpha \pm i\beta) > 0] \\
&\quad \text{WA 421(4)} \\
&= -\frac{2}{\pi}\, \Gamma(\nu+\mu)\, (\beta^2+\alpha^2)^{-\frac{1}{2}\mu}\, Q_{\mu-1}^{-\nu}\left[\alpha\, (\alpha^2+\beta^2)^{-\frac{1}{2}}\right] \\
&\quad [\alpha > 0, \quad \beta > 0, \quad \operatorname{Re}\mu > |\operatorname{Re}\nu|] \\
&\quad \text{ET II 105(2)}
\end{aligned}$$

3. $$\int_0^\infty x^{\mu-1} e^{-\alpha x}\, K_\nu(\beta x)\, dx = \frac{\sqrt{\pi}\, (2\beta)^\nu}{(\alpha+\beta)^{\mu+\nu}}\, \frac{\Gamma(\mu+\nu)\, \Gamma(\mu-\nu)}{\Gamma\left(\mu+\frac{1}{2}\right)}\, F\left(\mu+\nu, \nu+\frac{1}{2}; \mu+\frac{1}{2}; \frac{\alpha-\beta}{\alpha+\beta}\right)$$
$$[\operatorname{Re}\mu > |\operatorname{Re}\nu|, \quad \operatorname{Re}(\alpha+\beta) > 0]$$
ET II 131(23)a, EH II 50(26)

4. $$\int_0^\infty x^{m+1} e^{-\alpha x}\, J_\nu(\beta x)\, dx = (-1)^{m+1} \beta^{-\nu}\, \frac{d^{m+1}}{d\alpha^{m+1}} \left[\frac{\left(\sqrt{\alpha^2+\beta^2} - \alpha\right)^\nu}{\sqrt{\alpha^2+\beta^2}}\right]$$
$$[\beta > 0, \quad \operatorname{Re}\nu > -m-2] \quad \text{ET II 28(3)}$$

5.$^{10}$ $$\int_0^\infty e^{-zx}\, J_1(ax)\, J_{1/2}(\rho x)\, x^{-3/2}\, dx$$
$$= \frac{1}{a} \sqrt{\frac{2}{\pi\rho}} \left\{ \frac{\ell_1}{2} \sqrt{a^2 - \ell_1^2} + \frac{a^2}{2} \arcsin\left(\frac{\ell_1}{2}\right) + z \left[\sqrt{\rho^2 - \ell_1^2} - \rho\right] \right\}$$
$$[\arg a > 0, \quad \arg \rho > 0, \quad \arg z > 0]$$

6.$^{10}$ $$\int_0^\infty e^{-zx}\, J_1(ax)\, J_{1/2}(\rho x)\, x^{-1/2}\, dx = \frac{1}{a} \sqrt{\frac{2}{\pi\rho}} \left[\rho - \sqrt{\rho^2 - \ell_1^2}\right]$$
$$[\arg a > 0, \quad \arg \rho > 0, \quad \arg z > 0]$$

7.$^{10}$ $$\int_0^\infty e^{-zx}\, J_1(ax)\, J_{1/2}(\rho x)\, x^{1/2}\, dx = \frac{1}{a} \sqrt{\frac{2}{\pi\rho}}\, \frac{\ell_1 \sqrt{a^2 - \ell_1^2}}{\ell_2^2 - \ell_1^2}$$
$$[\arg a > 0, \quad \arg \rho > 0, \quad \arg z > 0]$$

8.$^{10}$ $$\int_0^\infty e^{-zx}\, J_1(ax)\, J_{3/2}(\rho x)\, x^{1/2}\, dx = \sqrt{\frac{2}{\pi}}\, \frac{\ell_1^2 \sqrt{\rho^2 - \ell_1^2}}{\rho^{3/2} a\, (\ell_2^2 - \ell_1^2)}$$
$$[\arg a > 0, \quad \arg \rho > 0, \quad \arg z > 0]$$

9.$^{10}$ $$\int_0^\infty e^{-zx}\, J_1(ax)\, J_{3/2}(\rho x)\, x^{-3/2}\, dx = \frac{1}{\sqrt{2\pi}}\, \frac{1}{\rho^{3/2} a} \left[a^2 \arcsin\left(\frac{\ell_1}{a}\right) - \ell_1 \sqrt{a^2 - \ell_1^2}\right]$$
$$[\arg a > 0, \quad \arg \rho > 0, \quad \arg z > 0]$$
