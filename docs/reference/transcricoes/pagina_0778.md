# Bessel and trigonometric functions and powers
**729** ... **6.697**

10. $$\int_0^z J_\nu(x) \cos(z - x) \frac{dx}{x} = \frac{1}{\nu} J_\nu(z) + \frac{2}{\nu} \sum_{k=1}^{\infty} (-1)^k J_{\nu+2k}(z)$$
$$[\operatorname{Re} \nu > 0] \quad \text{WA } 416(5)$$

**6.694**$^{10}$ $$\int_0^\infty \left[ \frac{J_1(ax)}{x} \right]^2 \sin(bx) \, dx$$
$$\begin{aligned} &= \frac{1}{2} b - \left( \frac{4a}{3\pi} \right) \left[ \left( 1 + \frac{b^2}{4a^2} \right) \boldsymbol{E}\left( \frac{b}{2a} \right) + \left( 1 - \frac{b^2}{4a^2} \right) \boldsymbol{K}\left( \frac{b}{2a} \right) \right] \quad [0 \le b \le 2a] \quad \text{ET I } 102(22) \\ &= \frac{1}{2} b - \frac{2b}{3\pi} \left[ \left( 1 + \frac{b^2}{4a^2} \right) \boldsymbol{E}\left( \frac{2a}{b} \right) - \left( 1 - \left( \frac{4a^2}{b^2} \right)^{-1} \right) \boldsymbol{K}\left( \frac{2a}{b} \right) \right] \quad [0 \le 2a \le b] \end{aligned}$$

**6.695**

1. $$\int_0^\infty \frac{\sin \alpha x}{\beta^2 + x^2} J_0(ux) \, dx = \frac{\sinh \alpha \beta}{\beta} K_0(\beta u) \quad [\alpha > 0, \quad \operatorname{Re} \beta > 0, \quad u > \alpha] \quad \text{MO } 46$$

2. $$\int_0^\infty \frac{\cos \alpha x}{\beta^2 + x^2} J_0(ux) \, dx = \frac{\pi}{2} \frac{e^{-\alpha \beta}}{\beta} I_0(\beta u) \quad [\alpha > 0, \quad \operatorname{Re} \beta > 0, \quad -\alpha < u < \alpha]$$
$$\text{MO } 46$$

3. $$\int_0^\infty \frac{x}{x^2 + \beta^2} \sin(\alpha x) J_0(\gamma x) \, dx = \frac{\pi}{2} e^{-\alpha \beta} I_0(\gamma \beta) \quad [\alpha > 0, \quad \operatorname{Re} \beta > 0, \quad 0 < \gamma < \alpha]$$
$$\text{ET II } 10(36)$$

4. $$\int_0^\infty \frac{x}{x^2 + \beta^2} \cos(\alpha x) J_0(\gamma x) \, dx = \cosh(\alpha \beta) K_0(\beta \gamma) \quad [\alpha > 0, \quad \operatorname{Re} \beta > 0, \quad \alpha < \gamma]$$
$$\text{ET II } 11(45)$$

**6.696** $$\int_0^\infty [1 - \cos(\alpha x)] J_0(\beta x) \frac{dx}{x} = \operatorname{arccosh}\left( \frac{\alpha}{\beta} \right) \quad [0 < \beta < \alpha]$$
$$= 0 \quad [0 < \alpha < \beta]$$
$$\text{ET II } 11(43)$$

**6.697**

1. $$\int_{-\infty}^\infty \frac{\sin[\alpha(x + \beta)]}{x + \beta} J_0(x) \, dx = 2 \int_0^\alpha \frac{\cos \beta u}{\sqrt{1 - u^2}} \, du \quad [0 \le \alpha \le 1] \quad \text{WA } 463(2)$$
$$= \pi J_0(\beta) \quad [1 \le \alpha < \infty] \quad \text{WA } 463(1), \text{ET II } 345(42)$$

2. $$\int_0^\infty \frac{\sin(x + t)}{x + t} J_0(t) \, dt = \frac{\pi}{2} J_0(x) \quad [x > 0] \quad \text{WA } 475(4)$$

3. $$\int_0^\infty \frac{\cos(x + t)}{x + t} J_0(t) \, dt = -\frac{\pi}{2} Y_0(x) \quad [x > 0] \quad \text{WA } 475(5)$$

4. $$\int_{-\infty}^\infty \frac{|x|}{x + \beta} \sin[\alpha(x + \beta)] J_0(bx) \, dx = 0 \quad [0 \le \alpha < b] \quad \text{WA } 464(5), \text{ET II } 345(43)\text{a}$$

5. $$\int_{-\infty}^\infty \frac{\sin[\alpha(x + \beta)]}{x + \beta} \left[ J_{n+\frac{1}{2}}(x) \right]^2 dx = \pi \left[ J_{n+\frac{1}{2}}(\beta) \right]^2 \quad [2 \le \alpha < \infty, \quad n = 0, 1, \ldots]$$
$$\text{ET II } 346(45)$$
