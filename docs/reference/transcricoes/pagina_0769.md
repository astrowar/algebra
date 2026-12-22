# Bessel Functions
**720** ... **6.673**

8. $$\begin{aligned} \int_0^\infty K_0(ax)\, I_0(bx) \cos(cx)\, dx &= \frac{1}{\sqrt{c^2+(a+b)^2}}\; \boldsymbol{K}\left\{ \frac{2\sqrt{ab}}{\sqrt{c^2+(a+b)^2}} \right\} \\ &\qquad [\operatorname{Re} a > |\operatorname{Re} b|, \quad c > 0] \qquad \text{ET I 49(46)} \end{aligned}$$

9. $$\begin{aligned} \int_0^\infty \cos(2ax)\; J_0(x)\; Y_0(x)\, dx &= -\frac{1}{\pi}\; \boldsymbol{K}(a) \qquad [0 < a < 1] \\ &= -\frac{1}{\pi a}\; \boldsymbol{K}\left(\frac{1}{a}\right) \qquad [a > 1] \\ &\qquad \text{ET II 348(61)} \end{aligned}$$

10. $$\begin{aligned} \int_0^\infty \cos(2ax)\; [Y_0(x)]^2\, dx &= \frac{1}{\pi}\; \boldsymbol{K}\left(\sqrt{1-a^2}\right) \qquad [0 < a < 1] \\ &= \frac{2}{\pi a}\; \boldsymbol{K}\left(\sqrt{1-\frac{1}{a^2}}\right) \qquad [a > 1] \\ &\qquad \text{ET II 348(62)} \end{aligned}$$

**6.673**

1. $$\begin{aligned} \int_0^\infty \left[ J_\nu(ax) \cos\left(\frac{\nu\pi}{2}\right) - Y_\nu(ax) \sin\left(\frac{\nu\pi}{2}\right) \right] \sin(bx)\, dx \\ &= 0 \qquad [0 < b < a, \quad |\operatorname{Re} \nu| < 2] \\ &= \frac{1}{2a^\nu \sqrt{b^2-a^2}} \left\{ \left[ b + (b^2-a^2)^{\frac{1}{2}} \right]^\nu + \left[ b - (b^2-a^2)^{\frac{1}{2}} \right]^\nu \right\} \qquad [0 < a < b, \quad |\operatorname{Re} \nu| < 2] \\ &\qquad \text{ET I 104(39)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty \left[ Y_\nu(ax) \cos\left(\frac{\nu\pi}{2}\right) + J_\nu(ax) \sin\left(\frac{\nu\pi}{2}\right) \right] \cos(bx)\, dx \\ &= 0 \qquad [0 < b < a, \quad |\operatorname{Re} \nu| < 1] \\ &= -\frac{1}{2a^\nu \sqrt{b^2-a^2}} \left\{ \left[ b + (b^2-a^2)^{\frac{1}{2}} \right]^\nu + \left[ b - (b^2-a^2)^{\frac{1}{2}} \right]^\nu \right\} \qquad [0 < a < b, \quad |\operatorname{Re} \nu| < 1] \\ &\qquad \text{ET I 48(32)} \end{aligned}$$

3.* $$\int_0^{\pi/2} [\cos x\; I_0(a \cos x) + I_1(a \cos x)]\, dx = \frac{e^a - 1}{a}$$

**6.674**

1. $$\begin{aligned} \int_0^a \sin(a-x)\; J_\nu(x)\, dx &= a\, J_{\nu+1}(a) - 2\nu \sum_{n=0}^\infty (-1)^n\, J_{\nu+2n+2}(a) \\ &\qquad [\operatorname{Re} \nu > -1] \qquad \text{ET II 334(12)} \end{aligned}$$

2. $$\begin{aligned} \int_0^a \cos(a-x)\; J_\nu(x)\, dx &= a\, J_\nu(a) - 2\nu \sum_{n=0}^\infty (-1)^n\, J_{\nu+2n+1}(a) \\ &\qquad [\operatorname{Re} \nu > -1] \qquad \text{ET II 336(23)} \end{aligned}$$

3. $$\begin{aligned} \int_0^a \sin(a-x)\; J_{2n}(x)\, dx &= a\, J_{2n+1}(a) + (-1)^n 2n \left[ \cos a - J_0(a) - 2 \sum_{m=1}^n (-1)^m\, J_{2m}(a) \right] \\ &\qquad [n = 0, 1, 2, \ldots] \qquad \text{ET II 334(10)} \end{aligned}$$
