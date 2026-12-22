# Bessel Functions
**734** ... **6.714**

3. $$\begin{aligned} \int_0^\infty x^{2-2\nu} \sin(2ax) \left[ J_\nu(x) \, Y_{\nu-1}(x) + Y_\nu(x) \, J_{\nu-1}(x) \right] dx \\ &= -\frac{\Gamma\left(\frac{3}{2} - \nu\right) a}{\Gamma\left(2\nu - \frac{3}{2}\right) \Gamma(2 - \nu)} \, F\left(\frac{3}{2} - \nu, \frac{5}{2} - 2\nu; 2 - \nu; a^2\right) \\ &\quad \left[\frac{1}{2} < \operatorname{Re}\nu < \frac{5}{2}, \quad 0 < a < 1\right] \quad \text{ET II 349(66)} \end{aligned}$$

**6.714**

1. $$\begin{aligned} \int_0^\infty \sin(2ax) \left[ x^\nu J_\nu(x) \right]^2 dx \\ &= \frac{a^{-2\nu} \Gamma\left(\frac{1}{2} + \nu\right)}{2\sqrt{\pi} \, \Gamma(1 - \nu)} \, F\left(\frac{1}{2} + \nu, \frac{1}{2}; 1 - \nu; a^2\right) \quad \left[0 < a < 1, \quad |\operatorname{Re}\nu| < \frac{1}{2}\right] \\ &= \frac{a^{-4\nu-1} \Gamma\left(\frac{1}{2} + \nu\right)}{2 \Gamma(1 + \nu) \Gamma\left(\frac{1}{2} - 2\nu\right)} \, F\left(\frac{1}{2} + \nu, \frac{1}{2} + 2\nu; 1 + \nu; \frac{1}{a^2}\right) \quad \left[a > 1, \quad |\operatorname{Re}\nu| < \frac{1}{2}\right] \end{aligned}$$

ET II 343(31)

2. $$\begin{aligned} \int_0^\infty \cos(2ax) \left[ x^\nu J_\nu(x) \right]^2 dx \\ &= \frac{a^{-2\nu} \Gamma(\nu)}{2\sqrt{\pi} \, \Gamma\left(\frac{1}{2} - \nu\right)} \, F\left(\nu + \frac{1}{2}, \frac{1}{2}; 1 - \nu; a^2\right) \\ &\quad + \frac{\Gamma(-\nu) \Gamma\left(\frac{1}{2} + 2\nu\right)}{2\pi \, \Gamma\left(\frac{1}{2} - \nu\right)} \, F\left(\frac{1}{2} + \nu, \frac{1}{2} + 2\nu; 1 + \nu; a^2\right) \quad \left[0 < a < 1, \quad -\frac{1}{4} < \operatorname{Re}\nu < \frac{1}{2}\right] \\ &= -\frac{\sin(\nu\pi) a^{-4\nu-1} \Gamma\left(\frac{1}{2} + 2\nu\right)}{\Gamma(1 + \nu) \Gamma\left(\frac{1}{2} - \nu\right)} \, F\left(\frac{1}{2} + \nu, \frac{1}{2} + 2\nu; 1 + \nu; \frac{1}{a^2}\right) \quad \left[a > 1, \quad -\frac{1}{4} < \operatorname{Re}\nu < \frac{1}{2}\right] \end{aligned}$$

ET II 344(33)

**6.715**

1. $$\begin{aligned} \int_0^\infty \frac{x^\nu}{x + \beta} \sin(x + \beta) \, J_\nu(x) \, dx &= \frac{\pi}{2} \sec(\nu\pi) \beta^\nu J_{-\nu}(\beta) \\ &\quad \left[|\arg \beta| < \pi, \quad |\operatorname{Re}\nu| < \frac{1}{2}\right] \quad \text{ET II 340(8)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty \frac{x^\nu}{x + \beta} \cos(x + \beta) \, J_\nu(x) \, dx &= -\frac{\pi}{2} \sec(\nu\pi) \beta^\nu Y_{-\nu}(\beta) \\ &\quad \left[|\arg \beta| < \pi, \quad |\operatorname{Re}\nu| < \frac{1}{2}\right] \quad \text{ET II 340(9)} \end{aligned}$$

**6.716**

1. $$\begin{aligned} \int_0^a x^\lambda \sin(a - x) \, J_\nu(x) \, dx &= 2a^{\lambda+1} \sum_{n=0}^\infty \frac{(-1)^n \Gamma(\nu - \lambda + 2n) \, \Gamma(\nu + \lambda + 1)}{\Gamma(\nu - \lambda) \, \Gamma(\nu + \lambda + 3 + 2n)} (\nu + 2n + 1) \, J_{\nu+2n+1}(a) \\ &\quad \left[\operatorname{Re}(\lambda + \nu) > -1\right] \quad \text{ET II 335(16)} \end{aligned}$$

2. $$\begin{aligned} \int_0^a x^\lambda \cos(a - x) \, J_\nu(x) \, dx &= \frac{a^{\lambda+1} J_\nu(a)}{\lambda + \nu + 1} + 2a^{\lambda+1} \\ &\quad \times \sum_{n=1}^\infty \frac{(-1)^n \Gamma(\nu - \lambda + 2n - 1) \, \Gamma(\nu + \lambda + 1)}{\Gamma(\nu - \lambda) \, \Gamma(\nu + \lambda + 2n + 2)} (\nu + 2n) \, J_{\nu+2n}(a) \\ &\quad \left[\operatorname{Re}(\lambda + \nu) > -1\right] \quad \text{ET II 335(26)} \end{aligned}$$
