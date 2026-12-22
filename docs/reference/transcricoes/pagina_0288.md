# Combinations of logarithms and algebraic functions
**239** ... **2.731**

3. $$\int (a+bx)^3 \ln x \, dx = \frac{1}{4b}\left[(a+bx)^4 - a^4\right] \ln x - \left(a^3 x + \frac{3}{4}a^2 b x^2 + \frac{1}{3}ab^2 x^3 + \frac{1}{16}b^3 x^4\right)$$

**2.727**

1.$^8$ $$\int \frac{\ln x \, dx}{(a+bx)^m} = \frac{1}{b(m-1)}\left[-\frac{\ln x}{(a+bx)^{m-1}} + \int \frac{dx}{x(a+bx)^{m-1}}\right]$$ TI 376

For $m=1$

2.$^8$ $$\int \frac{\ln x \, dx}{a+bx} = \frac{1}{b}\ln x \ln(a+bx) - \frac{1}{b}\int \frac{\ln(a+bx)\, dx}{x}$$ (see **2.728** 2)

3. $$\int \frac{\ln x \, dx}{(a+bx)^2} = -\frac{\ln x}{b(a+bx)} + \frac{1}{ab}\ln \frac{x}{a+bx}$$

4. $$\int \frac{\ln x \, dx}{(a+bx)^3} = -\frac{\ln x}{2b(a+bx)^2} + \frac{1}{2ab(a+bx)} + \frac{1}{2a^2 b}\ln \frac{x}{a+bx}$$

5. $$\begin{aligned}\int \frac{\ln x \, dx}{\sqrt{a+bx}} &= \frac{2}{b}\left\{(\ln x - 2)\sqrt{a+bx} - 2\sqrt{a}\ln\left[\frac{(a+bx)^{1/2} - a^{1/2}}{x^{1/2}}\right]\right\} \quad [a>0] \\ &= \frac{2}{b}\left\{(\ln x - 2)\sqrt{a+bx} + 2\sqrt{-a}\arctan\sqrt{\frac{a+bx}{-a}}\right\} \quad [a<0]\end{aligned}$$

**2.728**

1. $$\int x^m \ln(a+bx)\, dx = \frac{1}{m+1}\left[x^{m+1}\ln(a+bx) - b\int \frac{x^{m+1}\, dx}{a+bx}\right]$$

2.$^9$ $$\int \frac{\ln(a+bx)}{x} = \ln a \ln x + \frac{bx}{a}\Phi\left(-\frac{bx}{a}, 2, 1\right) \quad [a>0]$$

**2.729**

1. $$\int x^m \ln(a+bx)\, dx = \frac{1}{m+1}\left[x^{m+1} - \frac{(-a)^{m+1}}{b^{m+1}}\right]\ln(a+bx) + \frac{1}{m+1}\sum_{k=1}^{m+1}\frac{(-1)^k x^{m-k+2}a^{k-1}}{(m-k+2)b^{k-1}}$$

2. $$\int x \ln(a+bx)\, dx = \frac{1}{2}\left[x^2 - \frac{a^2}{b^2}\right]\ln(a+bx) - \frac{1}{2}\left[\frac{x^2}{2} - \frac{ax}{b}\right]$$

3. $$\int x^2 \ln(a+bx)\, dx = \frac{1}{3}\left[x^3 + \frac{a^3}{b^3}\right]\ln(a+bx) - \frac{1}{3}\left[\frac{x^3}{3} - \frac{ax^2}{2b} + \frac{a^2 x}{b^2}\right]$$

4. $$\int x^3 \ln(a+bx)\, dx = \frac{1}{4}\left[x^4 - \frac{a^4}{b^4}\right]\ln(a+bx) - \frac{1}{4}\left[\frac{x^4}{4} - \frac{ax^3}{3b} + \frac{a^2 x^2}{2b^2} - \frac{a^3 x}{b^3}\right]$$

**2.731** $$\begin{aligned}\int x^{2n} \ln\left(x^2+a^2\right)\, dx &= \frac{1}{2n+1}\left\{x^{2n+1}\ln\left(x^2+a^2\right) + (-1)^n 2a^{2n+1}\arctan\frac{x}{a}\right. \\ &\quad \left. - 2\sum_{k=0}^{n}\frac{(-1)^{n-k}}{2k+1}a^{2n-2k}x^{2k+1}\right\}\end{aligned}$$
