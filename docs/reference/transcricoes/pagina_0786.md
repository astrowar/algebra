# Bessel and trigonometric functions and powers
**737** ... **6.726**

**6.724**

1. $$\begin{aligned} \int_0^\infty x^{2\lambda} J_{2\nu}\left(\frac{a}{x}\right) \sin(bx)\, dx \\ = \frac{\sqrt{\pi} a^{2\nu} \Gamma(\lambda - \nu + 1) b^{2\nu - 2\lambda - 1}}{4^{2\nu - \lambda} \Gamma(2\nu + 1) \Gamma\left(\nu - \lambda + \frac{1}{2}\right)} \; {}_0F_3\left(2\nu + 1, \nu - \lambda, \nu - \lambda + \frac{1}{2}; \frac{a^2 b^2}{16}\right) \\ + \frac{a^{2\lambda + 2} \Gamma(\nu - \lambda - 1) b}{2^{2\lambda + 3} \Gamma(\nu + \lambda + 2)} \; {}_0F_3\left(\frac{3}{2}, \lambda - \nu + 2, \lambda + \nu + 2; \frac{a^2 b^2}{16}\right) \\ \left[-\frac{5}{4} < \operatorname{Re} \lambda < \operatorname{Re} \nu, \quad a > 0, \quad b > 0\right] \quad \text{ET I 109(15)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty x^{2\lambda} J_{2\nu}\left(\frac{a}{x}\right) \cos(bx)\, dx \\ = 4^{\lambda - 2\nu} \sqrt{\pi} a^{2\nu} b^{2\nu - 2\lambda - 1} \frac{\Gamma\left(\lambda - \nu + \frac{1}{2}\right)}{\Gamma(2\nu + 1) \Gamma(\nu - \lambda)} \; {}_0F_3\left(2\nu + 1, \nu - \lambda + \frac{1}{2}, \nu - \lambda; \frac{a^2 b^2}{16}\right) \\ + 4^{-\lambda - 1} a^{2\lambda + 1} \frac{\Gamma\left(\nu - \lambda - \frac{1}{2}\right)}{\Gamma\left(\nu + \lambda + \frac{3}{2}\right)} \; {}_0F_3\left(\frac{1}{2}, \lambda - \nu + \frac{3}{2}, \nu + \lambda + \frac{3}{2}; \frac{a^2 b^2}{16}\right) \\ \left[-\frac{3}{4} < \operatorname{Re} \lambda < \operatorname{Re} \nu - \frac{1}{2}, \quad a > 0, \quad b > 0\right] \quad \text{ET I 53(14)} \end{aligned}$$

**6.725**

1. $$\begin{aligned} \int_0^\infty \frac{\sin(bx)}{\sqrt{x}} \; J_\nu\left(a\sqrt{x}\right)\, dx &= -\sqrt{\frac{\pi}{b}} \sin\left(\frac{a^2}{8b} - \frac{\nu\pi}{4} - \frac{\pi}{4}\right) J_{\frac{\nu}{2}}\left(\frac{a^2}{8b}\right) \\ &\quad \left[\operatorname{Re} \nu > -3, \quad a > 0, \quad b > 0\right] \quad \text{ET I 110(27)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty \frac{\cos(bx)}{\sqrt{x}} \; J_\nu\left(a\sqrt{x}\right)\, dx &= \sqrt{\frac{\pi}{b}} \cos\left(\frac{a^2}{8b} - \frac{\nu\pi}{4} - \frac{\pi}{4}\right) J_{\frac{1}{2}\nu}\left(\frac{a^2}{8b}\right) \\ &\quad \left[\operatorname{Re} \nu > -1, \quad a > 0, \quad b > 0\right] \quad \text{ET I 54(25)} \end{aligned}$$

3. $$\begin{aligned} \int_0^\infty x^{\frac{1}{2}\nu} J_\nu\left(a\sqrt{x}\right) \sin(bx)\, dx &= 2^{-\nu} a^\nu b^{-\nu - 1} \cos\left(\frac{a^2}{4b} - \frac{\nu\pi}{2}\right) \\ &\quad \left[-2 < \operatorname{Re} \nu < \frac{1}{2}, \quad a > 0, \quad b > 0\right] \quad \text{ET I 110(28)} \end{aligned}$$

4. $$\begin{aligned} \int_0^\infty x^{\frac{1}{2}\nu} J_\nu\left(a\sqrt{x}\right) \cos(bx)\, dx &= 2^{-\nu} b^{-\nu - 1} a^\nu \sin\left(\frac{a^2}{4b} - \frac{\nu\pi}{2}\right) \\ &\quad \left[-1 < \operatorname{Re} \nu < \frac{1}{2}, \quad a > 0, \quad b > 0\right] \quad \text{ET I 54(26)} \end{aligned}$$

**6.726**

1. $$\begin{aligned} \int_0^\infty x \left(x^2 + b^2\right)^{-\frac{1}{2}\nu} J_\nu\left(a\sqrt{x^2 + b^2}\right) \sin(cx)\, dx \\ &= \sqrt{\frac{\pi}{2}} a^{-\nu} b^{-\nu + \frac{3}{2}} c \left(a^2 - c^2\right)^{\frac{1}{2}\nu - \frac{3}{4}} J_{\nu - \frac{3}{2}}\left(b\sqrt{a^2 - c^2}\right) \quad \left[0 < c < a, \quad \operatorname{Re} \nu > \frac{1}{2}\right] \\ &= 0 \quad \left[0 < a < c, \quad \operatorname{Re} \nu > \frac{1}{2}\right] \quad \text{ET I 111(37)} \end{aligned}$$
