# Bessel and trigonometric functions
**719** ... **6.672**

13. $$\int_0^\infty K_0(\beta x) \sin \alpha x \, dx = \frac{1}{\sqrt{\alpha^2 + \beta^2}} \ln \left( \frac{\alpha}{\beta} + \sqrt{\frac{\alpha^2}{\beta^2} + 1} \right)$$
$[\alpha > 0, \quad \beta > 0]$ WA 425(11)a, MO 48

14.$^8$ $$\int_0^\infty K_0(\beta x) \cos \alpha x \, dx = \frac{\pi}{2\sqrt{\alpha^2 + \beta^2}}$$
$[\alpha > 0]$ WA 425(10)a, MO 48

**6.672**

1. $$\int_0^\infty J_\nu(ax) \, J_\nu(bx) \sin(cx) \, dx$$
$$\begin{aligned} &= 0 \\ &= \frac{1}{2\sqrt{ab}} \, P_{\nu-\frac{1}{2}} \left( \frac{b^2 + a^2 - c^2}{2ab} \right) \\ &= -\frac{\cos(\nu\pi)}{\pi\sqrt{ab}} \, Q_{\nu-\frac{1}{2}} \left( -\frac{b^2 + a^2 - c^2}{2ab} \right) \end{aligned}$$
$[\operatorname{Re} \nu > -1, \quad 0 < c < b-a, \quad 0 < a < b]$
$[\operatorname{Re} \nu > -1, \quad b-a < c < b+a, \quad 0 < a < b]$
$[\operatorname{Re} \nu > -1, \quad b+a < c, \quad 0 < a < b]$
ET I 102(27)

2. $$\int_0^\infty J_\nu(x) \, J_{-\nu}(x) \cos(bx) \, dx = \frac{1}{2} P_{\nu-\frac{1}{2}} \left( \frac{1}{2}b^2 - 1 \right)$$
$$= 0$$
$[0 < b < 2]$
$[2 < b]$
ET I 46(21)

3. $$\int_0^\infty K_\nu(ax) \, K_\nu(bx) \cos(cx) \, dx = \frac{\pi^2}{4\sqrt{ab}} \sec(\nu\pi) \, P_{\nu-\frac{1}{2}} \left[ (a^2+b^2+c^2) \, (2ab)^{-1} \right]$$
$[\operatorname{Re}(a+b) > 0, \quad c > 0, \quad |\operatorname{Re} \nu| < \frac{1}{2}]$
ET I 50(51)

4. $$\int_0^\infty K_\nu(ax) \, I_\nu(bx) \cos(cx) \, dx = \frac{1}{2\sqrt{ab}} \, Q_{\nu-\frac{1}{2}} \left( \frac{a^2+b^2+c^2}{2ab} \right)$$
$[\operatorname{Re} a > |\operatorname{Re} b|, \quad c > 0, \quad \operatorname{Re} \nu > -\frac{1}{2}]$
ET I 49(47)

5. $$\int_0^\infty \sin(2ax) \left[J_\nu(x)\right]^2 \, dx = \frac{1}{2} P_{\nu-\frac{1}{2}} (1 - 2a^2)$$
$$= \frac{1}{\pi} \cos(\nu\pi) \, Q_{\nu-\frac{1}{2}} (2a^2 - 1)$$
$[0 < a < 1, \quad \operatorname{Re} \nu > -1]$
$[a > 1, \quad \operatorname{Re} \nu > -1]$
ET II 343(30)

6. $$\int_0^\infty \cos(2ax) \left[J_\nu(x)\right]^2 \, dx = \frac{1}{\pi} Q_{\nu-\frac{1}{2}} (1 - 2a^2)$$
$$= -\frac{1}{\pi} \sin(\nu\pi) \, Q_{\nu-\frac{1}{2}} (2a^2 - 1)$$
$[0 < a < 1, \quad \operatorname{Re} \nu > -\frac{1}{2}]$
$[a > 1, \quad \operatorname{Re} \nu > -\frac{1}{2}]$
ET II 344(32)

7. $$\int_0^\infty \sin(2ax) \, J_0(x) \, Y_0(x) \, dx = 0$$
$$= -\frac{\boldsymbol{K}\left[(1-a^{-2})^{\frac{1}{2}}\right]}{\pi a}$$
$[0 < a < 1]$
$[a > 1]$
ET II 348(60)
