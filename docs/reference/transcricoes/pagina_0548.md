# Trigonometric and exponentials functions and powers
**499** ... **3.947**

12. $$\begin{aligned}
\int_0^\infty x^n e^{-\beta x} \cos bx \, dx &= n! \left( \frac{\beta}{\beta^2 + b^2} \right)^{n+1} \sum_{0 \le 2k \le n+1} (-1)^k \binom{n+1}{2k} \left( \frac{b}{\beta} \right)^{2k} \\
&= (-1)^n \frac{\partial^n}{\partial \beta^n} \left( \frac{\beta}{b^2 + \beta^2} \right)
\end{aligned}$$
$$[\operatorname{Re} \beta > 0, \quad b > 0] \quad \text{GW (336)(4), ET I 14(5)}$$

13. $$\int_0^\infty x^{n-1/2} e^{-\beta x} \sin bx \, dx = (-1)^n \sqrt{\frac{\pi}{2}} \frac{d^n}{d\beta^n} \left( \frac{\sqrt{\sqrt{\beta^2+b^2} - \beta}}{\sqrt{\beta^2+b^2}} \right)$$
$$[\operatorname{Re} \beta > 0, \quad b > 0] \quad \text{ET I 72(6)}$$

14. $$\int_0^\infty x^{n-1/2} e^{-\beta x} \cos bx \, dx = (-1)^n \sqrt{\frac{\pi}{2}} \frac{d^n}{d\beta^n} \left( \frac{\sqrt{\sqrt{\beta^2+b^2} + \beta}}{\sqrt{\beta^2+b^2}} \right)$$
$$[\operatorname{Re} \beta > 0, \quad b > 0] \quad \text{ET I 15(6)}$$

**3.945**

1. $$\begin{aligned}
&\int_0^\infty \left( e^{-\beta x} \sin ax - e^{-\gamma x} \sin bx \right) \frac{dx}{x^r} \\
&= \Gamma(1-r) \left\{ (b^2+\gamma^2) \frac{r-1}{2} \sin \left[ (r-1) \arctan \frac{b}{\gamma} \right] - (a^2+\beta^2) \frac{r-1}{2} \sin \left[ (r-1) \arctan \frac{a}{\beta} \right] \right\}
\end{aligned}$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \gamma > 0, \quad r < 2, \quad r \ne 1] \quad \text{BI(371)(6)}$$

2. $$\begin{aligned}
&\int_0^\infty \left( e^{-\beta x} \cos ax - e^{-\gamma x} \cos bx \right) \frac{dx}{x^r} \\
&= \Gamma(1-r) \left\{ (a^2+\beta^2) \frac{r-1}{2} \cos \left[ (r-1) \arctan \frac{a}{\beta} \right] - (b^2+\gamma^2) \frac{r-1}{2} \cos \left[ (r-1) \arctan \frac{b}{\gamma} \right] \right\}
\end{aligned}$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \gamma > 0, \quad r < 2, \quad r \ne 1] \quad \text{BI (371)(7)}$$

3. $$\int_0^\infty \left( a e^{-\beta x} \sin bx - b e^{-\gamma x} \sin ax \right) \frac{dx}{x^2} = ab \left[ \frac{1}{2} \ln \frac{a^2+\gamma^2}{b^2+\beta^2} + \frac{\gamma}{a} \operatorname{arccot} \frac{\gamma}{a} - \frac{\beta}{b} \operatorname{arccot} \frac{\beta}{b} \right]$$
$$[\operatorname{Re} \beta > 0, \quad \operatorname{Re} \gamma > 0] \quad \text{BI (368)(22)}$$

**3.946**

1. $$\int_0^\infty e^{-px} \sin^{2m+1} ax \frac{dx}{x} = \frac{(-1)^m}{2^{2m}} \sum_{k=0}^m (-1)^k \binom{2m+1}{k} \arctan \frac{(2m-2k+1)a}{p}$$
$$[m=0, 1, \dots, \quad p>0] \quad \text{GW (336)(9a)}$$

2. $$\int_0^\infty e^{-px} \sin^{2m} ax \frac{dx}{x} = \frac{(-1)^{m+1}}{2^{2m}} \sum_{k=0}^{m-1} (-1)^k \binom{2m}{k} \ln \left[ p^2 + (2m-2k)^2 a^2 \right] - \frac{1}{2^{2m}} \binom{2m}{m} \ln p$$
$$[m=1, 2, \dots, \quad p>0] \quad \text{GW (336)(9b)}$$

**3.947**

1. $$\int_0^\infty e^{-\beta x} \sin \gamma x \sin ax \frac{dx}{x} = \frac{1}{4} \ln \frac{\beta^2 + (a+\gamma)^2}{\beta^2 + (a-\gamma)^2}$$
$$[\operatorname{Re} \beta > |\operatorname{Im} \gamma|, \quad a>0] \quad \text{BI (365)(5)}$$
