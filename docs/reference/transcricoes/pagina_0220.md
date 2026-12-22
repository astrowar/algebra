# Rational functions of sine and cosine
**171** ... **2.552**

2. $$\int \cos x^2 \, dx = \sqrt{\frac{\pi}{2}} \, C(x)$$

3.$^{11}$ $$\int \sin \left(ax^2 + 2bx + c\right) dx = \sqrt{\frac{\pi}{2a}} \left\{ \cos \frac{ac - b^2}{a} S\left(\frac{ax + b}{\sqrt{a}}\right) + \sin \frac{ac - b^2}{a} C\left(\frac{ax + b}{\sqrt{a}}\right) \right\}$$

$$[a > 0]$$

4.$^{11}$ $$\int \cos \left(ax^2 + 2bx + c\right) dx = \sqrt{\frac{\pi}{2a}} \left\{ \cos \frac{ac - b^2}{a} C\left(\frac{ax + b}{\sqrt{a}}\right) - \sin \frac{ac - b^2}{a} S\left(\frac{ax + b}{\sqrt{a}}\right) \right\}$$

$$[a > 0]$$

5. $$\int \sin \ln x \, dx = \frac{x}{2} (\sin \ln x - \cos \ln x)$$ PE (444)

6. $$\int \cos \ln x \, dx = \frac{x}{2} (\sin \ln x + \cos \ln x)$$ PE (445)

**2.55–2.56 Rational functions of the sine and cosine**

**2.551**

1. $$\int \frac{A + B \sin x}{(a + b \sin x)^n} \, dx = \frac{1}{(n-1)(a^2 - b^2)} \left[ \frac{(Ab - aB)\cos x}{(a + b \sin x)^{n-1}} + \int \frac{(Aa - Bb)(n-1) + (aB - bA)(n-2)\sin x}{(a + b \sin x)^{n-1}} \, dx \right]$$ TI (358)a

For $n = 1$:

2. $$\int \frac{A + B \sin x}{a + b \sin x} \, dx = \frac{B}{b} x + \frac{Ab - aB}{b} \int \frac{dx}{a + b \sin x}$$ (see **2.551 3**) TI (342)

3. $$\begin{aligned} \int \frac{dx}{a + b \sin x} &= \frac{2}{\sqrt{a^2 - b^2}} \arctan \frac{a \tan \frac{x}{2} + b}{\sqrt{a^2 - b^2}} \\ &= \frac{1}{\sqrt{b^2 - a^2}} \ln \frac{a \tan \frac{x}{2} + b - \sqrt{b^2 - a^2}}{a \tan \frac{x}{2} + b + \sqrt{b^2 - a^2}} \end{aligned}$$ $$[a^2 > b^2]$$ $$[a^2 < b^2]$$

**2.552**

1. $$\int \frac{A + B \cos x}{(a + b \sin x)^n} \, dx = -\frac{B}{(n-1)b (a + b \sin x)^{n-1}} + A \int \frac{dx}{(a + b \sin x)^n}$$ (see **2.552 3**) TI (361)

For $n = 1$:

2. $$\int \frac{A + B \cos x}{a + b \sin x} \, dx = \frac{B}{b} \ln (a + b \sin x) + A \int \frac{dx}{a + b \sin x}$$ (see **2.551 3**) TI (344)
