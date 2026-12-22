# Bessel Functions
**730** ... **6.698**

6. $$\int_{-\infty}^{\infty} \frac{\sin[\alpha(x+\beta)]}{x+\beta}\, J_{n+\frac{1}{2}}(x)\, J_{-n-\frac{1}{2}}(x)\; dx = \pi\, J_{n+\frac{1}{2}}(\beta)\, J_{-n-\frac{1}{2}}(\beta)$$
$$[2 \le \alpha < \infty, \quad n = 0, 1, \ldots]$$

ET II 346(46)

7. $$\int_{-\infty}^{\infty} \frac{J_{\mu}[a(z+x)]}{(z+x)^{\mu}}\, \frac{J_{\nu}[a(\zeta+x)]}{(\zeta+x)^{\nu}}\; dx = \frac{\Gamma(\mu+\nu)\sqrt{\pi}\sqrt{\frac{2}{a}}}{\Gamma\left(\mu+\frac{1}{2}\right)\Gamma\left(\nu+\frac{1}{2}\right)} \cdot \frac{J_{\mu+\nu-\frac{1}{2}}[a(z-\zeta)]}{(z-\zeta)^{\mu+\nu-\frac{1}{2}}}$$
$$[\operatorname{Re}(\mu+\nu) > 0]$$

WA 463(3)

**6.698**

1. $$\begin{aligned} \int_{0}^{\infty} \sqrt{x}\, J_{\nu+\frac{1}{4}}(ax)\, J_{-\nu+\frac{1}{4}}(ax)\, \sin(bx)\; dx &= \sqrt{\frac{2}{\pi b}}\, \frac{\cos\left[2\nu \arccos\left(\frac{b}{2a}\right)\right]}{\sqrt{4a^2-b^2}} \quad [0 < b < 2a] \\ &= 0 \quad [0 < 2a < b] \end{aligned}$$

ET I 102(26)

2. $$\begin{aligned} \int_{0}^{\infty} \sqrt{x}\, J_{\nu-\frac{1}{4}}(ax)\, J_{-\nu-\frac{1}{4}}(ax)\, \cos(bx)\; dx &= \sqrt{\frac{2}{\pi b}}\, \frac{\cos\left[2\nu \arccos\left(\frac{b}{2a}\right)\right]}{\sqrt{4a^2-b^2}} \quad [0 < b < 2a] \\ &= 0 \quad [0 < 2a < b] \end{aligned}$$

ET I 46(24)

3. $$\int_{0}^{\infty} \sqrt{x}\, I_{\frac{1}{4}-\nu}\left(\frac{1}{2}ax\right) K_{\frac{1}{4}+\nu}\left(\frac{1}{2}ax\right) \sin(bx)\; dx = \sqrt{\frac{\pi}{2b}}\, a^{-2\nu}\, \frac{\left(b+\sqrt{a^2+b^2}\right)^{2\nu}}{\sqrt{a^2+b^2}}$$
$$\left[\operatorname{Re} a > 0, \quad b > 0, \quad \operatorname{Re} \nu < \frac{5}{4}\right]$$

ET I 106(56)

4. $$\int_{0}^{\infty} \sqrt{x}\, I_{-\frac{1}{4}-\nu}\left(\frac{1}{2}ax\right) K_{-\frac{1}{4}+\nu}\left(\frac{1}{2}ax\right) \cos(bx)\; dx = \sqrt{\frac{\pi}{2b}}\, a^{-2\nu}\, \frac{\left(b+\sqrt{a^2+b^2}\right)^{2\nu}}{\sqrt{a^2+b^2}}$$
$$\left[\operatorname{Re} a > 0, \quad b > 0, \quad \operatorname{Re} \nu < \frac{3}{4}\right]$$

ET I 50(49)

**6.699**

1. $$\begin{aligned} \int_{0}^{\infty} x^{\lambda} J_{\nu}(ax) \sin(bx)\; dx &= 2^{1+\lambda} a^{-(2+\lambda)} b\, \frac{\Gamma\left(\frac{2+\lambda+\nu}{2}\right)}{\Gamma\left(\frac{\nu-\lambda}{2}\right)}\, F\left(\frac{2+\lambda+\nu}{2}, \frac{2+\lambda-\nu}{2}; \frac{3}{2}; \frac{b^2}{a^2}\right) \\ &\quad [0 < b < a, \quad -\operatorname{Re}\nu - 1 < 1 + \operatorname{Re}\lambda < \frac{3}{2}] \\ &= \left(\frac{1}{2}a\right)^{\nu} b^{-(\nu+\lambda+1)} \frac{\Gamma(\nu+\lambda+1)}{\Gamma(\nu+1)} \sin\left[\pi \left(\frac{1+\lambda+\nu}{2}\right)\right] \\ &\quad \times F\left(\frac{2+\lambda+\nu}{2}, \frac{1+\lambda+\nu}{2}; \nu+1; \frac{a^2}{b^2}\right) \\ &\quad [0 < a < b, \quad -\operatorname{Re}\nu - 1 < 1 + \operatorname{Re}\lambda < \frac{3}{2}] \end{aligned}$$

ET I 100(11)
