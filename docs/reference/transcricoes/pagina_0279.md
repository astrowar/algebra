# Trigonometric Functions
**230** ... **2.667**

4. $$\int e^{ax} \tan^2 x \, dx = \frac{e^{ax}}{a} \, (a \tan x - 1) - a \int e^{ax} \tan x \, dx$$ (see **2.666 3**) TI 355

5. $$\int e^{ax} \cot x \, dx = \frac{e^{ax} \cot x}{a} + \frac{1}{a} \int \frac{e^{ax} \, dx}{\sin^2 x}$$ (see remark following **2.665**)

6. $$\int e^{ax} \cot^2 x \, dx = -\frac{e^{ax}}{a} \, (a \cot x + 1) + a \int e^{ax} \cot x \, dx$$

(see **2.666 5**)

**Integrals of type** $\int R\left(x, e^{ax}, \sin bx, \cos cx\right) \, dx$

**Notation:** $\sin t = -\dfrac{b}{\sqrt{a^2 + b^2}}$; $\quad \cos t = \dfrac{a}{\sqrt{a^2 + b^2}}$.

**2.667**

1. $$\begin{aligned} \int x^p e^{ax} \sin bx \, dx = \frac{x^p e^{ax}}{a^2 + b^2} \, (a \sin bx - b \cos bx) - \frac{p}{a^2 + b^2} \int x^{p-1} e^{ax} \, (a \sin bx - b \cos bx) \, dx \\ = \frac{x^p e^{ax}}{\sqrt{a^2 + b^2}} \sin(bx + t) - \frac{p}{\sqrt{a^2 + b^2}} \int x^{p-1} e^{ax} \sin(bx + t) \, dx \end{aligned}$$

2. $$\begin{aligned} \int x^p e^{ax} \cos bx \, dx = \frac{x^p e^{ax}}{a^2 + b^2} \, (a \cos bx + b \sin bx) - \frac{p}{a^2 + b^2} \int x^{p-1} e^{ax} \, (a \cos bx + b \sin bx) \, dx \\ = \frac{x^p e^{ax}}{\sqrt{a^2 + b^2}} \cos(bx + t) - \frac{p}{\sqrt{a^2 + b^2}} \int x^{p-1} e^{ax} \cos(bx + t) \, dx \end{aligned}$$

3. $$\int x^n e^{ax} \sin bx \, dx = e^{ax} \sum_{k=1}^{n+1} \frac{(-1)^{k+1} \, n! \, x^{n-k+1}}{(n - k + 1)! \, (a^2 + b^2)^{k/2}} \sin(bx + kt)$$

4. $$\int x^n e^{ax} \cos bx \, dx = e^{ax} \sum_{k=1}^{n+1} \frac{(-1)^{k+1} \, n! \, x^{n-k+1}}{(n - k + 1)! \, (a^2 + b^2)^{k/2}} \cos(bx + kt)$$

5. $$\int x e^{ax} \sin bx \, dx = \frac{e^{ax}}{a^2 + b^2} \left[ \left( ax - \frac{a^2 - b^2}{a^2 + b^2} \right) \sin bx - \left( bx - \frac{2ab}{a^2 + b^2} \right) \cos bx \right]$$

6. $$\int x e^{ax} \cos bx \, dx = \frac{e^{ax}}{a^2 + b^2} \left[ \left( ax - \frac{a^2 - b^2}{a^2 + b^2} \right) \cos bx + \left( bx - \frac{2ab}{a^2 + b^2} \right) \sin bx \right]$$

7. $$\begin{aligned} \int x^2 e^{ax} \sin bx \, dx = \frac{e^{ax}}{a^2 + b^2} \left\{ \left[ ax^2 - \frac{2\left(a^2 - b^2\right)}{a^2 + b^2} x + \frac{2a\left(a^2 - 3b^2\right)}{\left(a^2 + b^2\right)^2} \right] \sin bx \right. \\ \left. - \left[ bx^2 - \frac{4ab}{a^2 + b^2} x + \frac{2b\left(3a^2 - b^2\right)}{\left(a^2 + b^2\right)^2} \right] \cos bx \right\} \end{aligned}$$
