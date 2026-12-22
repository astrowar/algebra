# Rational and trigonometric functions
**451** ... **3.794**

17. $$\int_0^\infty \frac{\cos bx}{1 - 2a \cos x + a^2} \cdot \frac{dx}{x^2 + \beta^2} = \frac{\pi \left(e^{\beta - \beta b} + a e^{\beta b}\right)}{2\beta \left(1 - a^2\right) \left(e^\beta - a\right)}$$
$$[0 \le b < 1, \quad |a| < 1, \quad \operatorname{Re} \beta > 0]$$
ET I 21(21)

18. $$\begin{aligned} \int_0^\infty \frac{\sin bx \sin x}{1 - 2a \cos x + a^2} \cdot \frac{dx}{x^2 + \beta^2} &= \frac{\pi}{2\beta} \frac{\sinh b\beta}{e^\beta - a} \qquad [0 \le b < 1] \\ &= \frac{\pi}{4\beta \left(a e^\beta - 1\right)} \left[a^m e^{\beta(m+1-b)} - e^{(1-b)\beta}\right] \\ &\quad - \frac{\pi}{4\beta \left(a e^{-\beta} - 1\right)} \left[a^m e^{-(m+1-b)\beta} - e^{-(1-b)\beta}\right] \qquad [m \le b \le m+1] \\ &\qquad [0 < a < 1, \quad \operatorname{Re} \beta > 0] \end{aligned}$$
ET I 81(27)

19. $$\int_0^\infty \frac{(\cos x - a) \cos bx}{1 - 2a \cos x + a^2} \cdot \frac{dx}{x^2 + \beta^2} = \frac{\pi \cosh \beta b}{2\beta \left(e^\beta - a\right)}$$
$$[0 \le b < 1, \quad |a| < 1, \quad \operatorname{Re} \beta > 0]$$
ET I 21(23)

20. $$\begin{aligned} \int_0^\infty \frac{\sin x}{\left(1 - 2a \cos 2x + a^2\right)^{n+1}} \frac{dx}{x} &= \int_0^\infty \frac{\tan x}{\left(1 - 2a \cos 2x + a^2\right)^{n+1}} \frac{dx}{x} \\ &= \int_0^\infty \frac{\tan x}{\left(1 - 2a \cos 4x + a^2\right)^{n+1}} \frac{dx}{x} = \frac{\pi}{2 \left(1 - a^2\right)^{2n+1}} \sum_{k=0}^n \binom{n}{k}^2 a^{2k} \end{aligned}$$
BI (187)(14)

**3.793**

1.$^3$ $$\int_0^{2\pi} \frac{\sin nx - a \sin[(n+1)x]}{1 - 2a \cos x + a^2} x \, dx = -2\pi a^n \left[\ln(1-a) + \sum_{k=1}^n \frac{1}{k a^k}\right]$$
$$[|a| < 1]$$
BI (223)(9)

2. $$\int_0^{2\pi} \frac{\cos nx - a \cos[(n+1)x]}{1 - 2a \cos x + a^2} x \, dx = 2\pi a^n$$
$$[a^2 < 1]$$
BI (223)(13)

**3.794**

1.$^3$ $$\int_0^\pi \frac{x \, dx}{1 + a^2 + 2a \cos x} = \frac{\pi^2}{2 \left(1 - a^2\right)} + \frac{4}{\left(1 - a^2\right)} \sum_{k=0}^\infty \frac{a^{2k+1}}{(2k+1)^2}$$
$$[a^2 < 1]$$

2. $$\begin{aligned} \int_0^{2\pi} \frac{x \sin nx}{1 \pm a \cos x} \, dx &= \frac{2\pi}{\sqrt{1 - a^2}} \left[ (\mp 1)^n \frac{\left(1 + \sqrt{1 - a^2}\right)^n - \left(1 - \sqrt{1 - a^2}\right)^n}{a^n} \right. \\ &\quad \left. \times \ln \frac{2\sqrt{1 \pm a}}{\sqrt{1+a} + \sqrt{1-a}} + \sum_{k=0}^{n-1} \frac{(\mp 1)^k}{n-k} \frac{\left(1 + \sqrt{1-a^2}\right)^k - \left(1 - \sqrt{1-a^2}\right)^k}{a^k} \right] \end{aligned}$$
$$[a^2 < 1]$$
BI (223)(2)

3.$^3$ $$\int_0^{2\pi} \frac{x \cos nx}{1 \pm a \cos x} \, dx = \frac{2\pi^2}{\sqrt{1 - a^2}} \left(\frac{1 - \sqrt{1 - a^2}}{\mp a}\right)^n$$
$$[a^2 < 1]$$
BI (223)(3)
