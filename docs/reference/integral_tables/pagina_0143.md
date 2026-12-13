# Algebraic Functions
**94** ... **2.260**

we can reduce this integral to an integral of the form $\int \frac{P(t)\, dt}{(t^2 + p)^m \sqrt{c\left(t^2 + q\right)}}$, where $P(t)$ is a polynomial of degree no higher than $2m-1$. The integral $\int \frac{P(t)\, dt}{(t^2 + p)^m \sqrt{t^2 + q}}$ can be reduced to the sum of integrals of the forms $\int \frac{t\, dt}{(t^2 + p)^k \sqrt{t^2 + q}}$ and $\int \frac{dt}{(t^2 + p)^k \sqrt{t^2 + q}}$.

* If $b_1 = \beta$, we can reduce it to integrals of the form $\int \frac{P(t)\, dt}{(t^2 + p)^m \sqrt{c\left(t^2 + q\right)}}$ by means of the substitution $t = x + \frac{b_1}{2}$.

The integral $\int \frac{t\, dt}{(t^2 + p)^k \sqrt{c\left(t^2 + q\right)}}$ can be evaluated by means of the substitution $t^2 + q = u^2$.

The integral $\int \frac{dt}{(t^2 + p)^k \sqrt{c\left(t^2 + q\right)}}$ can be evaluated by means of the substitution $\frac{t}{\sqrt{t^2 + q}} = v$ (see also **2.283**).

FI II 78-82

**2.26 Forms containing $\sqrt{a + bx + cx^2}$ and integral powers of $x$**

Notation: $R = a + bx + cx^2$, $\quad \Delta = 4ac - b^2$

For simplified formulas for the case $b = 0$, see **2.27**.

**2.260**

1. $$\int x^m \sqrt{R^{2n+1}}\, dx = \frac{x^{m-1}\sqrt{R^{2n+3}}}{(m+2n+2)c} - \frac{(2m+2n+1)b}{2(m+2n+2)c} \int x^{m-1}\sqrt{R^{2n+1}}\, dx - \frac{(m-1)a}{(m+2n+2)c} \int x^{m-2}\sqrt{R^{2n+1}}\, dx$$

TI (192)a

2. $$\int \sqrt{R^{2n+1}}\, dx = \frac{2cx+b}{4(n+1)c} \sqrt{R^{2n+1}} + \frac{2n+1}{8(n+1)} \frac{\Delta}{c} \int \sqrt{R^{2n-1}}\, dx$$

TI (188)

3. $$\int \sqrt{R^{2n+1}}\, dx = \frac{(2cx+b)\sqrt{R}}{4(n+1)c} \left\{ R^n + \sum_{k=0}^{n-1} \frac{(2n+1)(2n-1)\ldots(2n-2k+1)}{8^{k+1}n(n-1)\ldots(n-k)} \left(\frac{\Delta}{c}\right)^{k+1} R^{n-k-1} \right\} + \frac{(2n+1)!!}{8^{n+1}(n+1)!} \left(\frac{\Delta}{c}\right) \int \frac{dx}{\sqrt{R}}$$

TI (190)

**2.261**$^{11}$ For $n = -1$

$$\int \frac{dx}{\sqrt{R}} = \frac{1}{\sqrt{c}} \ln \left( \frac{2\sqrt{cR} + 2cx + b}{\sqrt{\Delta}} \right) \qquad [c > 0]$$

TI (127)

$$= \frac{1}{\sqrt{c}} \operatorname{arcsinh} \left( \frac{2cx+b}{\sqrt{\Delta}} \right) \qquad [c > 0, \quad \Delta > 0]$$

DW

$$= \frac{1}{\sqrt{c}} \ln(2cx+b) \qquad [c > 0, \quad \Delta = 0]$$

DW

$$= \frac{-1}{\sqrt{-c}} \arcsin \left( \frac{2cx+b}{\sqrt{-\Delta}} \right) \qquad [c < 0, \quad \Delta < 0]$$

TI (128)
