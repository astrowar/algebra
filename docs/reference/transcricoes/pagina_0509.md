# Trigonometric Functions
**460** ... **3.822**

6. $$\int_0^\infty \frac{\sin^p x}{x}\, dx = \frac{\sqrt{\pi}}{2} \cdot \frac{\Gamma\left(\frac{p}{2}\right)}{\Gamma\left(\frac{p+1}{2}\right)} = 2^{p-2} \operatorname{B}\left(\frac{p}{2}, \frac{p}{2}\right)$$

$[p$ is a fraction with odd numerator and denominator$]$ LO V 278, FI II 808

7. $$\int_0^\infty \frac{\sin^{2n+1} x}{x}\, dx = \frac{(2n-1)!!}{(2n)!!} \cdot \frac{\pi}{2}$$ BI (151)(4)

8. $$\int_0^\infty \frac{\sin^{2n} x}{x}\, dx = \infty$$ BI (151)(3)

9. $$\int_0^\infty \frac{\sin^2 ax}{x^2}\, dx = \frac{a\pi}{2}$$ $[a > 0]$ LO V 307, 312, FI II 632

10. $$\int_0^\infty \frac{\sin^{2m} ax}{x^2}\, dx = \frac{(2m-3)!!}{(2m-2)!!} \cdot \frac{a\pi}{2}$$ $[a > 0]$ GW (333)(14b)

11. $$\int_0^\infty \frac{\sin^{2m+1} ax}{x^3}\, dx = \frac{(2m-3)!!}{(2m)!!} (2m+1) \frac{a^2\pi}{4}$$ $[a > 0]$ GW (333)(14d)

12. $$\int_0^\infty \frac{\sin^p x}{x^m}\, dx$$
$$= \frac{p}{m-1} \int_0^\infty \frac{\sin^{p-1} x}{x^{m-1}} \cos x\, dx \qquad [p > m-1 > 0]$$
$$= \frac{p(p-1)}{(m-1)(m-2)} \int_0^\infty \frac{\sin^{p-2} x}{x^{m-2}}\, dx - \frac{p^2}{(m-1)(m-2)} \int_0^\infty \frac{\sin^p x}{x^{m-2}}\, dx \qquad [p > m-1 > 1]$$

GW (333)(17)

13. $$\int_0^\infty \frac{\sin^{2n} px}{\sqrt{x}}\, dx = \infty$$ BI (177)(5)

14. $$\int_0^\infty \sin^{2n+1} px\, \frac{dx}{\sqrt{x}} = \frac{1}{2^{2n}} \sqrt{\frac{\pi}{2p}} \sum_{k=0}^n (-1)^k \binom{2n+1}{n+k+1} \frac{1}{\sqrt{2k+1}}$$ BI (177)(7)

**3.822**

1. $$\int_0^{\pi/2} x^p \cos^m x\, dx = -\frac{p(p-1)}{m^2} \int_0^{\pi/2} x^{p-2} \cos^m x\, dx + \frac{m-1}{m} \int_0^{\pi/2} x^p \cos^{m-2} x\, dx$$

$[m > 1, \quad p > 1]$ GW (333)(9a)

2. $$\int_0^\infty x^{-1/2} \cos^{2n+1}(px)\, dx = \frac{1}{2^{2n}} \sqrt{\frac{\pi}{2p}} \sum_{k=0}^n \binom{2n+1}{n+k+1} \frac{1}{\sqrt{2k+1}}$$ BI (177)(8)

**3.823** $$\int_0^\infty x^{\mu-1} \sin^2 ax\, dx = -\frac{\Gamma(\mu) \cos \frac{\mu\pi}{2}}{2^{\mu+1} a^\mu}$$ $[a > 0, \quad -2 < \operatorname{Re} \mu < 0]$

ET I 319(15), GW(333)(19c)a

**3.824**

1. $$\int_0^\infty \frac{\sin^2 ax}{x^2 + \beta^2}\, dx = \frac{\pi}{4\beta} \left(1 - e^{-2a\beta}\right)$$ $[a > 0, \quad \operatorname{Re} \beta > 0]$ BI (160)(10)

2. $$\int_0^\infty \frac{\cos^2 ax}{x^2 + \beta^2}\, dx = \frac{\pi}{4\beta} \left(1 + e^{-2a\beta}\right)$$ $[a > 0, \quad \operatorname{Re} \beta > 0]$ BI (160)(11)
