# Trigonometric Functions
**488** ... **3.896**

10.$^{11}$
$$\begin{aligned} \int_0^{\pi/2} e^{-px} \cos^{2m+1} x \, dx &= \frac{(2m+1)!}{(p^2+1^2)\,(p^2+3^2)\cdots\left[p^2+(2m+1)^2\right]} \\ &\quad \times \left\{ e^{-p\frac{\pi}{2}} + p \left[ 1 + \frac{p^2+1^2}{3!} + \cdots + \frac{(p^2+1)\,(p^2+3^2)\cdots\left[p^2+(2m-1)^2\right]}{(2m+1)!} \right] \right\} \end{aligned}$$
BI (270)(7)

11.$^{8}$
$$\begin{aligned} \int_0^{\infty} e^{-\beta x} \sin^n ax \left\{ \begin{array}{l} \sin bx \\ \cos bx \end{array} \right\} dx &= \frac{2^{-n-2}}{a(n+1)} e^{\frac{1}{4}(1\mp 1+2n)\pi i} \\ &\quad \times \left\{ \left( \frac{\frac{b+na+i\beta}{2a}}{n+1} \right)^{-1} \pm (-1)^n \left( \frac{\frac{b+na-i\beta}{2a}}{n+1} \right)^{-1} \right\} \end{aligned}$$
$$[a>0,\quad b>0,\quad \operatorname{Re}\beta>0]$$

12. $$\int_0^{\infty} e^{-ax} \cos^2 mx \, dx = \frac{a^2+2m^2}{a\,(a^2+4m^2)}$$ DW61 (861.06)

13. $$\int_0^{\infty} e^{-ax} \cos mx \cos nx \, dx = \frac{a\,(a^2+m^2+n^2)}{(a^2+(m-n)^2)\,(a^2+(m+n)^2)}$$ DW61 (861.15)

14. $$\int_0^{\infty} e^{-ax} \sin mx \cos nx \, dx = \frac{m\,(a^2+m^2-n^2)}{(a^2+(m-n)^2)\,(a^2+(m+n)^2)}$$ DW61 (861.14)

15. $$\int_0^{\infty} e^{-ax} \sin^2 mx \, dx = \frac{2m}{a\,(a^2+4m^2)} \qquad [a>0]$$ DW61 (861.10)

16. $$\int_0^{\infty} e^{-ax} \sin mx \sin nx \, dx = \frac{2amn}{[a^2+(m-n)^2]\,[a^2+(m+n)^2]}$$ DW61 (861.13)

**3.896**

1. $$\int_{-\infty}^{\infty} e^{-q^2x^2} \sin[p(x+\lambda)] \, dx = \frac{\sqrt{\pi}}{q} e^{-\frac{p^2}{4q^2}} \sin p\lambda$$ BI (269)(2)

2. $$\int_{-\infty}^{\infty} e^{-q^2x^2} \cos[p(x+\lambda)] \, dx = \frac{\sqrt{\pi}}{q} e^{-\frac{p^2}{4q^2}} \cos p\lambda$$ BI (269)(3)

3. $$\begin{aligned} \int_0^{\infty} e^{-ax^2} \sin bx \, dx &= \frac{b}{2a} \exp\left(-\frac{b^2}{4a}\right) {}_1F_1\left(\frac{1}{2};\, \frac{3}{2};\, \frac{b^2}{4a}\right) \\ &= \frac{b}{2a} \, {}_1F_1\left(1;\, \frac{3}{2};\, -\frac{b^2}{4a}\right) \\ &= \frac{b}{2a} \sum_{k=1}^{\infty} \frac{1}{(2k-1)!!} \left(-\frac{b^2}{2a}\right)^{k-1} \qquad [a>0] \end{aligned}$$
ET I 73(18)
FI II 720

4. $$\int_0^{\infty} e^{-\beta x^2} \cos bx \, dx = \frac{1}{2} \sqrt{\frac{\pi}{\beta}} \exp\left(-\frac{b^2}{4\beta}\right) \qquad [\operatorname{Re}\beta>0]$$ BI (263)(2)
