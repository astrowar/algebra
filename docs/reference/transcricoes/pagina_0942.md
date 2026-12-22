# The gamma function (Euler's integral of the second kind): $\Gamma(z)$
**893** ... **8.315**

7. $$\begin{aligned} \Gamma(z) &= \frac{\left(\sqrt{a^2+b^2}\right)^z}{\cos\left(z \arctan \frac{b}{a}\right)} \int_0^\infty e^{-at} \cos(bt) t^{z-1} \, dt \qquad \text{NH 152(1)a} \\ &= \frac{\left(\sqrt{a^2+b^2}\right)^z}{\sin\left(z \arctan \frac{b}{a}\right)} \int_0^\infty e^{-at} \sin(bt) t^{z-1} \, dt \qquad \text{NH 152(2)} \end{aligned}$$

$$[a > 0, \quad b \geq 0, \quad \operatorname{Re} z > 0]$$

8. $$\begin{aligned} \Gamma(z) &= \frac{b^z}{\cos \frac{\pi z}{2}} \int_0^\infty \cos(bt) t^{z-1} \, dt \\ &= \frac{b^z}{\sin \frac{\pi z}{2}} \int_0^\infty \sin(bt) t^{z-1} \, dt \end{aligned}$$

$$[b > 0, \quad 0 < \operatorname{Re} z < 1] \qquad \text{NH 152(5)}$$

9. $$\Gamma(z) = \int_0^\infty e^{-t} (t - z) t^{z-1} \ln t \, dt$$

$$[\operatorname{Re} z > 0] \qquad \text{NH 173(7)}$$

10. $$\Gamma(z) = \int_{-\infty}^\infty \exp\left(zt - e^t\right) \, dt$$

$$[\operatorname{Re} z > 0] \qquad \text{NH 145(14)}$$

11.$^{11}$ $$\Gamma(x) \cos \alpha x = \lambda^x \int_0^\infty t^{x-1} e^{-\lambda t \cos \alpha} \cos(\lambda t \sin \alpha) \, dt$$

$$\left[\lambda > 0, \quad x > 0, \quad -\frac{\pi}{2} < \alpha < \frac{\pi}{2}\right] \qquad \text{WH}$$

12. $$\Gamma(x) \sin \alpha x = \lambda^x \int_0^\infty t^{x-1} e^{-\lambda t \cos \alpha} \sin(\lambda t \sin \alpha) \, dt$$

$$\left[\lambda > 0, \quad x > 0, \quad -\frac{\pi}{2} < \alpha < \frac{\pi}{2}\right] \qquad \text{WH}$$

13. $$\Gamma(-z) = \int_0^\infty \left[ \frac{e^{-t} - \displaystyle\sum_{k=0}^n (-1)^k \frac{t^k}{k!}}{t^{z+1}} \right] dt$$

$$[n = \lfloor \operatorname{Re} z \rfloor] \qquad \text{MO 2}$$

**8.313** $$\Gamma\left(\frac{z+1}{v}\right) = v u^{\frac{z+1}{v}} \int_0^\infty \exp\left(-u t^v\right) t^z \, dt$$

$$[\operatorname{Re} u > 0, \quad \operatorname{Re} v > 0, \quad \operatorname{Re} z > -1]$$
JA, MO 7a

**8.314\*** $$\Gamma(z) = \int_1^\infty e^{-t} t^{z-1} \, dt + \sum_{n=0}^\infty \frac{(-1)^k}{k! (z+k)}$$

$$[z \to 0, \ \text{in } |\arg z| < \pi]$$

**8.315**

1.$^{11}$ $$\frac{1}{\Gamma(z)} = \frac{i}{2\pi} \int_C (-t)^{-z} e^{-t} \, dt$$

[for the contour $C$, see **8.310** 2]

2.$^{8}$ $$\int_{-\infty}^\infty \frac{e^{b t i}}{(a+it)^2} \, dt = \frac{2\pi e^{-ab} b^{z-1}}{\Gamma(z)}$$

$$\int_{-\infty}^\infty \frac{e^{-b t i}}{(a+it)^z} \, dt = 0 \qquad \left[\operatorname{Re} a > 0, \quad b > 0, \quad \operatorname{Re} z > 0, \quad |\arg(a+it)| < \tfrac{1}{2}\pi\right]$$
