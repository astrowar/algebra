# Exponential Functions
**336** ... **3.318**

**3.318**

1. $$\begin{aligned} \int_0^\infty \frac{\left[\beta + \sqrt{1 - e^{-x}}\right]^{-\nu} + \left[\beta - \sqrt{1 - e^{-x}}\right]^{-\nu}}{\sqrt{1 - e^{-x}}}\, e^{-\mu x}\, dx \\ = \frac{2^{\mu+1} e^{(\mu-\nu)\pi i} \left(\beta^2 - 1\right)^{(\mu-\nu)/2} \Gamma(\mu)\, Q_{\mu-1}^{\nu-\mu}(\beta)}{\Gamma(\nu)} \end{aligned}$$

$$[\operatorname{Re} \mu > 0]$$ ET I 145(18)

2.$^{7}$ $$\begin{aligned} \int_u^\infty \frac{1}{\sqrt{1 - e^{-2x}}}\left(e^{-u}\sqrt{1 - e^{-2x}} - e^{-x}\sqrt{1 - e^{-2u}}\right)^{\nu} e^{-\mu x}\, dx \\ = \frac{2^{-\frac{1}{2}(\mu+\nu)}\sqrt{\pi}\, e^{-\frac{1}{2}(\mu+\nu)}\, \Gamma(\mu)\, \Gamma(\nu+1)\, P_{-\frac{1}{2}(\mu-\nu)}^{-\frac{1}{2}(\mu+\nu)}\left(\sqrt{1 - e^{-2u}}\right)}{\Gamma[(\mu+\nu+1)/2]} \end{aligned}$$

$$[u > 0,\quad \operatorname{Re} \mu > 0,\quad \operatorname{Re} \nu > -1]$$ ET I 145(19)

**3.32–3.34 Exponentials of more complicated arguments**

**3.321**

1.$^{11}$ $$\begin{aligned} \frac{\sqrt{\pi}}{2}\, \Phi(u) = \frac{\sqrt{\pi}}{2}\, \operatorname{erf}(u) = \int_0^u e^{-x^2}\, dx = \sum_{k=0}^\infty \frac{(-1)^k u^{2k+1}}{k!\,(2k+1)} \\ = e^{-u^2} \sum_{k=0}^\infty \frac{2^k u^{2k+1}}{(2k+1)!!} \end{aligned}$$

(cf. **8.25**) AD 6.700

2. $$\int_0^u e^{-q^2 x^2}\, dx = \frac{\sqrt{\pi}}{2q}\, \Phi(qu)$$ $[q > 0]$

3. $$\int_0^\infty e^{-q^2 x^2}\, dx = \frac{\sqrt{\pi}}{2q}$$ $[q > 0]$ FI II 624

4.\* $$\int_0^u x\, e^{-q^2 x^2}\, dx = \frac{1}{2q^2}\left[1 - e^{-q^2 u^2}\right]$$

5.\* $$\int_0^u x^2 e^{-q^2 x^2}\, dx = \frac{1}{2q^3}\left[\frac{\sqrt{\pi}}{2}\, \Phi(qu) - qu\, e^{-q^2 u^2}\right]$$

6.\* $$\int_0^u x^3 e^{-q^2 x^2}\, dx = \frac{1}{2q^4}\left[1 - \left(1 + q^2 u^2\right) e^{-q^2 u^2}\right]$$

7.\* $$\int_0^u x^4 e^{-q^2 x^2}\, dx = \frac{1}{2q^5}\left[\frac{3\sqrt{\pi}}{4}\, \Phi(qu) - \left(\frac{3}{2} + q^2 u^2\right) qu\, e^{-q^2 u^2}\right]$$

**3.322**

1.$^{11}$ $$\int_u^\infty \exp\left(-\frac{x^2}{4\beta} - \gamma x\right)\, dx = \sqrt{\pi}\beta\, e^{\beta\gamma^2}\left[1 - \Phi\left(\gamma\sqrt{\beta} + \frac{u}{2\sqrt{\beta}}\right)\right]$$

$$[\operatorname{Re} \beta > 0]$$ ET I 146(21)

2. $$\int_0^\infty \exp\left(-\frac{x^2}{4\beta} - \gamma x\right)\, dx = \sqrt{\pi}\beta\, \exp\left(\beta\gamma^2\right)\left[1 - \Phi\left(\gamma\sqrt{\beta}\right)\right]$$

$$[\operatorname{Re} \beta > 0]$$ NT 27(1)a
