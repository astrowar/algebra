# Bessel Functions and Functions Associated with Them
**914** ... **8.415**

- For an integral representation of $J_0(z)$, see **3.714 2**, **3.753 2, 3**, and **4.124**.
- For an integral representation of $J_1(z)$, see **3.697**, **3.711**, **3.752 2**, and **3.753 5**.

**8.415**

1. $$Y_0(x) = \frac{4}{\pi^2} \int_0^1 \frac{\arcsin t}{\sqrt{1 - t^2}} \sin(xt) \, dt - \frac{4}{\pi^2} \int_1^\infty \frac{\ln \left(t + \sqrt{t^2 - 1}\right)}{\sqrt{t^2 - 1}} \sin(xt) \, dt$$
   $$[x > 0]$$
   MO 37

2. $$Y_\nu(x) = -2 \frac{\left(\frac{x}{2}\right)^{-\nu}}{\Gamma\left(\frac{1}{2} - \nu\right) \Gamma\left(\frac{1}{2}\right)} \int_1^\infty \frac{\cos xt}{(t^2 - 1)^{\nu + \frac{1}{2}}} \, dt$$
   $$\left[-\frac{1}{2} < \operatorname{Re} \nu < \frac{1}{2}, \quad x > 0\right]$$
   KU 89(28)a, MO 38

3. $$Y_\nu(x) = -\frac{2}{\pi} \int_0^\infty \cos \left(x \cosh t - \frac{\nu \pi}{2}\right) \cosh \nu t \, dt$$
   $$[-1 < \operatorname{Re} \nu < 1, \quad x > 0]$$
   WA 199(13)

4.<sup>8</sup> $$Y_\nu(z) = \frac{1}{\pi} \int_0^\pi \sin \left(z \sin \theta - \nu \theta\right) \, d\theta - \frac{1}{\pi} \int_0^\infty \left(e^{\nu t} + e^{-\nu t} \cos \nu \pi\right) e^{-z \sinh t} \, dt$$
   $$[\operatorname{Re} z > 0]$$
   WA 197(1)

5. $$Y_\nu(z) = \frac{2 \left(\frac{z}{2}\right)^\nu}{\Gamma\left(\nu + \frac{1}{2}\right) \Gamma\left(\frac{1}{2}\right)} \left[ \int_0^{\pi/2} \sin \left(z \sin \theta\right) \cos^{2\nu} \theta \, d\theta - \int_0^\infty e^{-z \sinh \theta} \cosh^{2\nu} \theta \, d\theta \right]$$
   $$\left[\operatorname{Re} \nu > -\frac{1}{2}, \quad \operatorname{Re} z > 0\right]$$
   WA 181(5)a

6. $$Y_\nu(z) = -\frac{2^{\nu+1} z^\nu}{\Gamma\left(\nu + \frac{1}{2}\right) \Gamma\left(\frac{1}{2}\right)} \int_0^{\frac{\pi}{2}} \frac{\cos^{\nu - \frac{1}{2}} \theta \cos \left(z - \nu \theta + \frac{1}{2} \theta\right)}{\sin^{2\nu+1} \theta} e^{-2z \cot \theta} \, d\theta$$
   $$\left[|\arg z| < \frac{\pi}{2}, \quad \operatorname{Re} \left(\nu + \frac{1}{2}\right) > 0\right]$$
   WA 186(8)

For an integral representation of $Y_0(z)$, see **3.714 3**, **3.753 4**, **3.864**. See also **3.865 3**.

## 8.42 Integral representations of the functions $H_\nu^{(1)}(z)$ and $H_\nu^{(2)}(z)$

**8.421**

1. $$\begin{aligned} H_\nu^{(1)}(x) &= \frac{e^{-\frac{\nu \pi i}{2}}}{\pi i} \int_{-\infty}^\infty e^{ix \cosh t - \nu t} \, dt \\ &= \frac{2e^{-\frac{\nu \pi i}{2}}}{\pi i} \int_0^\infty e^{ix \cosh t} \cosh \nu t \, dt \end{aligned}$$
   $$[-1 < \operatorname{Re} \nu < 1, \quad x > 0]$$
   WA 199(10)

2. $$\begin{aligned} H_\nu^{(2)}(x) &= -\frac{e^{\frac{\nu \pi i}{2}}}{\pi i} \int_{-\infty}^\infty e^{-ix \cosh t - \nu t} \, dt \\ &= -\frac{2e^{\frac{\nu \pi i}{2}}}{\pi i} \int_0^\infty e^{-ix \cosh t} \cosh \nu t \, dt \end{aligned}$$
   $$[-1 < \operatorname{Re} \nu < 1, \quad x > 0]$$
   WA 199(11)
