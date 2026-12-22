# Multiple Integrals
**610** ... **4.614**

4.614 $$\int_0^{\pi/2} d\varphi \int_0^{2R\cos\varphi} f(r,\varphi)\, dr = \int_0^{2R} dr \int_0^{\arccos \frac{r}{2R}} f(r,\varphi)\, d\varphi$$

4.615 $$\int_0^R dx \int_0^{\sqrt{R^2-x^2}} f(x,y)\, dy = \int_0^{\pi/2} d\varphi \int_0^R f\, (r\cos\varphi, r\sin\varphi)\, r\, dr$$

4.616 $$\int_0^{2R} dx \int_0^{\sqrt{2R-x^2}} f(x,y)\, dy = \int_0^{\pi/2} d\varphi \int_0^{2R\cos\varphi} f\, (r\cos\varphi, r\sin\varphi)\, r\, dr$$

4.617 $$\begin{aligned} \int_\alpha^\beta dx \int_{\varphi_1(x)}^{\varphi_2(x)} f(x,y)\, dy = \int_0^\beta dx \int_0^{\varphi_2(x)} f(x,y)\, dy &- \int_0^\beta dx \int_0^{\varphi_1(x)} f(x,y)\, dy - \int_0^\alpha dx \int_0^{\varphi_2(x)} f(x,y)\, dy \\ &+ \int_0^\alpha dx \int_0^{\varphi_1(x)} f(x,y)\, dy \end{aligned}$$
$$[\varphi_1(x) \le \varphi_2(x) \ \text{for}\ \alpha \le x \le \beta]$$

4.618 $$\begin{aligned} \int_0^\gamma dx \int_0^{\varphi(x)} f(x,y)\, dy = \int_0^\gamma dx \int_0^1 f\,[x, z\varphi(x)]\, \varphi(x)\, dz \quad & [y = z\varphi(x)] \\ = \gamma \int_0^1 dz \int_0^{\varphi(\gamma z)} f(\gamma z, y)\, dy \quad & [x = \gamma z] \end{aligned}$$

4.619 $$\begin{aligned} \int_{x_0}^{x_1} dx \int_{y_0}^{y_1} f(x,y)\, dy = \int_{x_0}^{x_1} dx \int_0^1 (y_1 - y_0)\, f\,[x, y_0 + (y_1 - y_0)\, t]\, dt \end{aligned}$$
$$[y = y_0 + (y_1 - y_0)\, t]$$

**4.62 Double and triple integrals with constant limits**

**4.620** General formulas

1. $$\int_0^\pi d\omega \int_0^\infty f'\, (p\cosh x + q\cos\omega \sinh x)\sinh x\, dx = -\frac{\pi \operatorname{sign} p}{\sqrt{p^2 - q^2}} f\left(\operatorname{sign} p \sqrt{p^2 - q^2}\right)$$
$$\left[p^2 > q^2, \quad \lim_{x\to+\infty} f(x) = 0\right] \quad \text{LO III 389}$$
