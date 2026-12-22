# Power and Algebraic Functions
**330** ... **3.265**

2. $$\begin{aligned} \int_0^\infty \frac{x^{\mu-1}\, dx}{(\beta+x^2)(\gamma+x^2)} &= \frac{\pi}{2}\, \frac{\gamma^{\frac{\mu}{2}-1} - \beta^{\frac{\mu}{2}-1}}{\beta-\gamma}\, \operatorname{cosec}\frac{\mu\pi}{2} \\ &= \frac{\pi}{2(\gamma-\beta)} \left( \frac{1}{\sqrt{\beta}} - \frac{1}{\sqrt{\gamma}} \right) \qquad \left[\mu = \tfrac{1}{2}\right] \\ &\quad \left[|\arg\beta| < \pi, \quad |\arg\gamma| < \pi, \quad 0 < \operatorname{Re}\mu < 4\right] \qquad \text{ET I 309(4)} \end{aligned}$$

3. $$\int_0^\infty \frac{dx}{(b+x^2)(a+b+x^2)^2} = \frac{\pi}{2} \left( \frac{1}{a^2 b^{1/2}} - \frac{1}{2a(a+b)^{3/2}} - \frac{1}{a^2 (a+b)^{1/2}} \right) \qquad \text{MC}$$

4. $$\int_0^\infty \frac{dx}{(b+x^2)(a+b+x^2)^3} = \frac{\pi}{4} \left( \frac{2}{a^3 b^{1/2}} - \frac{3}{4a(a+b)^{5/2}} - \frac{1}{a^2 (a+b)^{3/2}} - \frac{2}{a^3 (a+b)^{1/2}} \right)$$

5. $$\begin{aligned} \int_0^\infty \frac{dx}{(b+x^2)(a+b+x^2)^4} &= \frac{\pi}{4} \left( \frac{2}{a^4 b^{1/2}} - \frac{5}{8a(a+b)^{7/2}} - \frac{3}{4a^2 (a+b)^{5/2}} \right. \\ &\qquad \left. - \frac{1}{a^3 (a+b)^{3/2}} - \frac{2}{a^4 (a+b)^{1/2}} \right) \end{aligned}$$

6. $$\begin{aligned} \int_0^\infty \frac{dx}{(b+x^2)(a+b+x^2)^n} &= \frac{\pi}{2}\, \frac{1}{a^n b^{1/2}} - \frac{1}{2a (a+b)^{n-1/2}}\, \operatorname{B}\left( n-\frac{1}{2}, \frac{1}{2} \right) {}_2F_1\left( 1-n, 1; \ \frac{3}{2}-n; \ \frac{a+b}{a} \right) \\ &= \frac{\pi}{2}\, \frac{1}{a^n b^{1/2}} - \frac{\pi}{2a^n (a+b)^{n-1/2}} \sum_{j=0}^{n-1} \frac{\left(\frac{1}{2}\right)_j}{j!} \left( \frac{a}{a+b} \right)^j \end{aligned}$$
$$\text{AS 263 (6.6.3.2)}$$
$$[n>0, \quad a+b>0]$$

7. $$\int_0^\infty \frac{x^2\, dx}{(x^2+\alpha^2)(x^2+\beta^2)(x^2+\gamma^2)} = \frac{\pi}{2\alpha(\beta^2-\gamma^2)} \left[ \frac{\beta}{\beta+\alpha} - \frac{\gamma}{\gamma+\alpha} \right] = \frac{\pi}{2(\alpha+\beta)(\alpha+\gamma)(\beta+\gamma)}$$

**3.265** $$\begin{aligned} \int_0^1 \frac{1-x^{\mu-1}}{1-x}\, dx &= \psi(\mu) + \boldsymbol{C} \qquad [\operatorname{Re}\mu > 0] \qquad \text{FI II 796, WH, ET I 16(13)} \\ &= \psi(1-\mu) + \boldsymbol{C} - \pi \cot(\mu\pi) \qquad [\operatorname{Re}\mu > 0] \qquad \text{EH I 16(15)a} \end{aligned}$$

**3.266** $$\begin{aligned} \int_0^\infty \frac{(x^\nu - a^\nu)\, dx}{(x-a)(\beta+x)} &= \frac{\pi}{a+\beta} \left\{ \beta^\nu \operatorname{cosec}(\nu\pi) - a^\nu \cot(\nu\pi) - \frac{a^\nu}{\pi} \ln\frac{\beta}{a} \right\} \\ &\quad \left[|\arg\beta| < \pi, \quad |\operatorname{Re}\nu| < 1, \quad \nu \neq 0\right] \\ &\quad \text{ET II 216(8)} \end{aligned}$$

**3.267**

1. $$\int_0^1 \frac{x^{3n}\, dx}{\sqrt[3]{1-x^3}} = \frac{2\pi}{3\sqrt{3}}\, \frac{\Gamma\left( n+\frac{1}{3} \right)}{\Gamma\left( \frac{1}{3} \right) \Gamma(n+1)} \qquad \text{BI (9)(6)}$$

2. $$\int_0^1 \frac{x^{3n-1}\, dx}{\sqrt[3]{1-x^3}} = \frac{(n-1)!\, \Gamma\left( \frac{2}{3} \right)}{3\, \Gamma\left( n+\frac{2}{3} \right)} \qquad \text{BI (9)(7)}$$
