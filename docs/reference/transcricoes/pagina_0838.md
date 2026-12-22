# Integration of associated Legendre functions
**789** ... **7.221**

**7.216**
$$\int_0^\infty \cos(bx)\, \Gamma(\mu + ix)\, \Gamma(\mu - ix)\, P_{-\frac{1}{2}+ix}^{\frac{1}{2}-\mu}(\cosh a)\; dx = \frac{\sqrt{\frac{\pi}{2}}\; \Gamma(\mu)\; (\sinh a)^{\mu-\frac{1}{2}}}{(\cosh a + \cosh b)^{\mu}}$$
$$[a > 0,\quad b > 0,\quad \operatorname{Re}\mu > 0]$$
ET II 330(24)

**7.217**
1. $$\begin{aligned} \int_{-\infty}^\infty \left(\nu - \frac{1}{2} + ix\right) \Gamma\left(\frac{1}{2} - ix\right) \Gamma\left(2\nu - \frac{1}{2} + ix\right) P_{\nu+ix-1}^{\frac{1}{2}-\nu}(\cos\theta)\; I_{\nu-\frac{1}{2}+ix}(a)\; K_{\nu-\frac{1}{2}+ix}(b)\; dx \\ = \sqrt{2\pi}\; (\sin\theta)^{\nu-\frac{1}{2}} \left(\frac{ab}{\omega}\right)^\nu K_\nu(\omega) \\ \left[\omega = \left(a^2 + b^2 + 2ab\cos\theta\right)^{1/2}\right] \end{aligned}$$
ET II 383(29)

2. $$\begin{aligned} \int_0^\infty x e^{\pi x} \tanh(\pi x)\; P_{-\frac{1}{2}+ix}(-\cos\theta)\; H_{ix}^{(2)}(ka)\; H_{ix}^{(2)}(kb)\; dx &= -\frac{2(ab)^{1/2}}{\pi R} e^{-ikR}; \\ R &= \left(a^2 + b^2 - 2ab\cos\theta\right)^{1/2} \qquad [a > 0,\quad b > 0,\quad 0 < \theta < \pi,\quad \operatorname{Im} k \le 0] \end{aligned}$$
ET II 381(17)

3. $$\begin{aligned} \int_0^\infty x e^{\pi x} \sinh(\pi x)\; \Gamma(\nu + ix)\; \Gamma(\nu - ix)\; P_{-\frac{1}{2}+ix}^{\frac{1}{2}-\nu}(-\cos\theta)\; H_{ix}^{(2)}(a)\; H_{ix}^{(2)}(b)\; dx \\ &= i(2\pi)^{1/2}\; (\sin\theta)^{\nu-\frac{1}{2}} \left(\frac{ab}{R}\right)^\nu H_\nu^{(2)}(R) \\ R &= \left(a^2 + b^2 - 2ab\cos\theta\right)^{1/2} \qquad [a > 0,\quad b > 0,\quad 0 < \theta < \pi,\quad \operatorname{Re}\nu > 0] \end{aligned}$$
ET II 381 (18)

4. $$\begin{aligned} \int_0^\infty x \sinh(\pi x)\; \Gamma(\lambda+ix)\; \Gamma(\lambda-ix)\; K_{ix}(a)\; K_{ix}(b)\; P_{-\frac{1}{2}+ix}^{\frac{1}{2}-\lambda}(\beta)\; dx &= \frac{\pi^{1/2}}{\sqrt{2}} \left(\frac{ab}{z}\right)^\lambda (\beta^2 - 1)^{\frac{1}{2}\lambda-\frac{1}{4}} K_\lambda(z) \\ z &= \sqrt{a^2 + b^2 + 2ab\beta} \qquad \left[|\arg a| < \frac{\pi}{2}, \quad |\arg(\beta - 1)| < \pi, \quad \operatorname{Re}\lambda > 0\right] \end{aligned}$$
ET II 177(16)

**7.22 Combinations of Legendre polynomials, rational functions, and algebraic functions**

**7.221**
1. $$\begin{aligned} \int_{-1}^1 P_n(x)\, P_m(x)\; dx &= 0 \qquad [m \ne n] \\ &= \frac{2}{2n+1} \qquad [m = n] \end{aligned}$$
WH, EH I 170(8, 10)

2.$^6$ $$\begin{aligned} \int_0^1 P_n(x)\, P_m(x)\; dx &= \frac{1}{2n+1} \qquad [m = n] \\ &= 0 \qquad [n - m \text{ is even}, \quad m \ne n] \\ &= \frac{(-1)^{\frac{1}{2}(m+n-1)} m!\, n!}{2^{m+n-1} (m-n)(n+m+1) \left[\left(\frac{n}{2}\right)! \left(\frac{m-1}{2}\right)!\right]^2} \qquad [n \text{ is even}, m \text{ is odd}] \end{aligned}$$
WH

3. $$\int_0^{2\pi} P_{2n}(\cos\varphi)\; d\varphi = 2\pi \left[\binom{2n}{n} 2^{-2n}\right]^2.$$
MO 70, EH II 183(50)
