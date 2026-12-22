# Bessel and trigonometric functions
**717** ... **6.671**

6. $$\int_{-\infty}^{\infty} e^{2\nu s - \frac{x+y}{2}\tanh s}\, J_{2\mu}\left(\frac{\sqrt{xy}}{\cosh s}\right) \frac{ds}{\cosh s} = \frac{\Gamma\left(\frac{1}{2}+\mu+\nu\right)\Gamma\left(\frac{1}{2}+\mu-\nu\right)}{\sqrt{xy}\,[\Gamma(1+2\mu)]^2}\, M_{\nu,\mu}(x)\, M_{\nu,\mu}(y)$$
$$\left[\operatorname{Re}\left(\mp\nu + \frac{1}{2}+\mu\right) > 0\right]$$
BU 84(3b)a

**6.67–6.68 Combinations of Bessel and trigonometric functions**

**6.671**

1. $$\begin{aligned} \int_0^\infty J_\nu(\alpha x)\sin\beta x\, dx &= \frac{\sin\left(\nu\arcsin\frac{\beta}{\alpha}\right)}{\sqrt{\alpha^2-\beta^2}} \qquad [\beta<\alpha] \\ &= \infty\ \text{or}\ 0 \qquad [\beta=\alpha] \\ &= \frac{\alpha^\nu \cos\frac{\nu\pi}{2}}{\sqrt{\beta^2-\alpha^2}\left(\beta+\sqrt{\beta^2-\alpha^2}\right)^\nu} \qquad [\beta>\alpha] \\ &\qquad [\operatorname{Re}\nu>-2] \end{aligned}$$
WA 444(4)

2. $$\begin{aligned} \int_0^\infty J_\nu(\alpha x)\cos\beta x\, dx &= \frac{\cos\left(\nu\arcsin\frac{\beta}{\alpha}\right)}{\sqrt{\alpha^2-\beta^2}} \qquad [\beta<\alpha] \\ &= \infty\ \text{or}\ 0 \qquad [\beta=\alpha] \\ &= \frac{-\alpha^\nu \sin\frac{\nu\pi}{2}}{\sqrt{\beta^2-\alpha^2}\left(\beta+\sqrt{\beta^2-\alpha^2}\right)^\nu} \qquad [\beta>\alpha] \\ &\qquad [\operatorname{Re}\nu>-1] \end{aligned}$$
WA 444(5)

3. $$\begin{aligned} \int_0^\infty Y_\nu(ax)\sin(bx)\, dx &= \cot\left(\frac{\nu\pi}{2}\right)(a^2-b^2)^{-\frac{1}{2}}\sin\left[\nu\arcsin\left(\frac{b}{a}\right)\right] \qquad [0<b<a,\ |\operatorname{Re}\nu|<2] \\ &= \frac{1}{2}\operatorname{cosec}\left(\frac{\nu\pi}{2}\right)(b^2-a^2)^{-\frac{1}{2}} \\ &\quad \times \left\{ a^{-\nu}\cos(\nu\pi)\left[b-(b^2-a^2)^{\frac{1}{2}}\right]^\nu - a^\nu\left[b-(b^2-a^2)^{\frac{1}{2}}\right]^{-\nu} \right\} \qquad [0<a<b,\quad |\operatorname{Re}\nu|<2] \end{aligned}$$
ET I 103(33)

4. $$\begin{aligned} \int_0^\infty Y_\nu(ax)\cos(bx)\, dx &= \frac{\tan\left(\frac{\nu\pi}{2}\right)}{(a^2-b^2)^{\frac{1}{2}}}\cos\left[\nu\arcsin\left(\frac{b}{a}\right)\right] \qquad [0<b<a,\quad |\operatorname{Re}\nu|<1] \\ &= -\sin\left(\frac{\nu\pi}{2}\right)(b^2-a^2)^{-\frac{1}{2}}\left\{ a^{-\nu}\left[b-(b^2-a^2)^{\frac{1}{2}}\right]^\nu + \cot(\nu\pi) \right. \\ &\qquad \left. + a^\nu\left[b-(b^2-a^2)^{\frac{1}{2}}\right]^{-\nu}\operatorname{cosec}(\nu\pi) \right\} \qquad [0<a<b,\quad |\operatorname{Re}\nu|<1] \end{aligned}$$
ET I 47(29)
