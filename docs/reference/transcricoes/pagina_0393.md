# Exponential Functions
**344** ... **3.359**

5. $$\begin{aligned} \int_0^\infty \frac{x^{4n} e^{-px}}{a^4 - x^4} \, dx &= \frac{1}{4} a^{4n-3} \left[ e^{-ap} \operatorname{Ei}(ap) - e^{ap} \operatorname{Ei}(-ap) + 2 \operatorname{ci}(ap) \sin ap - 2 \operatorname{si}(ap) \cos ap \right] \\ &\quad - \frac{1}{p^{4n-3}} \sum_{k=1}^n (4n - 4k)! \left( a^4 p^4 \right)^{k-1} \end{aligned}$$

$[p > 0, \quad a > 0]$ \qquad BI (91)(22)

6. $$\begin{aligned} \int_0^\infty \frac{x^{4n+1} e^{-px}}{a^4 - x^4} \, dx &= \frac{1}{4} a^{4n-2} \left[ e^{ap} \operatorname{Ei}(-ap) + e^{-ap} \operatorname{Ei}(ap) - 2 \operatorname{ci}(ap) \cos ap - 2 \operatorname{si}(ap) \sin ap \right] \\ &\quad - \frac{1}{p^{4n-2}} \sum_{k=1}^n (4n - 4k + 1)! \left( a^4 p^4 \right)^{k-1} \end{aligned}$$

$[p > 0, \quad a > 0]$ \qquad BI (91)(23)

7. $$\begin{aligned} \int_0^\infty \frac{x^{4n+2} e^{-px}}{a^4 - x^4} \, dx &= \frac{1}{4} a^{4n-1} \left[ e^{-ap} \operatorname{Ei}(ap) - e^{ap} \operatorname{Ei}(-ap) - 2 \operatorname{ci}(ap) \sin ap + 2 \operatorname{si}(ap) \cos ap \right] \\ &\quad - \frac{1}{p^{4n-1}} \sum_{k=1}^n (4n - 4k + 2)! \left( a^4 p^4 \right)^{k-1} \end{aligned}$$

$[p > 0, \quad a > 0]$ \qquad BI (91)(24)

8. $$\begin{aligned} \int_0^\infty \frac{x^{4n+3} e^{-px}}{a^4 - x^4} \, dx &= \frac{1}{4} a^{4n} \left[ e^{ap} \operatorname{Ei}(-ap) + e^{-ap} \operatorname{Ei}(ap) + 2 \operatorname{ci}(ap) \cos ap + 2 \operatorname{si}(ap) \sin ap \right] \\ &\quad - \frac{1}{p^{4n}} \sum_{k=1}^n (4n - 4k + 3)! \left( a^4 p^4 \right)^{k-1} \end{aligned}$$

$[p > 0, \quad a > 0]$ \qquad BI (91)(25)

**3.359** $$\begin{aligned} \int_{-\infty}^\infty \frac{(i - x)^n}{(i + x)^n} \frac{e^{-ipx}}{i + x^2} \, dx &= (-1)^{n-1} 2 \pi p e^{-p} L_{n-1}(2p) \quad \text{for } p > 0; \\ &= 0 \quad \text{for } p < 0. \end{aligned}$$

ET I 118(2)

**3.36–3.37 Combinations of exponentials and algebraic functions**

**3.361**

1.$^8$ $$\int_0^u \frac{e^{-qx}}{\sqrt{x}} \, dx = \sqrt{\frac{\pi}{q}} \, \Phi \left( \sqrt{qu} \right)$$ \qquad $[q > 0]$

2.$^8$ $$\int_0^\infty \frac{e^{-qx}}{\sqrt{x}} \, dx = \sqrt{\frac{\pi}{q}}$$ \qquad $[q > 0]$ \qquad BI(98)(10)

3.$^8$ $$\int_{-1}^\infty \frac{e^{-qx}}{\sqrt{1 + x}} \, dx = e^q \sqrt{\frac{\pi}{q}}$$ \qquad $[q > 0]$ \qquad BI (104)(16)

**3.362**

1. $$\int_1^\infty \frac{e^{-\mu x} \, dx}{\sqrt{x - 1}} = \sqrt{\frac{\pi}{\mu}} e^{-\mu}$$ \qquad $[\operatorname{Re} \mu > 0]$ \qquad BI (104)(11)a

2. $$\int_0^\infty \frac{e^{-\mu x} \, dx}{\sqrt{x + \beta}} = \sqrt{\frac{\pi}{\mu}} e^{\beta \mu} \left[ 1 - \Phi \left( \sqrt{\beta \mu} \right) \right]$$ \qquad $[\operatorname{Re} \mu > 0, \quad |\arg \beta| < \pi]$ \qquad ET I 135(18)
