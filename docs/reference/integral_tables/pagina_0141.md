# Algebraic Functions
**92** ... **2.249**

17. $$\int \frac{z^3\, dx}{t^2 \sqrt{z}} = -\frac{z^3 \sqrt{z}}{\Delta t} + \frac{b z^2 \sqrt{z}}{\beta \Delta} + \frac{5 b z \sqrt{z}}{3 \beta^2} + \frac{5 b \Delta \sqrt{z}}{\beta^3} + \frac{5 \Delta^2 b}{2 \beta^3} \int \frac{dx}{t \sqrt{z}}$$

(see **2.246**)

18.$^3$ $$\int \frac{z\, dx}{t^3 \sqrt{z}} = -\frac{z \sqrt{z}}{2 \Delta t^2} + \frac{b z \sqrt{z}}{4 \Delta^2 t} - \frac{b^2 \sqrt{z}}{4 \beta \Delta^2} + \frac{b^2}{8 \beta \Delta} \int \frac{dx}{t \sqrt{z}}$$ (see **2.246**)

19. $$\int \frac{z^2\, dx}{t^3 \sqrt{z}} = -\frac{z^2 \sqrt{z}}{2 \Delta t^2} + \frac{b z^2 \sqrt{z}}{4 \Delta^2 t} + \frac{b^2 z \sqrt{z}}{4 \beta \Delta^2} + \frac{3 b^2 \sqrt{z}}{4 \beta^2 \Delta} + \frac{3 b^2}{8 \beta^2} \int \frac{dx}{t \sqrt{z}}$$

(see **2.246**)

20. $$\int \frac{z^3\, dx}{t^3 \sqrt{z}} = -\frac{z^3 \sqrt{z}}{2 \Delta t^2} + \frac{3 b z^3 \sqrt{z}}{\Delta^2 t} + \frac{3 b^2 z^2 \sqrt{z}}{4 \beta \Delta^2} + \frac{5 b^2 z \sqrt{z}}{4 \beta^2 \Delta} + \frac{15 b^2 \sqrt{z}}{4 \beta^3} + \frac{15 b^2 \Delta}{8 \beta^3} \int \frac{dx}{t \sqrt{z}}$$

(see **2.246**)

**2.249**

1. $$\begin{aligned} \int \frac{dx}{z^m t^n \sqrt{z}} &= \frac{2}{(2m-1)\Delta}\, \frac{\sqrt{z}}{t^{n-1} z^m} + \frac{(2n+2m-3)\beta}{(2m-1)\Delta} \int \frac{dx}{t^n z^{m-1} \sqrt{z}} \\ &= -\frac{1}{(n-1)\Delta}\, \frac{\sqrt{z}}{z^m t^{n-1}} - \frac{(2n+2m-3)b}{2(n-1)\Delta} \int \frac{dx}{t^{n-1} z^m \sqrt{z}} \end{aligned}$$

LA 177 (4)

2. $$\begin{aligned} \int \frac{dx}{z^m t^n \sqrt{z}} &= \frac{\sqrt{z}}{z^m} \left[ \frac{-1}{(n-1)\Delta}\, \frac{1}{t^{n-1}} \right. \\ &\quad \left. + \sum_{k=2}^{n-1} (-1)^k \frac{(2n+2m-3)(2n+2m-5)\ldots(2n+2m-2k+1) b^{k-1}}{2^{k-1}(n-1)(n-2)\ldots(n-k)\Delta^k} \cdot \frac{1}{t^{n-k}} \right] \\ &\quad + (-1)^{n-1} \frac{(2n+2m-3)(2n+2m-5)\ldots(-2m+3)(-2m+1) b^{n-1}}{2^{n-1}(n-1)!\, \Delta^{n-1}} \int \frac{dx}{t z^m \sqrt{z}} \end{aligned}$$

For $n=1$

$$\int \frac{dx}{z^m t \sqrt{z}} = \frac{2}{(2m-1)\Delta}\, \frac{1}{z^{m-1}\sqrt{z}} + \frac{\beta}{\Delta} \int \frac{dx}{t z^{m-1} \sqrt{z}}$$

**2.25** **Forms containing $\sqrt{a+bx+cx^2}$**

**Integration techniques**

**2.251** It is possible to rationalize the integrand in integrals of the form $\int R\left(x, \sqrt{a+bx+cx^2}\right)\, dx$ by using one or more of the following three substitutions, known as the “Euler substitutions”:

1. $$\sqrt{a+bx+cx^2} = xt \pm \sqrt{a} \quad \text{for } a > 0;$$
2. $$\sqrt{a+bx+cx^2} = t \pm x\sqrt{c} \quad \text{for } c > 0;$$
3. $$\sqrt{c\,(x-x_1)(x-x_2)} = t\,(x-x_1) \quad \text{when } x_1 \text{ and } x_2 \text{ are real roots of the equation } a+bx+cx^2 = 0.$$
