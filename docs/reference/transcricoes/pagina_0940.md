# Lobachevskiy's function
**891** ... **8.262**

3. $$\int_0^\infty x^3 \operatorname{erfc}^2(x) e^{-\beta x^2} \, dx = \frac{1}{2\beta^2} \left(1 - \frac{4}{\pi} \frac{\arctan\left(\sqrt{1+\beta}\right)}{\sqrt{1+\beta}}\right)$$
$$+ \frac{1}{\beta\pi} \left( \frac{1}{(1+\beta)(\beta^2+2\beta+2)} - \frac{\arctan\left(\sqrt{1+\beta}\right)}{(1+\beta)^{\frac{3}{2}}} \right)$$
$$[\beta > 0]$$

4. $$\int_0^\infty x \operatorname{erfc}(\sqrt{x}) e^{-\beta x} \, dx = \frac{1}{\beta^2} \left[1 - \frac{1 + \frac{3}{2}\beta}{(1+\beta)^{\frac{3}{2}}}\right]$$
$$[\beta > 0]$$

5.<sup>11</sup> $$\int_0^\infty \sqrt{x} \operatorname{erfc}(\sqrt{x}) e^{-\beta x} \, dx = \frac{1}{\sqrt{\pi}} \left(\frac{1}{2} \frac{\arctan(\sqrt{\beta})}{\beta^{\frac{3}{2}}} - \frac{1}{2\beta(1+\beta)}\right)$$
$$[\beta > 0]$$

**8.259*** Integrals involving the error function and an exponential function

1. $$\int_{-\infty}^\infty e^{-px^2} \Phi(a+bx) \, dx = \sqrt{\frac{\pi}{p}} \Phi\left(\frac{a\sqrt{p}}{\sqrt{b^2+p}}\right)$$
$$[\operatorname{Re} p > 0], \quad a, b \text{ real}$$

2. $$\int_{-\infty}^\infty x^2 e^{-px^2} \Phi(a+bx) \, dx = \frac{1}{2p}\sqrt{\frac{\pi}{p}} \Phi\left(\frac{a\sqrt{p}}{\sqrt{b^2+p}}\right) - \frac{ab^2}{p(b^2+p)^{3/2}} \exp\left(-\frac{a^2p}{b^2+p}\right)$$
$$[\operatorname{Re} p > 0, \quad a, b \text{ are real}]$$

3. $$\int_{-\infty}^\infty x^{2n} e^{-px^2} \Phi(a+bx) \, dx = (-1)^n \frac{\partial^n}{\partial p^n} \left[\sqrt{\frac{\pi}{p}} \Phi\left(\frac{a\sqrt{p}}{\sqrt{b^2+p}}\right)\right]$$
$$[n = 0, 1, \dots, \quad \operatorname{Re} p > 0, \quad a, b \text{ are real}]$$

## 8.26 Lobachevskiy's function $L(x)$

**8.260** Definition:
$$L(x) = -\int_0^x \ln \cos t \, dt$$
LO III 184(10)
For integral representations of the function $L(x)$, see also **3.531** 8, **3.532** 2, **3.533**, and **4.224**.

**8.261** Representation in the form of a series:
$$L(x) = x \ln 2 - \frac{1}{2} \sum_{k=1}^\infty (-1)^{k-1} \frac{\sin 2kx}{k^2}$$
LO III 185(11)

**8.262** Functional relationships:

1. $$L(-x) = -L(x)$$
$$\left[-\frac{\pi}{2} \le x \le \frac{\pi}{2}\right]$$
LO III 185(13)

2. $$L(\pi - x) = \pi \ln 2 - L(x)$$
LO III 286

3. $$L(\pi + x) = \pi \ln 2 + L(x)$$
LO III 286

4. $$L(x) - L\left(\frac{\pi}{2} - x\right) = \left(x - \frac{\pi}{4}\right) \ln 2 - \frac{1}{2} L\left(\frac{\pi}{2} - 2x\right)$$
$$\left[0 \le x < \frac{\pi}{4}\right]$$
LO III 186(14)
