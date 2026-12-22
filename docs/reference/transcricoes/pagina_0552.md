# Trigonometric and exponentials functions and powers
**503** ... **3.953**

3. $$\int_0^\infty x^2 e^{-p^2 x^2} \sin ax \, dx = \frac{a}{4p^4} + \frac{2p^2 - a^2}{8p^5} \sum_{k=0}^\infty \frac{(-1)^k k!}{(2k+1)!} \left(\frac{a}{p}\right)^{2k+1}$$
$$[a > 0]$$
BI (362)(4)

4. $$\int_0^\infty x^2 e^{-p^2 x^2} \cos ax \, dx = \sqrt{\pi} \frac{2p^2 - a^2}{8p^5} \exp\left(-\frac{a^2}{4p^2}\right)$$
BI (362)(5)

5. $$\int_0^\infty x^3 e^{-p^2 x^2} \sin ax \, dx = \sqrt{\pi} \frac{6ap^2 - a^3}{16p^7} \exp\left(-\frac{a^2}{4p^2}\right)$$
BI (362)(6)

6.$^{3}$ $$\int_0^\infty e^{-p^2 x^2} \sin ax \frac{dx}{x} = \frac{a\sqrt{\pi}}{2p} \sum_{k=0}^\infty \frac{(-1)^k}{k!(2k+1)} \left(\frac{a}{2p}\right)^{2k} = \frac{\pi}{2} \Phi\left(\frac{a}{2p}\right)$$
BI (365)(21)

7. $$\int_0^\infty x^{\mu-1} e^{-\beta x^2} \sin \gamma x \, dx = \frac{\gamma e^{-\frac{\gamma^2}{4\beta}}}{2\beta^{\frac{\mu+1}{2}}} \Gamma\left(\frac{1+\mu}{2}\right) {}_1F_1\left(1 - \frac{\mu}{2}; \frac{3}{2}; \frac{\gamma^2}{4\beta}\right)$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \mu > -1]$$
ET I 318(10)

8.$^{10}$ $$\int_0^\infty x^{\mu-1} e^{-\beta x^2} \cos ax \, dx = \frac{1}{2} \beta^{-\mu/2} \Gamma\left(\frac{\mu}{2}\right) e^{-a^2/4\beta} {}_1F_1\left(-\frac{\mu}{2} + \frac{1}{2}; \frac{1}{2}; \frac{a^2}{4\beta}\right)$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \mu > 0, \quad a > 0]$$
ET I 320(30)

9. $$\begin{aligned} \int_0^\infty x^{2n} e^{-\beta^2 x^2} \cos ax \, dx &= (-1)^n \frac{\sqrt{\pi}}{2^{n+1} \beta^{2n+1}} \exp\left(-\frac{a^2}{8\beta^2}\right) D_{2n}\left(\frac{a}{\beta\sqrt{2}}\right) \\ &= (-1)^n \frac{\sqrt{\pi}}{(2\beta)^{2n+1}} \exp\left(-\frac{a^2}{4\beta^2}\right) H_{2n}\left(\frac{a}{2\beta}\right) \end{aligned}$$
$$\left[|\operatorname{arg} \beta| < \frac{\pi}{4}, \quad a > 0\right]$$
WH, ET I 15(13)

10. $$\begin{aligned} \int_0^\infty x^{2n+1} e^{-\beta^2 x^2} \sin ax \, dx &= (-1)^n \frac{\sqrt{\pi}}{2^{n+\frac{3}{2}} \beta^{2n+2}} \exp\left(-\frac{a^2}{8\beta^2}\right) D_{2n+1}\left(\frac{a}{\beta\sqrt{2}}\right) \\ &= (-1)^n \frac{\sqrt{\pi}}{(2\beta)^{2n+2}} \exp\left(-\frac{a^2}{4\beta^2}\right) H_{2n+1}\left(\frac{a}{2\beta}\right) \end{aligned}$$
$$\left[|\operatorname{arg} \beta| < \frac{\pi}{4}, \quad a > 0\right]$$
WH, ET I 74(23)

**3.953**

1. $$\begin{aligned} \int_0^\infty x^{\mu-1} e^{-\gamma x - \beta x^2} \sin ax \, dx &= -\frac{i}{2(2\beta)^{\frac{\mu}{2}}} \exp\left(\frac{\gamma^2 - a^2}{8\beta}\right) \Gamma(\mu) \Bigg\{ \exp\left(-\frac{ia\gamma}{4\beta}\right) D_{-\mu}\left(\frac{\gamma - ia}{\sqrt{2\beta}}\right) \\ &\quad - \exp\left(\frac{ia\gamma}{4\beta}\right) D_{-\mu}\left(\frac{\gamma + ia}{\sqrt{2\beta}}\right) \Bigg\} \end{aligned}$$
$$[\operatorname{Re} \mu > -1, \quad \operatorname{Re} \beta > 0, \quad a > 0]$$
ET I 318(11)

2. $$\begin{aligned} \int_0^\infty x^{\mu-1} e^{-\gamma x - \beta x^2} \cos ax \, dx &= \frac{1}{2(2\beta)^{\frac{\mu}{2}}} \exp\left(\frac{\gamma^2 - a^2}{8\beta}\right) \Gamma(\mu) \Bigg\{ \exp\left(-\frac{ia\gamma}{4\beta}\right) D_{-\mu}\left(\frac{\gamma - ia}{\sqrt{2\beta}}\right) \\ &\quad + \exp\left(\frac{ia\gamma}{4\beta}\right) D_{-\mu}\left(\frac{\gamma + ia}{\sqrt{2\beta}}\right) \Bigg\} \end{aligned}$$
$$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \beta > 0, \quad a > 0]$$
ET I 16(18)
