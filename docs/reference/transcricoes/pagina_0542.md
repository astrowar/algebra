# Trigonometric functions and exponentials
**493** ... **3.922**

**3.919**

1. $$\int_0^{\pi/2} \frac{\sin 2nx}{\sin^{2n+2} x} \cdot \frac{dx}{\exp{(2\pi \cot x)} - 1} = (-1)^{n-1} \frac{2n-1}{4(2n+1)}$$ BI (275)(6), LI (275)(6)

2. $$\int_0^{\pi/2} \frac{\sin 2nx}{\sin^{2n+2} x} \frac{dx}{\exp{(\pi \cot x)} - 1} = (-1)^{n-1} \frac{n}{2n+1}$$ BI (275)(7), LI (275)(7)

**3.92 Trigonometric functions of more complicated arguments combined with exponentials**

**3.921**$^6$

1. $$\int_0^{\infty} e^{-\gamma x} \cos ax^2 (\cos \gamma x - \sin \gamma x) \, dx = \sqrt{\frac{\pi}{8a}} \exp{\left(-\frac{\gamma^2}{2a}\right)}$$
$$[a > 0, \quad \operatorname{Re}\gamma \geq |\operatorname{Im}\gamma|] \quad \text{ET I 26(28)}$$

2.$^{10}$ $$\int_0^{\pi/4} \prod_{n=1}^{\infty} \exp{\left[-\frac{1}{n} \tan^{2n} x\right]} = \frac{\pi}{2} - 1$$

3.$^{10}$ $$\int_0^{\pi/2} \exp{\left[-\sum_{n=1}^{\infty} \frac{1}{n} \sin^{2n} x\right]} = \int_0^{\pi/2} \exp{\left[-\sum_{n=1}^{\infty} \frac{1}{n} \cos^{2n} x\right]} = \frac{\pi}{4}$$

**3.922**

1. $$\int_0^{\infty} e^{-\beta x^2} \sin ax^2 \, dx = \frac{1}{2} \int_{-\infty}^{\infty} e^{-\beta x^2} \sin ax^2 \, dx = \sqrt{\frac{\pi}{8}} \sqrt{\frac{\sqrt{\beta^2 + a^2} - \beta}{\beta^2 + a^2}}$$
$$= \frac{\sqrt{\pi}}{2 \sqrt[4]{\beta^2 + a^2}} \sin{\left(\frac{1}{2} \arctan \frac{a}{\beta}\right)}$$
$$[\operatorname{Re} \beta > 0, \quad a > 0] \quad \text{FI II 750, BI (263)(8)}$$

2. $$\int_0^{\infty} e^{-\beta x^2} \cos ax^2 \, dx = \frac{1}{2} \int_{-\infty}^{\infty} e^{-\beta x^2} \cos ax^2 \, dx = \sqrt{\frac{\pi}{8}} \sqrt{\frac{\sqrt{\beta^2 + a^2} + \beta}{\beta^2 + a^2}}$$
$$= \frac{\sqrt{\pi}}{2 \sqrt[4]{\beta^2 + a^2}} \cos{\left(\frac{1}{2} \arctan \frac{a}{\beta}\right)}$$
$$[\operatorname{Re} \beta > 0, \quad a > 0] \quad \text{FI II 750, BI (263)(9)}$$

[In formulas **3.922** 3 and 4, $a > 0$, $b > 0$, $\operatorname{Re} \beta > 0$, and
$$A = \frac{b^2}{4(a^2 + \beta^2)}, \quad B = \sqrt{\frac{1}{2} \left(\sqrt{\beta^2 + a^2} + \beta\right)}, \quad C = \sqrt{\frac{1}{2} \left(\sqrt{\beta^2 + a^2} - \beta\right)}.$$
If $a$ is complex, then $\operatorname{Re} \beta > |\operatorname{Im} a|$.]

3. $$\int_0^{\infty} e^{-\beta x^2} \sin ax^2 \cos bx \, dx = -\frac{1}{2} \sqrt{\frac{\pi}{\beta^2 + a^2}} e^{-A\beta} (B \sin Aa - C \cos Aa)$$
$$= \frac{\sqrt{\pi}}{2 \sqrt[4]{\beta^2 + a^2}} \exp{\left(-\frac{\beta b^2}{4(\beta^2 + a^2)}\right)} \sin{\left\{\frac{1}{2} \arctan \frac{a}{\beta} - \frac{ab^2}{4(\beta^2 + a^2)}\right\}}$$
LI (263)(10), GW (337)(5)
