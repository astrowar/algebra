# Exponentials of complicated arguments and powers
**365** ... **3.462**

7.* $$\int_0^\infty x^2 \exp\left(-a\sqrt{x^2+b^2}\right) dx = \frac{2b}{a^2} K_1(ab) + \frac{b^2}{a} K_0(ab)$$

$$[\operatorname{Re} a > 0, \quad \operatorname{Re} b > 0]$$

8.* $$\int_0^\infty x^4 \exp\left(-a\sqrt{x^2+b^2}\right) dx = \frac{12b^2}{a^3} K_2(ab) + \frac{3b^3}{a^2} K_1(ab)$$

$$[\operatorname{Re} a > 0, \quad \operatorname{Re} b > 0]$$

9.* $$\int_0^\infty x^6 \exp\left(-a\sqrt{x^2+b^2}\right) dx = \frac{90b^3}{a^4} K_3(ab) + \frac{15b^4}{a^3} K_2(ab)$$

$$[\operatorname{Re} a > 0, \quad \operatorname{Re} b > 0]$$

**3.462**

1. $$\int_0^\infty x^{\nu-1} e^{-\beta x^2 - \gamma x}\, dx = (2\beta)^{-\nu/2} \Gamma(\nu) \exp\left(\frac{\gamma^2}{8\beta}\right) D_{-\nu}\left(\frac{\gamma}{\sqrt{2\beta}}\right)$$

$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \nu > 0]$$

EH II 119(3)a, ET I 313(13)

2.$^8$ $$\int_{-\infty}^\infty x^n e^{-px^2+2qx}\, dx = \frac{1}{2^{n-1}p} \sqrt{\frac{\pi}{p}} \frac{d^{n-1}}{dq^{n-1}} \left(q e^{q^2/p}\right) \quad [p>0] \quad \text{BI (100)(8)}$$

$$= n! e^{q^2/p} \sqrt{\frac{\pi}{p}} \left(\frac{q}{p}\right)^n \sum_{k=0}^{[n/2]} \frac{1}{(n-2k)!(k)!} \left(\frac{p}{4q^2}\right)^k \quad [p>0] \quad \text{LI (100)(8)}$$

3.$^{11}$ $$\int_{-\infty}^\infty (ix)^\nu e^{-\beta^2 x^2 - iqx}\, dx = 2^{-\frac{\nu}{2}} \sqrt{\pi} \beta^{-\nu-1} \exp\left(-\frac{q^2}{8\beta^2}\right) D_\nu\left(\frac{q}{\beta\sqrt{2}}\right)$$

$$\left[\operatorname{Re} \beta^2 > 0, \quad \operatorname{Re} \nu > -1, \quad \arg ix = \frac{\pi}{2} \operatorname{sign} x\right] \quad \text{ET I 121(23)}$$

4. $$\int_{-\infty}^\infty x^n \exp\left[-(x-\beta)^2\right] dx = (2i)^{-n} \sqrt{\pi} H_n(i\beta) \quad \text{EH II 195(31)}$$

5.$^{11}$ $$\int_0^\infty x e^{-\mu x^2 - 2\nu x}\, dx = \frac{1}{2\mu} - \frac{\nu}{2\mu} \sqrt{\frac{\pi}{\mu}} e^{\frac{\nu^2}{\mu}} \left[1 - \operatorname{erf}\left(\frac{\nu}{\sqrt{\mu}}\right)\right]$$

$$\left[|\arg \nu| < \frac{\pi}{2}, \quad \operatorname{Re} \mu > 0\right] \quad \text{ET I 146(31)a}$$

6. $$\int_{-\infty}^\infty x e^{-px^2+2qx}\, dx = \frac{q}{p} \sqrt{\frac{\pi}{p}} \exp\left(\frac{q^2}{p}\right) \quad [\operatorname{Re} p > 0] \quad \text{BI (100)(7)}$$

7.$^{11}$ $$\int_0^\infty x^2 e^{-\mu x^2 - 2\nu x}\, dx = -\frac{\nu}{2\mu^2} + \sqrt{\frac{\pi}{\mu^5}} \frac{2\nu^2+\mu}{4} e^{\frac{\nu^2}{\mu}} \left[1 - \operatorname{erf}\left(\frac{\nu}{\sqrt{\mu}}\right)\right]$$

$$\left[|\arg \nu| < \frac{\pi}{2}, \quad \operatorname{Re} \mu > 0\right] \quad \text{ET I 146(32)}$$

8. $$\int_{-\infty}^\infty x^2 e^{-\mu x^2 + 2\nu x}\, dx = \frac{1}{2\mu} \sqrt{\frac{\pi}{\mu}} \left(1 + 2\frac{\nu^2}{\mu}\right) e^{\frac{\nu^2}{\mu}} \quad [|\arg \nu| < \pi, \quad \operatorname{Re} \mu > 0] \quad \text{BI (100)(8)a}$$

9.* $$\int_0^\infty e^{-\beta x^n \pm a}\, dx = \frac{e^{\pm a}}{n \beta^{1/n}} \Gamma\left(\frac{1}{n}\right) \quad [\operatorname{Re} \beta > 0, \quad \operatorname{Re} n > 0]$$
