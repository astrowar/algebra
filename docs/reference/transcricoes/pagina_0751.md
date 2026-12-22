# Bessel Functions
**702** ... **6.622**

18.$^{10}$ $$\int_0^\infty e^{-zx} J_3(ax) J_{3/2}(\rho x) x^{-3/2} \, dx$$
$$= \sqrt{\frac{2}{\pi}} \frac{\rho^{3/2}}{3a^3} \left\{ a^2 - \frac{4}{5}\rho^2 + 4z^2 - \sqrt{\rho^2 - \ell_1^2} \left[ \frac{4\ell_2^2}{\rho} - \frac{24\rho}{5} + \frac{8\ell_1^2}{5\rho} - \frac{a^2}{\rho} + \frac{\ell_1^4}{5\rho^3} \right] \right\}$$
$$[\arg a > 0, \quad \arg \rho > 0, \quad \arg z > 0]$$

19.$^{10}$ $$\int_0^\infty e^{-zx} J_3(ax) J_{3/2}(\rho x) x^{-5/2} \, dx$$
$$= -\sqrt{\frac{2}{\pi}} \frac{\rho^{3/2}}{3a^3} \left\{ \left( a^2 - \frac{4}{5}\rho^2 \right) z + \frac{4z^3}{3} \right.$$
$$\left. + \sqrt{\ell_2^2 - \rho^2} \left[ a^2 + \frac{32}{15}\rho^2 - \frac{12}{5}\ell_1^2 - \frac{4}{3}\ell_2^2 + \frac{2\ell_1^4}{5\rho^2} + \frac{a^4\ell_1^2}{16\rho^4} + \frac{a^2\ell_1^2}{24\rho^4} + \frac{\ell_1^6}{30\rho^4} \right] \right.$$
$$\left. - \frac{a^6}{16\rho^3} \arcsin \left( \frac{\rho}{\ell_2} \right) \right\}$$
$$[\arg a > 0, \quad \arg \rho > 0, \quad \arg z > 0]$$

**6.622**

1. $$\int_0^\infty (J_0(x) - e^{-\alpha x}) \frac{dx}{x} = \ln 2\alpha \quad [\alpha > 0] \quad \text{NT 66(13)}$$

2. $$\int_0^\infty \frac{e^{i(u+x)}}{u+x} J_0(x) \, dx = \frac{\pi}{2} i H_0^{(1)}(u) \quad \text{MO 44}$$

3.$^{8}$ $$\int_0^\infty e^{-x \cosh \alpha} I_\nu(x) x^{\mu-1} \, dx = \sqrt{\frac{2}{\pi}} e^{-(\mu-\frac{1}{2})\pi i} \frac{Q_{\nu-\frac{1}{2}}^{\mu-\frac{1}{2}}(\cosh \alpha)}{\sinh^{\mu-\frac{1}{2}} \alpha}$$
$$[\operatorname{Re}(\mu+\nu) > 0, \quad \operatorname{Re}(\cosh \alpha) > 1]$$
$$\text{WA 388(6)a}$$

**6.623**

1. $$\int_0^\infty e^{-\alpha x} J_\nu(\beta x) x^\nu \, dx = \frac{(2\beta)^\nu \Gamma(\nu+\frac{1}{2})}{\sqrt{\pi} (\alpha^2+\beta^2)^{\nu+\frac{1}{2}}} \quad [\operatorname{Re} \nu > -\frac{1}{2}, \quad \operatorname{Re} \alpha > |\operatorname{Im} \beta|]$$
$$\text{WA 422(5)}$$

2. $$\int_0^\infty e^{-\alpha x} J_\nu(\beta x) x^{\nu+1} \, dx = \frac{2\alpha(2\beta)^\nu \Gamma(\nu+\frac{3}{2})}{\sqrt{\pi} (\alpha^2+\beta^2)^{\nu+\frac{3}{2}}} \quad [\operatorname{Re} \nu > -1, \quad \operatorname{Re} \alpha > |\operatorname{Im} \beta|]$$
$$\text{WA 422(6)}$$

3. $$\int_0^\infty e^{-\alpha x} J_\nu(\beta x) \frac{dx}{x} = \frac{(\sqrt{\alpha^2+\beta^2} - \alpha)^\nu}{\nu \beta^\nu}$$
$$[\operatorname{Re} \nu > 0; \quad \operatorname{Re} \alpha > |\operatorname{Im} \beta|] \quad (\text{cf. } \textbf{6.611} \text{ 1}) \quad \text{WA 422(7)}$$

**6.624**

1. $$\int_0^\infty x e^{-\alpha x} K_0(\beta x) \, dx = \frac{1}{\alpha^2-\beta^2} \left\{ \frac{\alpha}{\sqrt{\alpha^2-\beta^2}} \ln \left[ \frac{\alpha}{\beta} + \sqrt{\left( \frac{\alpha}{\beta} \right)^2 - 1} \right] - 1 \right\} \quad \text{MO 181}$$
