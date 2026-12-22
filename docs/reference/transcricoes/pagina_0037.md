# Use of the Tables
**xxxvi** ...

$$\operatorname{Ci}(x) = \boldsymbol{C} + \ln x + \int_{0}^{x} \frac{\cos t - 1}{t} \, dt.$$

The hyperbolic sine and cosine integrals $\operatorname{shi}(x)$ and $\operatorname{chi}(x)$ are defined by the relations

$$\operatorname{shi}(x) = \int_{0}^{x} \frac{\sinh t}{t} \, dt$$

and

$$\operatorname{chi}(x) = \boldsymbol{C} + \ln x + \int_{0}^{x} \frac{(\cosh t - 1)}{t} \, dt.$$

Some authors write

$$\operatorname{Cin}(x) = \int_{0}^{x} \frac{(1 - \cos t)}{t} \, dt$$

so that

$$\operatorname{Cin}(x) = -\operatorname{Ci}(x) + \ln x + \boldsymbol{C}.$$

The error function $\operatorname{erf}(x)$ is defined by the relation

$$\operatorname{erf}(x) = \Phi(x) = \frac{2}{\sqrt{\pi}} \int_{0}^{x} e^{-t^2} \, dt,$$

and the complementary error function $\operatorname{erfc}(x)$ is related to the error function $\operatorname{erfc}(x)$ and to $\Phi(x)$ by the expression

$$\operatorname{erfc}(x) = 1 - \operatorname{erf}(x).$$

The Fresnel integrals $S(x)$ and $C(x)$ are defined by Gradshteyn and Ryzhik as

$$S(x) = \frac{2}{\sqrt{2\pi}} \int_{0}^{x} \sin t^2 \, dt$$

and

$$C(x) = \frac{2}{\sqrt{2\pi}} \int_{0}^{x} \cos t^2 \, dt.$$

Other definitions that are in use are

$$S_{1}(x) = \int_{0}^{x} \sin \frac{\pi t^2}{2} \, dt, \qquad C_{1}(x) = \int_{0}^{x} \cos \frac{\pi t^2}{2} \, dt,$$

and

$$S_{2}(x) = \frac{1}{\sqrt{2\pi}} \int_{0}^{x} \frac{\sin t}{\sqrt{t}} \, dt, \qquad C_{2}(x) = \frac{1}{\sqrt{2\pi}} \int_{0}^{x} \frac{\cos t}{\sqrt{t}} \, dt.$$

These are related by the expressions

$$S(x) = S_{1}\left(x \sqrt{\frac{2}{\pi}}\right) = S_{2}\left(x^2\right)$$

and

$$C(x) = C_{1}\left(x \sqrt{\frac{2}{\pi}}\right) = C_{2}\left(x^2\right)$$

**Hermite and Chebyshev Orthogonal Polynomials**

The Hermite polynomials $H_n(x)$ are related to the Hermite polynomials $He_n(x)$ by the relations

$$He_n(x) = 2^{-n/2} H_n\left(\frac{x}{\sqrt{2}}\right)$$

and

$$H_n(x) = 2^{n/2} He_n\left(x\sqrt{2}\right).$$
