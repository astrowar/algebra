# Bessel Functions
**718** ... **6.671**

5. $$\begin{aligned} \int_0^\infty K_\nu(ax) \sin(bx) \, dx \\ = \frac{1}{4}\pi a^{-\nu} \operatorname{cosec}\left(\frac{\nu\pi}{2}\right) (a^2+b^2)^{-\frac{1}{2}} \left\{ \left[(b^2+a^2)^{\frac{1}{2}} + b\right]^\nu - \left[(b^2+a^2)^{\frac{1}{2}} - b\right]^\nu \right\} \\ [\operatorname{Re} a > 0,\quad b > 0,\quad |\operatorname{Re} \nu| < 2,\quad \nu \neq 0] \quad \text{ET I 105(48)} \end{aligned}$$

6. $$\begin{aligned} \int_0^\infty K_\nu(ax) \cos(bx) \, dx \\ = \frac{\pi}{4} (b^2+a^2)^{-\frac{1}{2}} \sec\left(\frac{\nu\pi}{2}\right) \left\{ a^{-\nu} \left[b + (b^2+a^2)^{\frac{1}{2}}\right]^\nu + a^\nu \left[b + (b^2+a^2)^{\frac{1}{2}}\right]^{-\nu} \right\} \\ [\operatorname{Re} a > 0, b > 0, |\operatorname{Re} \nu| < 1] \quad \text{ET I 49(40)} \end{aligned}$$

7. $$\begin{aligned} \int_0^\infty J_0(ax) \sin(bx) \, dx &= 0 & [0 < b < a] \\ &= \frac{1}{\sqrt{b^2-a^2}} & [0 < a < b] \end{aligned}$$
ET I 99(1)

8. $$\begin{aligned} \int_0^\infty J_0(ax) \cos(bx) \, dx &= \frac{1}{\sqrt{a^2-b^2}} & [0 < b < a] \\ &= \infty & [a = b] \\ &= 0 & [0 < a < b] \end{aligned}$$
ET I 43(1)

9. $$\begin{aligned} \int_0^\infty J_{2n+1}(ax) \sin(bx) \, dx &= (-1)^n \frac{1}{\sqrt{a^2-b^2}} \, T_{2n+1}\left(\frac{b}{a}\right) & [0 < b < a] \\ &= 0 & [0 < a < b] \end{aligned}$$
ET I 99(2)

10. $$\begin{aligned} \int_0^\infty J_{2n}(ax) \cos(bx) \, dx &= (-1)^n \frac{1}{\sqrt{a^2-b^2}} \, T_{2n}\left(\frac{b}{a}\right) & [0 < b < a] \\ &= 0 & [0 < a < b] \end{aligned}$$
ET I 43(2)

11. $$\begin{aligned} \int_0^\infty Y_0(ax) \sin(bx) \, dx &= \frac{2 \arcsin\left(\frac{b}{a}\right)}{\pi\sqrt{a^2-b^2}} & [0 < b < a] \\ &= \frac{2}{\pi} \frac{1}{\sqrt{b^2-a^2}} \ln\left[\frac{b}{a} - \sqrt{\frac{b^2}{a^2}-1}\right] & [0 < a < b] \end{aligned}$$
ET I 103(31)

12. $$\begin{aligned} \int_0^\infty Y_0(ax) \cos(bx) \, dx &= 0 & [0 < b < a] \\ &= -\frac{1}{\sqrt{b^2-a^2}} & [0 < a < b] \end{aligned}$$
ET I 47(28)
