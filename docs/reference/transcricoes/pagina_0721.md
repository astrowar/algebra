# Bessel Functions
**672** ... **6.537**

**6.537**
$$\int_0^\infty \frac{x^2\, J_0(bx)}{x^4 + a^4}\, dx = -\frac{1}{a^2}\,\operatorname{kei}(ab) \qquad \left[b > 0,\quad |\arg a| < \frac{\pi}{4}\right]$$
MO 46a

**6.538**

1. $$\int_0^\infty J_1(ax)\, J_1(bx)\, \frac{dx}{x^2} = \frac{a+b}{\pi}\left[E\left(\frac{2i\sqrt{ab}}{|b-a|}\right) - K\left(\frac{2i\sqrt{ab}}{|b-a|}\right)\right]$$
$$[a > 0,\quad b > 0]$$
ET II 21(30)

2.$^8$ $$\int_0^\infty x^{-1}\, J_{\nu+2n+1}(x)\, J_{\nu+2m+1}(x)\, dx = 0 \qquad [m \neq n \text{ with } m,n \text{ integers},\ \nu > -1]$$
$$= (4n + 2\nu + 2)^{-1} \qquad [m = n,\quad \nu > -1]$$
EH II 64

**6.539**

1. $$\int_a^b \frac{dx}{x\, [J_\nu(x)]^2} = \frac{\pi}{2}\left[\frac{Y_\nu(b)}{J_\nu(b)} - \frac{Y_\nu(a)}{J_\nu(a)}\right] \qquad [J_\nu(x) \neq 0 \ \ \text{for } x \in [a,b]]$$
ET II 338(41)

2. $$\int_a^b \frac{dx}{x\, [Y_\nu(x)]^2} = \frac{\pi}{2}\left[\frac{J_\nu(a)}{Y_\nu(a)} - \frac{J_\nu(b)}{Y_\nu(b)}\right] \qquad [Y_\nu(x) \neq 0 \ \ \text{for } x \in [a,b]]$$
ET II 339(49)

3. $$\int_a^b \frac{dx}{x\, J_\nu(x)\, Y_\nu(x)} = \frac{\pi}{2}\,\ln\left[\frac{J_\nu(a)\, Y_\nu(b)}{J_\nu(b)\, Y_\nu(a)}\right]$$
ET II 339(50)

**6.541**

1. $$\begin{aligned} \int_0^\infty x\, J_\nu(ax)\, J_\nu(bx)\, \frac{dx}{x^2 + c^2} &= I_\nu(bc)\, K_\nu(ac) \qquad [0 < b < a,\quad \operatorname{Re} c > 0,\quad \operatorname{Re} \nu > -1] \\ &= I_\nu(ac)\, K_\nu(bc) \qquad [0 < a < b,\quad \operatorname{Re} c > 0,\quad \operatorname{Re} \nu > -1] \end{aligned}$$
ET II 49(10)

2.$^8$ $$\begin{aligned} \int_0^\infty x^{1-2n}\, J_\nu(ax)\, J_\nu(bx)\, \frac{dx}{x^2 + c^2} &= \left(-\frac{1}{c^2}\right)^n \left[I_\nu(bc)\, K_\nu(ac) - \frac{1}{2}\left(\frac{b}{a}\right)^\nu \frac{\pi}{\sin(\pi\nu)} \sum_{p=0}^{n-1} \frac{(a^2c^2/4)^p}{p!\, \Gamma(1-\nu+p)} \sum_{k=0}^{n-1-p} \frac{(b^2c^2/4)^k}{k!\, \Gamma(1-\nu+k)}\right] \qquad [0 < b < a] \\ &= \left(-\frac{1}{c^2}\right)^n \left[I_\nu(bc)\, K_\nu(ac) - \frac{1}{2\nu}\left(\frac{b}{a}\right)^\nu \sum_{p=0}^{n-1} \frac{(a^2c^2/4)^p}{p!\, (1-\nu)_p} \sum_{k=0}^{n-1-p} \frac{(b^2c^2/4)^k}{k!\, (1+\nu)_k}\right] \\ &\qquad [n = 1, 2, \ldots,\quad \operatorname{Re} \nu > n-1,\quad \operatorname{Re} c > 0,\quad 0 < b < a] \end{aligned}$$
