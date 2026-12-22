# Integral representations of the functions $J_\nu(z)$ and $N_\nu(z)$
**913** ... **8.414**

13.$^{10}$
$$J_\nu(z) = \frac{1}{\pi}\int_0^\pi \cos\left(\nu\theta - z\sin\theta\right)\,d\theta - \frac{\sin\nu\pi}{\pi}\int_0^\infty e^{-\nu\theta - z\sinh\theta}\,d\theta$$
$$[\operatorname{Re} z > 0]$$
WA 195(4)

14.
$$J_\nu(z) = \frac{e^{\pm\nu\pi i}}{\pi}\left[\int_0^\pi \cos\left(\nu\theta + z\sin\theta\right)\,d\theta - \sin\nu\pi\int_0^\infty e^{-\nu\theta + z\sinh\theta}\,d\theta\right]$$
$$\left[\text{for } \frac{\pi}{2} < |\arg z| < \pi, \text{ with the upper sign taken for } |\arg z| > \frac{\pi}{2}\right.$$
$$\left.\text{and the lower sign taken for } |\arg z| < -\frac{\pi}{2}\right]$$
WH

**8.412**

1.
$$J_\nu(z) = \frac{1}{2\pi i}\int_{-\infty}^{(0+)} t^{-\nu-1}\exp\left[\frac{z}{2}\left(t - \frac{1}{t}\right)\right]dt$$
$$\left[|\arg z| < \frac{\pi}{2}\right]$$
WH, WA 195(2)

2.
$$J_\nu(z) = \frac{z^\nu}{2^{\nu+1}\pi i}\int_{-\infty}^{(0+)} t^{-\nu-1}\exp\left(t - \frac{z^2}{4t}\right)dt$$
WA 195(1)

3.$^{8}$
$$J_\nu(z) = \frac{z^\nu}{2^{\nu+1}\pi i}\sum_{k=1}^\infty \frac{(-1)^k z^{2k}}{2^{2k}k!}\int_{-\infty}^{(0+)} e^t t^{-\nu-k-1}\,dt$$
WA 195(1)

4.
$$J_\nu(x) = \frac{1}{2\pi i}\int_{-i\infty}^{i\infty} \frac{\Gamma(-t)}{\Gamma(\nu + t + 1)}\left(\frac{x}{2}\right)^{\nu+2t}dt$$
$$[\operatorname{Re}\nu > 0,\quad x > 0]$$
WA 214(7)

5.$^{7}$
$$J_\nu(z) = \frac{\Gamma\left(\frac{1}{2}-\nu\right)\left(\frac{z}{2}\right)^\nu}{2\pi i\,\Gamma\left(\frac{1}{2}\right)}\int_A^{(1+,-1-)} (t^2 - 1)^{\nu-\frac{1}{2}}\cos(zt)\,dt$$
$$\left[\nu \neq \frac{1}{2}, \frac{3}{2}, \ldots; \text{ The point } A \text{ falls to the right of the point } t = 1,\right.$$
$$\left.\text{and } \arg(t-1) = \arg(t+1) = 0 \text{ at the point } A\right]$$
WH

6.$^{8}$
$$J_\nu(z) = \frac{1}{2\pi}\int_{-\pi+\infty i}^{\pi+\infty i} e^{-iz\sin\theta + i\nu\theta}\,d\theta$$
$$[\operatorname{Re} z > 0]$$
$-\pi + i\infty \qquad y \qquad \pi + i\infty$
$-\pi \qquad 0 \qquad \pi$

The path of integration being taken around the semi-infinite strip $y \geq 0$, $-\pi \leq x \leq \pi$.

**8.413**$^{8}$
$$\begin{aligned} \frac{J_\nu\left(\sqrt{z^2+\zeta^2}\right)}{(z^2-\zeta^2)^{\frac{\nu}{2}}} &= \frac{1}{\pi(z+\zeta)^\nu}\left\{\int_0^\infty e^{\zeta\cos t}\cos\left(z\sin t - \nu t\right)dt\right. \\ &\quad \left.-\ \sin\nu\pi\int_0^\infty \exp\left(-z\sinh t - \zeta\cosh t - \nu t\right)dt\right\} \end{aligned}$$
$$[\operatorname{Re}(z+\zeta) > 0]$$
MO 40

**8.414**
$$\int_{2x}^\infty \frac{J_0(t)}{t}\,dt = \frac{1}{4\pi}\int_{-\frac{1}{2}-i\infty}^{-\frac{1}{2}+i\infty} \frac{\Gamma(-t)}{t\,\Gamma(1+t)}x^{2t}\,dt$$
$$[x > 0]$$
MO 41

See **3.715** 2, 9, 10, 13, 14, 19–21, **3.865** 1, 2, 4, **3.996** 4.
