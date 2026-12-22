# Exponentials and rational functions of $x$
**107** ... **2.325**

**2.324**

1. $$\int \frac{e^{ax}}{x^m}\, dx = \frac{1}{m-1}\left[-\frac{e^{ax}}{x^{m-1}} + a \int \frac{e^{ax}}{x^{m-1}}\, dx\right]$$

2. $$\int \frac{e^{ax}}{x^n}\, dx = -e^{ax} \sum_{k=1}^{n-1} \frac{a^{k-1}}{(n-1)(n-2)\dots (n-k)x^{n-k}} + \frac{a^{n-1}}{(n-1)!}\operatorname{Ei}(ax)$$

**2.325**

1. $$\int \frac{e^{ax}}{x}\, dx = \operatorname{Ei}(ax)$$

2. $$\int \frac{e^{ax}}{x^2}\, dx = -\frac{e^{ax}}{x} + a\operatorname{Ei}(ax)$$

3. $$\int \frac{e^{ax}}{x^3}\, dx = -\frac{e^{ax}}{2x^2} - \frac{ae^{ax}}{2x} + \frac{a^2}{2}\operatorname{Ei}(ax)$$

4.* $$\int \frac{e^{ax}}{x^4}\, dx = -\frac{e^{ax}}{3x^3} - \frac{ae^{ax}}{6x^2} - \frac{a^2 e^{ax}}{6x} + \frac{a^3}{6}\operatorname{Ei}(ax)$$

5.* $$\int \frac{e^{\pm ax^n}}{x^m}\, dx = \frac{1}{m-1}\left[-\frac{e^{\pm ax^n}}{x^{m-1}} \pm na \int \frac{e^{\pm ax^n}}{x^{m-n}}\, dx\right] \qquad [m \neq 1]$$

6.* $$\int \frac{e^{ax^n}}{x^m}\, dx = \frac{(-1)^{z+1}a^z \Gamma\left(-z, -ax^n\right)}{n}$$
$$= \frac{(-1)^{z+1}a^z}{n} \int_{-ax^n}^{\infty} \frac{e^{-t}}{t^{z+1}}\, dt$$
$$z = \frac{m-1}{n}, \quad \text{for } \Gamma(\alpha, x) \text{ see 8.350.2} \qquad [n \neq 0]$$

7.* $$\int \frac{e^{ax^n}}{x}\, dx = \frac{\operatorname{Ei}\left(ax^n\right)}{n} \qquad [a \neq 0, \quad n \neq 0]$$

8.* $$\int \frac{e^{ax^n}}{x^m}\, dx = -e^{ax^n} \frac{\sum_{k=0}^{z-1} k! \frac{a^{z-k-1}}{x^{n(k+1)}}}{nz!} + \frac{a^z \operatorname{Ei}\left(ax^n\right)}{nz!}$$
$$\left[a \neq 0, \quad z = \frac{m-1}{n} = 1, 2, \dots, \quad m = 2, 3, \dots\right]$$

9.* $$\int \frac{e^{ax^n}}{x^m}\, dx = -\frac{e^{ax^n}}{nx^n} + \frac{a \operatorname{Ei}\left(ax^n\right)}{n} \qquad \left[a \neq 0, \quad z = \frac{m-1}{n} = 1\right]$$

10.* $$\int \frac{e^{ax^n}}{x^m}\, dx = -\frac{e^{ax^n}}{2nx^{2n}} - \frac{ae^{ax^n}}{2nx^n} + \frac{a^2 \operatorname{Ei}\left(ax^n\right)}{2n} \qquad \left[a \neq 0, \quad z = \frac{m-1}{n} = 2\right]$$

11.* $$\int \frac{e^{ax^n}}{x^m}\, dx = -\frac{e^{ax^n}}{3nx^{3n}} - \frac{e^{ax^n}}{6nx^{2n}} - \frac{a^2 e^{ax^n}}{6nx^n} + \frac{a^3 \operatorname{Ei}\left(ax^n\right)}{6n} \qquad \left[a \neq 0, \quad z = \frac{m-1}{n} = 3\right]$$

12.* $$\int \frac{e^{ax^2}}{x^2}\, dx = -\frac{e^{ax^2}}{x} + \sqrt{a\pi}\operatorname{erfi}\left(\sqrt{a}x\right) \qquad \text{where } \operatorname{erfi}(z) = \frac{\operatorname{erf}(iz)}{i}$$
