# Bessel Functions
**674** ... **6.551**

6. $$\begin{aligned} \int_0^\infty K_\nu\left(\frac{a}{x}\right) J_\nu\left(\frac{x}{b}\right) \frac{dx}{x^2} &= \frac{i}{a}\left[e^{\frac{1}{2}\nu\pi i} K_{2\nu}\left(e^{\frac{1}{4}\pi i}\frac{2\sqrt{a}}{\sqrt{b}}\right) - e^{-\frac{1}{2}\nu\pi i} K_{2\nu}\left(e^{-\frac{1}{4}\pi i}\frac{2\sqrt{a}}{\sqrt{b}}\right)\right] \\ &\quad \left[\operatorname{Re} a > 0,\quad b>0,\quad |\operatorname{Re}\nu| < \frac{5}{2}\right] \end{aligned}$$

ET II 70(19)

7. $$\begin{aligned} \int_0^\infty K_\nu\left(\frac{a}{x}\right) Y_\nu\left(\frac{x}{b}\right) \frac{dx}{x^2} &= \frac{2}{a}\left[\sin\left(\frac{3}{2}\pi\nu\right)\operatorname{kei}_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}}\right) - \cos\left(\frac{3}{2}\pi\nu\right)\operatorname{ker}_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}}\right)\right] \\ &\quad \left[\operatorname{Re} a > 0,\quad b>0,\quad |\operatorname{Re}\nu| < \frac{5}{2}\right] \end{aligned}$$

ET II 113(29)

8. $$\int_0^\infty K_\nu\left(\frac{a}{x}\right) K_\nu\left(\frac{x}{b}\right) \frac{dx}{x^2} = \frac{\pi}{a} K_{2\nu}\left(\frac{2\sqrt{a}}{\sqrt{b}}\right) \qquad [\operatorname{Re} a > 0,\quad \operatorname{Re} b > 0] \qquad \text{ET II 146(55)}$$

**6.55 Combinations of Bessel functions and algebraic functions**

**6.551**$^{10}$

1. $$\begin{aligned} \int_0^1 x^{1/2} J_\nu(xy)\, dx &= \sqrt{2} y^{-3/2} \frac{\Gamma\left(\frac{3}{4}+\frac{1}{2}\nu\right)}{\Gamma\left(\frac{1}{4}+\frac{1}{2}\nu\right)} \\ &\quad + y^{-1/2}\left[\left(\nu-\frac{1}{2}\right) J_\nu(y) S_{-1/2,\nu-1}(y) - J_{\nu-1}(y) S_{1/2,\nu}(y)\right] \\ &\quad \left[y>0,\quad \operatorname{Re}\nu > -\frac{3}{2}\right] \end{aligned}$$

ET II 21(1)

2. $$\begin{aligned} \int_1^\infty x^{1/2} J_\nu(xy)\, dx &= y^{-1/2}\left[J_{\nu-1}(y) S_{1/2,\nu}(y) + \left(\frac{1}{2}-\nu\right) J_\nu(y) S_{-1/2,\nu-1}(y)\right] \\ &\quad [y>0] \end{aligned}$$

ET II 22(2)

**6.552**

1. $$\int_0^\infty J_\nu(xy)\frac{dx}{(x^2+a^2)^{1/2}} = I_{\nu/2}\left(\frac{1}{2}ay\right) K_{\nu/2}\left(\frac{1}{2}ay\right) \qquad [\operatorname{Re} a > 0,\quad y>0,\quad \operatorname{Re}\nu > -1]$$

ET II 23(11), WA 477(3), MO 44

2. $$\begin{aligned} \int_0^\infty Y_\nu(xy)\frac{dx}{(x^2+a^2)^{1/2}} &= -\frac{1}{\pi}\sec\left(\frac{1}{2}\nu\pi\right) K_{\nu/2}\left(\frac{1}{2}ay\right)\left[K_{\nu/2}\left(\frac{1}{2}ay\right) + \pi\sin\left(\frac{1}{2}\nu\pi\right) I_{\nu/2}\left(\frac{1}{2}ay\right)\right] \\ &\quad [y>0,\quad \operatorname{Re} a > 0,\quad |\operatorname{Re}\nu| < 1] \end{aligned}$$

ET II 100(18)

3. $$\begin{aligned} \int_0^\infty K_\nu(xy)\frac{dx}{(x^2+a^2)^{1/2}} &= \frac{\pi^2}{8}\sec\left(\frac{1}{2}\nu\pi\right)\left\{\left[J_{\nu/2}\left(\frac{1}{2}ay\right)\right]^2 + \left[Y_{\nu/2}\left(\frac{1}{2}ay\right)\right]^2\right\} \\ &\quad [\operatorname{Re} a > 0,\quad \operatorname{Re} y > 0,\quad |\operatorname{Re}\nu| < 1] \end{aligned}$$

ET II 128(6)

4. $$\int_0^1 J_\nu(xy)\frac{dx}{(1-x^2)^{1/2}} = \frac{\pi}{2}\left[J_{\nu/2}\left(\frac{1}{2}y\right)\right]^2 \qquad [y>0,\quad \operatorname{Re}\nu > -1] \qquad \text{ET II 24(22)a}$$

5. $$\int_0^1 Y_0(xy)\frac{dx}{(1-x^2)^{1/2}} = \frac{\pi}{2} J_0\left(\frac{1}{2}y\right) Y_0\left(\frac{1}{2}y\right) \qquad [y>0] \qquad \text{ET II 102(26)a}$$

6. $$\int_1^\infty J_\nu(xy)\frac{dx}{(x^2-1)^{1/2}} = -\frac{\pi}{2} J_{\nu/2}\left(\frac{1}{2}y\right) Y_{\nu/2}\left(\frac{1}{2}y\right) \qquad [y>0] \qquad \text{ET II 24(23)a}$$
