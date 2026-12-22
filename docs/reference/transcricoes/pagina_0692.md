# The sine integral and cosine integral functions
**643** ... **6.262**

**6.259**

1. $$\begin{aligned} \int_0^\infty \operatorname{si}(ax) \sin bx \frac{dx}{x^2+c^2} &= \frac{\pi}{2c} \operatorname{Ei}(-ac) \sinh(bc) \\ &= \frac{\pi}{4c} e^{-cb} [\operatorname{Ei}(-bc) + \operatorname{Ei}(bc) - \operatorname{Ei}(-ac) - \operatorname{Ei}(ac)] \\ &\quad + \frac{\pi}{2c} \operatorname{Ei}(-bc) \sinh(bc) \end{aligned}$$
$[0 < b \le a,\quad c > 0]$
$[0 < a \le b,\quad c > 0]$
ET I 96(8)

2. $$\begin{aligned} \int_0^\infty \operatorname{ci}(ax) \sin bx \frac{x\, dx}{x^2+c^2} &= -\frac{\pi}{2} \sinh(bc) \operatorname{Ei}(-ac) \\ &= -\frac{\pi}{2} \sinh(bc) \operatorname{Ei}(-bc) + \frac{\pi}{4} e^{-bc} [\operatorname{Ei}(-bc) + \operatorname{Ei}(bc) \\ &\quad - \operatorname{Ei}(-ac) - \operatorname{Ei}(ac)] \end{aligned}$$
$[0 < b \le a,\quad c > 0]$
$[0 < a \le b,\quad c > 0]$
BI (460)(3)a, ET I 97(15)a

3. $$\begin{aligned} \int_0^\infty \operatorname{ci}(ax) \cos bx \frac{dx}{x^2+c^2} \\ &= \frac{\pi}{2c} \cosh bc \operatorname{Ei}(-ac) \\ &= \frac{\pi}{4c} \{ e^{-bc} [\operatorname{Ei}(ac) + \operatorname{Ei}(-ac) - \operatorname{Ei}(bc)] + e^{bc} \operatorname{Ei}(-bc) \} \end{aligned}$$
$[0 < b \le a,\quad c > 0]$
$[0 < a \le b,\quad c > 0]$
BI (460)(4), ET I 41(15)

4.* $$\int_0^\infty [\operatorname{ci}(x) \sin x - \operatorname{Si}(x) \cos x] \sin x \frac{x\, dx}{a^2+x^2} = \frac{1}{8} [\operatorname{Ei}(a) e^{-a} - \operatorname{Ei}(-a) e^a]^2$$
$a \text{ real}$

5.* $$\int_0^\infty [\operatorname{ci}(x) \sin x - \operatorname{Si}(x) \cos x]^2 \frac{x\, dx}{a^2+x^2} = \frac{\pi^3 e^{-|a|}}{8a} \sinh(a) - \frac{\pi}{8|a|} [\operatorname{Ei}(a) e^{-a} - \operatorname{Ei}(-a) e^a]^2$$
$a \text{ real}$

**6.261**

1. $$\int_0^\infty \operatorname{si}(bx) \cos ax\, e^{-px}\, dx = -\frac{1}{2(a^2+p^2)} \left[ \frac{a}{2} \ln \frac{p^2+(a+b)^2}{p^2+(a-b)^2} + p \arctan \frac{2bp}{b^2-a^2-p^2} \right]$$
$[a > 0,\quad b > 0,\quad p > 0]$ ET I 40(8)

2. $$\int_0^\infty \operatorname{si}(\beta x) \cos ax\, e^{-\mu x}\, dx = -\frac{\arctan \frac{\mu+ai}{\beta}}{2(\mu+ai)} - \frac{\arctan \frac{\mu-ai}{\beta}}{2(\mu-ai)}$$
$[a > 0,\quad \operatorname{Re} \mu > |\operatorname{Im} \beta|]$ ET I 40(9)

**6.262**

1. $$\int_0^\infty \operatorname{ci}(bx) \sin ax\, e^{-\mu x}\, dx = \frac{1}{2(a^2+\mu^2)} \left\{ \mu \arctan \frac{2a\mu}{\mu^2+b^2-a^2} - \frac{a}{2} \ln \frac{(\mu^2+b^2-a^2)^2+4a^2\mu^2}{b^4} \right\}$$
$[a > 0,\quad b > 0,\quad \operatorname{Re} \mu > 0]$
ET I 98(16)a
