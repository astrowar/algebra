# Bessel Functions
**660** ... **6.512**

7. $$\int_0^a J_1(x)\, dx = 1 - J_0(a) \qquad [a > 0] \qquad \text{ET II 18(1)}$$

8. $$\int_a^\infty J_0(x)\, dx = 1 - a J_0(a) + \frac{\pi a}{2} \left[J_0(a) \mathbf{H}_1(a) - J_1(a) \mathbf{H}_0(a)\right]$$
$$[a > 0] \qquad \text{ET II 7(3)}$$

9. $$\int_a^\infty J_1(x)\, dx = J_0(a) \qquad [a > 0] \qquad \text{ET II 18(2)}$$

10. $$\int_a^b Y_\nu(x)\, dx = 2 \sum_{n=0}^\infty \left[Y_{\nu+2n+1}(b) - Y_{\nu+2n+1}(a)\right] \qquad \text{ET II 339(46)}$$

11. $$\int_0^a I_\nu(x)\, dx = 2 \sum_{n=0}^\infty (-1)^n I_{\nu+2n+1}(a) \qquad [\operatorname{Re} \nu > -1] \qquad \text{ET II 364(1)}$$

12.\* $$\int_0^\infty K_0(ax) = \frac{\pi}{2a} \qquad [a > 0]$$

13.\* $$\int_0^\infty K_0^2(ax) = \frac{\pi^2}{4a} \qquad [a > 0]$$

**6.512**

1.$^{11}$ $$\int_0^\infty J_\mu(ax)\, J_\nu(bx)\, dx = b^\nu a^{-\nu-1} \frac{\Gamma\left(\frac{\mu+\nu+1}{2}\right)}{\Gamma(\nu+1)\, \Gamma\left(\frac{\mu-\nu+1}{2}\right)}\, F\left(\frac{\mu+\nu+1}{2}, \frac{\nu-\mu+1}{2}; \nu+1; \frac{b^2}{a^2}\right)$$
$$[a > 0, \quad b > 0, \quad \operatorname{Re}(\mu+\nu) > -1, \quad b < a.$$
For $a > b$, the positions of $\mu$ and $\nu$ should be reversed.]
$$\text{ET II 48(6)}$$

2.$^{7}$ $$\begin{aligned} \int_0^\infty J_{\nu+n}(\alpha t)\, J_{\nu-n-1}(\beta t)\, dt &= \frac{\beta^{\nu-n-1} \Gamma(\nu)}{\alpha^{\nu-n} n!\, \Gamma(\nu-n)}\, F\left(\nu, -n; \nu-n; \frac{\beta^2}{\alpha^2}\right) \qquad [0 < \beta < \alpha] \\ &= (-1)^n \frac{1}{2\alpha} \qquad [0 < \beta = \alpha] \\ &= 0 \qquad [0 < \alpha < \beta] \\ &\qquad [\operatorname{Re}(\nu) > 0] \qquad \text{MO 50} \end{aligned}$$

3.$^{8}$ $$\begin{aligned} \int_0^\infty J_\nu(\alpha x)\, J_{\nu-1}(\beta x)\, dx &= \frac{\beta^{\nu-1}}{\alpha^\nu} \qquad [\beta < \alpha] \\ &= \frac{1}{2\beta} \qquad [\beta = \alpha] \\ &= 0 \qquad [\beta > \alpha] \\ &\qquad [\operatorname{Re} \nu > 0] \qquad \text{WA 444(8), KU (40)a} \end{aligned}$$

4. $$\begin{aligned} \int_0^\infty J_{\nu+2n+1}(ax)\, J_\nu(bx)\, dx &= b^\nu a^{-\nu-1} P_n^{(\nu,0)}\left(1 - \frac{2b^2}{a^2}\right) \qquad [\operatorname{Re} \nu > -1-n, \quad 0 < b < a] \\ &= 0 \qquad [\operatorname{Re} \nu > -1-n, \quad 0 < a < b] \\ &\qquad \text{ET II 47(5)} \end{aligned}$$
