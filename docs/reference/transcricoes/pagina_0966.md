# Integral representations of the functions $I_\nu(z)$ and $K_\nu(z)$
**917** ... **8.432**

5. $$I_\nu(z) = \frac{1}{\pi} \int_0^\pi e^{z \cos\theta} \cos\nu\theta \, d\theta - \frac{\sin\nu\pi}{\pi} \int_0^\infty e^{-z \cosh t - \nu t} \, dt$$
$$\left[ |\arg z| \le \frac{\pi}{2}, \quad \operatorname{Re}\nu > 0 \right] \quad \text{WA 201(4)}$$

See also **3.383** 2, **3.387** 1, **3.471** 6, **3.714** 5.

For an integral representation of $I_0(z)$ and $I_1(z)$, see **3.366** 1, **3.534** 3.856 6.

**The function $K_\nu(z)$**

**8.432**

1. $$K_\nu(z) = \int_0^\infty e^{-z \cosh t} \cosh\nu t \, dt$$
$$\left[ |\arg z| < \frac{\pi}{2} \ \text{or} \ \operatorname{Re} z = 0 \ \text{and} \ \nu = 0 \right] \quad \text{MO 39}$$

2. $$K_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu \Gamma\left(\frac{1}{2}\right)}{\Gamma\left(\nu + \frac{1}{2}\right)} \int_0^\infty e^{-z \cosh t} \sinh^{2\nu} t \, dt$$
$$\left[ \operatorname{Re}\nu > -\frac{1}{2}, \quad \operatorname{Re} z > 0; \ \text{or} \ \operatorname{Re} z = 0 \ \text{and} \ -\frac{1}{2} < \operatorname{Re}\nu < \frac{1}{2} \right] \quad \text{WA 190(5), WH}$$

3. $$K_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu \Gamma\left(\frac{1}{2}\right)}{\Gamma\left(\nu + \frac{1}{2}\right)} \int_1^\infty e^{-zt} \left(t^2 - 1\right)^{\nu - \frac{1}{2}} \, dt$$
$$\left[ \operatorname{Re}\left(\nu + \frac{1}{2}\right) > 0, \quad |\arg z| < \frac{\pi}{2}; \ \text{or} \ \operatorname{Re} z = 0 \ \text{and} \ \nu = 0 \right] \quad \text{WA 190(4)}$$

4. $$K_\nu(x) = \frac{1}{\cos\frac{\nu\pi}{2}} \int_0^\infty \cos(x \sinh t) \cosh\nu t \, dt$$
$$[x > 0, \quad -1 < \operatorname{Re}\nu < 1] \quad \text{WA 202(13)}$$

5. $$K_\nu(xz) = \frac{\Gamma\left(\nu + \frac{1}{2}\right) (2z)^\nu}{x^\nu \Gamma\left(\frac{1}{2}\right)} \int_0^\infty \frac{\cos xt \, dt}{(t^2 + z^2)^{\nu + \frac{1}{2}}}$$
$$\left[ \operatorname{Re}\left(\nu + \frac{1}{2}\right) \ge 0, \quad x > 0, \quad |\arg z| < \frac{\pi}{2} \right] \quad \text{WA 191(1)}$$

6.$^{11}$ $$K_\nu(z) = \frac{1}{2} \left(\frac{z}{2}\right)^\nu \int_0^\infty \frac{e^{-t - z^2/4t} \, dt}{t^{\nu+1}}$$
$$\left[ |\arg z| < \frac{\pi}{2}, \quad \operatorname{Re} z^2 > 0 \right] \quad \text{WA 203(15)}$$

7.$^{7}$ $$K_\nu(xz) = \frac{z^\nu}{2} \int_0^\infty \exp\left[ -\frac{x}{2} \left( t + \frac{z^2}{t} \right) \right] t^{-\nu - 1} \, dt$$
$$\left[ |\arg z| < \frac{\pi}{4} \ \text{or} \ |\arg z| = \frac{\pi}{4} \ \text{and} \ \operatorname{Re}\nu < 1 \right] \quad \text{MO 39}$$

8. $$K_\nu(xz) = \sqrt{\frac{\pi}{2z}} \frac{x^\nu e^{-xz}}{\Gamma\left(\nu + \frac{1}{2}\right)} \int_0^\infty e^{-xt} t^{\nu - \frac{1}{2}} \left(1 + \frac{t}{2z}\right)^{\nu - \frac{1}{2}} \, dt$$
$$\left[ |\arg z| < \pi, \quad \operatorname{Re}\nu > -\frac{1}{2}, \ x > 0 \right] \quad \text{MO 39}$$

9. $$K_\nu(xz) = \frac{\sqrt{\pi}}{\Gamma\left(\nu + \frac{1}{2}\right)} \left(\frac{x}{2z}\right)^\nu \int_0^\infty \frac{\exp\left(-x\sqrt{t^2 + z^2}\right)}{\sqrt{t^2 + z^2}} t^{2\nu} \, dt$$
$$\left[ \operatorname{Re}\nu > -\frac{1}{2}, \quad \operatorname{Re} z > 0, \quad \operatorname{Re}\sqrt{t^2 + z^2} > 0, \quad x > 0 \right] \quad \text{MO 39}$$
