# Trigonometric Functions
**208** ... **2.614**

1. $$\int \frac{dx}{\sqrt{1-p^2 \cos^2 x}} = -\frac{1}{p} F\left(\arcsin\left(p \cos x\right), \frac{1}{p}\right) \qquad [p > 1]$$

2. $$\int \sqrt{1-p^2 \cos^2 x} \, dx = \frac{p^2-1}{p} F\left(\arcsin\left(p \cos x\right), \frac{1}{p}\right) - p E\left(\arcsin\left(p \cos x\right), \frac{1}{p}\right)$$

**2.614** Integrals of the form $\int R\left(\sin x, \cos x, \sqrt{1+p^2 \cos^2 x}\right) dx$.

To find integrals of the type $\int R\left(\sin x, \cos x, \sqrt{1+p^2 \cos^2 x}\right) dx$, we need to make the substitution $x = \frac{\pi}{2} - y$. This yields

$$\int R\left(\sin x, \cos x, \sqrt{1+p^2 \cos^2 x}\right) dx = -\int R\left(\cos y, \sin y, \sqrt{1+p^2 \sin^2 y}\right) dy.$$

To calculate the integrals $-\int R\left(\cos y, \sin y, \sqrt{1+p^2 \sin^2 y}\right) dy$, we need to use first what was said in **2.598** and **2.612** and then, after returning to the variable $x$, the formulas

1. $$\int \frac{dx}{\sqrt{1+p^2 \cos^2 x}} = \frac{1}{\sqrt{1+p^2}} F\left(x, \frac{p}{\sqrt{1+p^2}}\right)$$

2. $$\int \sqrt{1+p^2 \cos^2 x} \, dx = \sqrt{1+p^2} \, E\left(x, \frac{p}{\sqrt{1+p^2}}\right)$$

**2.615** Integrals of the form $\int R\left(\sin x, \cos x, \sqrt{a^2 \cos^2 x - 1}\right) dx \qquad [a > 1]$.

To find integrals of the type $\int R\left(\sin x, \cos x, \sqrt{a^2 \cos^2 x - 1}\right) dx$, we need to make the substitution $x = \frac{\pi}{2} - y$. This yields

$$\int R\left(\sin x, \cos x, \sqrt{a^2 \cos^2 x - 1}\right) dx = -\int R\left(\cos y, \sin y, \sqrt{a^2 \sin^2 y - 1}\right) dy$$

To calculate the integrals $-\int R\left(\cos y, \sin y, \sqrt{a^2 \sin^2 y - 1}\right) dy$, we use what was said in **2.611** and then, after returning to the variable $x$, we use the formulas

1. $$\int \frac{dx}{\sqrt{a^2 \cos^2 x - 1}} = \frac{1}{a} F\left(\arcsin\left(\frac{a \sin x}{\sqrt{a^2-1}}\right), \frac{\sqrt{a^2-1}}{a}\right)$$
$$[a > 1]$$

2. $$\begin{aligned} \int \sqrt{a^2 \cos^2 x - 1} \, dx = a \, E\left(\arcsin\left(\frac{a \sin x}{\sqrt{a^2-1}}\right), \frac{\sqrt{a^2-1}}{a}\right) \\ -\frac{1}{a} F\left(\arcsin\left(\frac{a \sin x}{\sqrt{a^2-1}}\right), \frac{\sqrt{a^2-1}}{a}\right) \qquad [a > 1] \end{aligned}$$
