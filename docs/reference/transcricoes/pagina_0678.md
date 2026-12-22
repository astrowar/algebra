# Combinations of the exponential integral and the exponential
**629** ... **5.54**

**5.34**

1. $$\int_x^\infty \operatorname{si}[a(x+b)]\,\frac{dx}{x^2} = \left(\frac{1}{x} + \frac{1}{b}\right) \operatorname{si}[a(x+b)] - \frac{\cos ab\,\operatorname{si}(ax) + \sin ab\,\operatorname{ci}(ax)}{b}$$

$$[a > 0, \quad b > 0]$$

NT 52(6)

2. $$\int_x^\infty \operatorname{ci}[a(x+b)]\,\frac{dx}{x^2} = \left(\frac{1}{x} + \frac{1}{b}\right) \operatorname{ci}[a(x+b)] + \frac{\sin ab\,\operatorname{si}(ax) - \cos ab\,\operatorname{ci}(ax)}{b}$$

$$[a > 0, \quad b > 0]$$

NT 52(5)

## 5.4 The Probability Integral and Fresnel Integrals

**5.41**$^{11}$ $$\int \Phi(\alpha x)\, dx = x \Phi(\alpha x) + \frac{e^{-\alpha^2 x^2}}{\alpha \sqrt{\pi}}$$ NT 12(20)a

**5.42** $$\int S(\alpha x)\, dx = x S(\alpha x) + \frac{\cos^2 \alpha x^2}{\alpha \sqrt{2\pi}}$$ NT 12(22)a

**5.43** $$\int C(\alpha x)\, dx = x C(\alpha x) - \frac{\sin^2 \alpha x^2}{\alpha \sqrt{2\pi}}$$ NT 12(21)a

## 5.5 Bessel Functions

**Notation:** $Z$ and $\mathbf{Z}$ denote any of $J$, $N$, $H^{(1)}$, $H^{(2)}$. In formulae 5.52–5.56, $Z_p(x)$ and $\mathbf{Z}_p(x)$ are arbitrary Bessel functions of the first, second, or third kinds.

**5.51** $$\int J_p(x)\, dx = 2 \sum_{k=0}^{\infty} J_{p+2k+1}(x)$$ JA, MO 30

**5.52**

1. $$\int x^{p+1} Z_p(x)\, dx = x^{p+1} Z_{p+1}(x)$$ WA 132(1)

2.$^{11}$ $$\int x^{-p} Z_{p+1}(x)\, dx = -x^{-p} Z_p(x)$$ WA 132(2)

**5.53**$^{10}$ $$\begin{aligned}
\int \left[ \left(\alpha^2 - \beta^2\right) x - \frac{p^2 - q^2}{x} \right] Z_p(\alpha x)\, \mathbf{Z}_q(\beta x)\, dx
\\ &= \alpha x\, Z_{p+1}(\alpha x)\, \mathbf{Z}_q(\beta x) - \beta x\, Z_p(\alpha x)\, \mathbf{Z}_{q+1}(\beta x) - (p - q)\, Z_p(\alpha x)\, \mathbf{Z}_q(\beta x)
\\ &= \beta x\, Z_p(\alpha x)\, \mathbf{Z}_{q-1}(\beta x) - \alpha x\, Z_{p-1}(\alpha x)\, \mathbf{Z}_q(\beta x) + (p - q)\, Z_p(\alpha x)\, \mathbf{Z}_q(\beta x)
\end{aligned}$$

JA, MO 30, WA 134(7)

**5.54**

1.$^{10}$ $$\begin{aligned}
\int x\, Z_p(\alpha x)\, \mathbf{Z}_p(\beta x)\, dx &= \frac{\alpha x\, Z_{p+1}(\alpha x)\, \mathbf{Z}_p(\beta x) - \beta x\, Z_p(\alpha x)\, \mathbf{Z}_{p+1}(\beta x)}{\alpha^2 - \beta^2}
\\ &= \frac{\beta x\, Z_p(\alpha x)\, \mathbf{Z}_{p-1}(\beta x) - \alpha x\, Z_{p-1}(\alpha x)\, \mathbf{Z}_p(\beta x)}{\alpha^2 - \beta^2}
\end{aligned}$$

WA 134(8)

2. $$\int x\, [Z_p(\alpha x)]^2\, dx = \frac{x^2}{2} \left\{ [Z_p(\alpha x)]^2 - Z_{p-1}(\alpha x)\, Z_{p+1}(\alpha x) \right\}$$ WA 135(11)
