# Exponential Functions
**340** ... **3.339**

**3.339**$^{6}$ $$\int_0^{\pi} \exp{(z \cos x)} \, dx = \pi I_0(z)$$ BI (277)(2)a

**3.341** $$\int_0^{\frac{\pi}{2}} \exp{(-p \tan x)} \, dx = \operatorname{ci}(p) \sin p - \operatorname{si}(p) \cos(p)$$ $$[p > 0]$$ BI (271)(2)a

**3.342**$^{11}$ $$\int_0^1 \exp{(-px \ln x)} \, dx = \int_0^1 x^{-px} \, dx = \sum_{k=1}^{\infty} \frac{p^{k-1}}{k^k}$$ BI (29)(1)

**3.35 Combinations of exponentials and rational functions**

**3.351**

1.$^{8}$ $$\int_0^u x^n e^{-\mu x} \, dx = \frac{n!}{\mu^{n+1}} - e^{-\mu u} \sum_{k=0}^{n} \frac{n!}{k!} \frac{u^k}{\mu^{n-k+1}} = \mu^{-n-1} \gamma(n+1, \mu u)$$
$$[u > 0, \quad \operatorname{Re} \mu > 0, n = 0, 1, 2, \ldots]$$
ET I 134(5)

2.$^{11}$ $$\int_u^{\infty} x^n e^{-\mu x} \, dx = e^{-\mu u} \sum_{k=0}^{n} \frac{n!}{k!} \frac{u^k}{\mu^{n-k+1}} = \mu^{-n-1} \Gamma(n+1, \mu u)$$
$$[u > 0, \quad \operatorname{Re} \mu > 0, n = 0, 1, 2, \ldots]$$
ET I 33(4)

3. $$\int_0^{\infty} x^n e^{-\mu x} \, dx = n! \mu^{-n-1}$$ $$[\operatorname{Re} \mu > 0]$$ ET I 133(3)

4. $$\int_u^{\infty} \frac{e^{-px} \, dx}{x^{n+1}} = (-1)^{n+1} \frac{p^n}{n!} \operatorname{Ei}(-pu) + \frac{e^{-pu}}{u^n} \sum_{k=0}^{n-1} \frac{(-1)^k p^k u^k}{n(n-1) \ldots (n-k)}$$
$$[p > 0]$$ NT 21(3)

5. $$\int_1^{\infty} \frac{e^{-\mu x} \, dx}{x} = -\operatorname{Ei}(-\mu)$$ $$[\operatorname{Re} \mu > 0]$$ BI (104)(10)

6. $$\int_{-\infty}^u \frac{e^x}{x} \, dx = \operatorname{li}(e^u) = \operatorname{Ei}(u)$$ $$[u < 0]$$

7.$^{9}$ $$\int_0^u x e^{-\mu x} \, dx = \frac{1}{\mu^2} - \frac{1}{\mu^2} e^{-\mu u} (1 + \mu u)$$ $$[u > 0]$$

8.$^{11}$ $$\int_0^u x^2 e^{-\mu x} \, dx = \frac{2}{\mu^3} - \frac{1}{\mu^3} e^{-\mu u} (2 + 2\mu u + \mu^2 u^2)$$ $$[u > 0]$$

9.$^{7}$ $$\int_0^u x^3 e^{-\mu x} \, dx = \frac{6}{\mu^4} - \frac{1}{\mu^4} e^{-\mu u} (6 + 6\mu u + 3\mu^2 u^2 + \mu^3 u^3)$$
$$[u > 0]$$

**3.352**

1. $$\int_0^u \frac{e^{-\mu x} \, dx}{x + \beta} = e^{\mu \beta} [\operatorname{Ei}(-\mu u - \mu \beta) - \operatorname{Ei}(-\mu \beta)]$$ $$[u \geq 0, \quad |\arg \beta| < \pi]$$ ET II 217(12)

2. $$\int_u^{\infty} \frac{e^{-\mu x} \, dx}{x + \beta} = -e^{\mu \beta} \operatorname{Ei}(-\mu u - \mu \beta)$$ $$[u \geq 0, \quad |\arg(u + \beta)| < \pi, \quad \operatorname{Re} \mu > 0]$$
ET I 134(6), JA
