# Logarithmic Functions
**576** ... **4.357**

8.$^{9}$ $$\int_0^\infty \exp\left(-ax - \frac{b}{x}\right) \ln x \left[2ax^2 - (2n+1)x - 2b\right] x^{n-\frac{3}{2}}\, dx$$
$$\begin{aligned} &= 4 \left(\frac{b}{a}\right)^{(2n+1)/4} K_{n+\frac{1}{2}}\left(2\sqrt{ab}\right) \\ &= 2 \left(\frac{b}{a}\right)^{\frac{n}{2}} \sqrt{\frac{\pi}{a}}\, e^{-2\sqrt{ab}} \sum_{k=0}^{n} \frac{(n+k)!}{(n-k)!\,(2k)!!\, \left(2\sqrt{ab}\right)^k} \end{aligned}$$
$$[n = 0, 1, \ldots, \quad a > 0, \quad b > 0]$$

9.$^{9}$ $$\int_0^\infty \exp\left(-ax - \frac{b}{x}\right) \ln\left[(ax^2 - b)\cos(\alpha \ln x) + \alpha x \sin(\alpha \ln x)\right] \frac{dx}{x^2}$$
$$= 2\cos\left(\alpha \ln \sqrt{b/a}\right) K_{i\alpha}\left(2\sqrt{ab}\right)$$
$$[a > 0, \quad b > 0, \quad -\infty < \alpha < \infty]$$

10.$^{9}$ $$\int_0^\infty \exp\left(-ax - \frac{b}{x}\right) \ln x \left[(ax^2 - b)\sin(\alpha \ln x) - \alpha x \cos(\alpha \ln x)\right] \frac{dx}{x^2}$$
$$= 2\sin\left(\alpha \ln \sqrt{b/a}\right) K_{i\alpha}\left(2\sqrt{ab}\right)$$
$$[a > 0, \quad b > 0, \quad -\infty < \alpha < \infty]$$

11.$^{9}$ $$q\int_0^\infty x^\alpha \ln x \left[a - \frac{\alpha}{x} - \frac{b}{x^2}\right] \exp\left(-ax - \frac{b}{x}\right) dx = 2 \left(\frac{b}{a}\right)^{\alpha/2} K_\alpha\left(2\sqrt{ab}\right)$$
$$[a > 0, \quad b > 0, \quad -\infty < \alpha < \infty]$$

**4.357**

1. $$\int_0^\infty \exp\left(-\frac{1+x^4}{2ax^2}\right) \ln x\, \frac{1+ax^2-x^4}{x^2}\, dx = -\frac{\sqrt{2a^3\pi}}{2\sqrt[4]{e}}$$
$$[a > 0] \qquad \text{BI (357)(8)}$$

2. $$\int_0^\infty \exp\left(-\frac{1+x^4}{2ax^2}\right) \ln x\, \frac{x^4+ax^2-1}{x^4}\, dx = \frac{\sqrt{2a^3\pi}}{2\sqrt[4]{e}} \qquad [a > 0] \qquad \text{BI (357)(9)}$$

3. $$\int_0^\infty \exp\left(-\frac{1+x^4}{2ax^2}\right) \ln x\, \frac{x^4+3ax-1}{x^6}\, dx = \frac{(1+a)\sqrt{2a^3\pi}}{2\sqrt[4]{e}}$$
$$[a > 0] \qquad \text{BI (357)(10)}$$

**4.358**

1.$^{6}$ $$\int_1^\infty x^{\nu-1} e^{-\mu x} (\ln x)^m\, dx = \frac{\partial^m}{\partial \nu^m} \left\{\mu^{-\nu} \Gamma(\nu, \mu)\right\} \qquad [m = 0, 1, \ldots, \quad \operatorname{Re}\mu > 0, \quad \operatorname{Re}\nu > 0]$$
MI 26

2. $$\int_0^\infty x^{\nu-1} e^{-\mu x} (\ln x)^2\, dx = \frac{\Gamma(\nu)}{\mu^\nu} \left\{[\psi(\nu) - \ln \mu]^2 + \zeta(2, \nu)\right\}$$
$$[\operatorname{Re}\mu > 0, \quad \operatorname{Re}\nu > 0] \qquad \text{MI 26}$$

3.$^{9}$ $$\int_0^\infty x^{\nu-1} e^{-\mu x} (\ln x)^3\, dx = \frac{\Gamma(\nu)}{\mu^\nu} \left\{[\psi(\nu) - \ln \mu]^3 + 3\zeta(2, \nu)[\psi(\nu) - \ln \mu] - 2\zeta(3, \nu)\right\}$$
$$[\operatorname{Re}\mu > 0, \quad \operatorname{Re}\nu > 0] \qquad \text{MI 26}$$
