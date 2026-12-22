# Euler's Integrals of the First and Second Kinds
**898** ... **8.341**

**8.34 The logarithm of the gamma function**

**8.341** Integral representation:

1. $$\ln \Gamma(z) = \left(z - \frac{1}{2}\right) \ln z - z + \frac{1}{2} \ln 2\pi + \int_0^\infty \left(\frac{1}{2} - \frac{1}{t} + \frac{1}{e^t - 1}\right) \frac{e^{-tz}}{t} \, dt$$
$$[\operatorname{Re} z > 0] \quad \mathrm{WH}$$

2.$^{11}$ $$\ln \Gamma(z) = z \ln z - z - \frac{1}{2} \ln z + \ln \sqrt{2\pi} + 2 \int_0^\infty \frac{\arctan \frac{t}{z}}{e^{2\pi t} - 1} \, dt$$
$$\left[\operatorname{Re} z > 0 \ \text{and} \ \arctan w = \int_0^w \frac{du}{1 + u^2} \ \text{is taken over a rectangular path in the } w\text{-plane}\right] \quad \mathrm{WH}$$

3. $$\ln \Gamma(z) = \int_0^\infty \left\{ \frac{e^{-zt} - e^{-t}}{1 - e^{-t}} + (z - 1)e^{-t} \right\} \frac{dt}{t} \quad [\operatorname{Re} z > 0] \quad \mathrm{WH}$$

4. $$\ln \Gamma(z) = \int_0^\infty \left\{ (z - 1)e^{-t} + \frac{(1 + t)^{-z} - (1 + t)^{-1}}{\ln(1 + t)} \right\} \frac{dt}{t}$$
$$[\operatorname{Re} z > 0] \quad \mathrm{WH}$$

5. $$\ln \Gamma(x) = \frac{\ln \pi - \ln \sin \pi x}{2} + \frac{1}{2} \int_0^\infty \left\{ \frac{\sinh\left(\frac{1}{2} - x\right) t}{\sinh \frac{t}{2}} - (1 - 2x)e^{-t} \right\} \frac{dt}{t}$$
$$[0 < x < 1] \quad \mathrm{WH}$$

6. $$\ln \Gamma(z) = \int_0^1 \left\{ \frac{t^z - t}{t - 1} - t(z - 1) \right\} \frac{dt}{t \ln t} \quad [\operatorname{Re} z > 0] \quad \mathrm{WH}$$

7. $$\ln \Gamma(z) = \int_0^\infty \left[ (z - 1)e^{-t} + \frac{e^{-tz} - e^{-t}}{1 - e^{-t}} \right] \frac{dt}{t} \quad [\operatorname{Re} z > 0] \quad \mathrm{NH}\ 187(7)$$

See also **3.427** 9, **3.554** 5.

**8.342** Series representations:

1.$^{11}$
$$\begin{aligned} \ln \Gamma(z + 1) &= \frac{1}{2}\left[\ln\left(\frac{\pi z}{\sin \pi z}\right) - \ln \frac{1 + z}{1 - z}\right] + (1 - C)z + \sum_{k=1}^{\infty} \frac{1 - \zeta(2k + 1)}{2k + 1} z^{2k+1} \\ &= -Cz + \sum_{k=2}^{\infty} (-1)^k \frac{z^k}{k} \zeta(k) \end{aligned}$$
$$[\,|z| < 1\,] \quad \mathrm{NH}\ 38(16,\ 12)$$

2. $$\ln \Gamma(1 + x) = \frac{1}{2} \ln \frac{\pi x}{\sin \pi x} - Cx - \sum_{n=1}^{\infty} \frac{x^{2n+1}}{2n + 1} \zeta(2n + 1)$$
$$[\,|x| < 1\,] \quad \mathrm{NH}\ 38(14)$$

**8.343**

1. $$\ln \Gamma(x) = \ln \sqrt{2\pi} + \sum_{n=1}^{\infty} \left\{ \frac{1}{2n} \cos 2n\pi x + \frac{1}{n\pi} (C + \ln 2n\pi) \sin 2n\pi x \right\}$$
$$[0 < x < 1] \quad \mathrm{FI}\ \mathrm{III}\ 558$$
