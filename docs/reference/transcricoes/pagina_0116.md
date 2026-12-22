# General integration rules
**67** ... **2.104**

TI 51a

If $a, b, \ldots, m$ are simple roots, that is, if $\alpha = \beta = \ldots = \mu = 1$, then
$$\frac{\varphi(x)}{f(x)} = \frac{A}{x-a} + \frac{B}{x-b} + \cdots + \frac{M}{x-m},$$
where
$$A = \frac{\varphi(a)}{f'(a)}, \qquad B = \frac{\varphi(b)}{f'(b)}, \qquad \ldots, \qquad M = \frac{\varphi(m)}{f'(m)}.$$
If some of the roots of the equation $f(x) = 0$ are imaginary, we group together the fractions that represent conjugate roots of the equation. Then, after certain manipulations, we represent the corresponding pairs of fractions in the form of real fractions of the form
$$\frac{M_1 x + N_1}{x^2 + 2Bx + C} + \frac{M_2 x + N_2}{(x^2 + 2Bx + C)^2} + \cdots + \frac{M_p x + N_p}{(x^2 + 2Bx + C)^p}.$$

**2.103** Thus, the integration of a proper rational fraction $\frac{\varphi(x)}{f(x)}$ reduces to integrals of the form $\int \frac{g \, dx}{(x-a)^\alpha}$ or $\int \frac{Mx + N}{(A + 2Bx + Cx^2)^p} \, dx$. Fractions of the first form yield rational functions for $\alpha > 1$ and logarithms for $\alpha = 1$. Fractions of the second form yield rational functions and logarithms or arctangents:

1. $$\int \frac{g \, dx}{(x-a)^\alpha} = g \int \frac{d(x-a)}{(x-a)^\alpha} = -\frac{g}{(\alpha - 1)(x-a)^{\alpha - 1}}$$

2. $$\int \frac{g \, dx}{x-a} = g \int \frac{d(x-a)}{x-a} = g \ln |x-a|$$

3. $$\int \frac{Mx + N}{(A + 2Bx + Cx^2)^p} \, dx = \frac{NB - MA + (NC - MB)x}{2(p-1)(AC - B^2)(A + 2Bx + Cx^2)^{p-1}} + \frac{(2p-3)(NC - MB)}{2(p-1)(AC - B^2)} \int \frac{dx}{(A + 2Bx + Cx^2)^{p-1}}$$

4. $$\begin{aligned} \int \frac{dx}{A + 2Bx + Cx^2} &= \frac{1}{\sqrt{AC - B^2}} \arctan \frac{Cx + B}{\sqrt{AC - B^2}} & \text{for } [AC > B^2] \\ &= \frac{1}{2\sqrt{B^2 - AC}} \ln \left| \frac{Cx + B - \sqrt{B^2 - AC}}{Cx + B + \sqrt{B^2 - AC}} \right| & \text{for } [AC < B^2] \end{aligned}$$

5. $$\begin{aligned} \int \frac{(Mx + N) \, dx}{A + 2Bx + Cx^2} &= \frac{M}{2C} \ln |A + 2Bx + Cx^2| + \frac{NC - MB}{C\sqrt{AC - B^2}} \arctan \frac{Cx + B}{\sqrt{AC - B^2}} & \text{for } [AC > B^2] \\ &= \frac{M}{2C} \ln |A + 2Bx + Cx^2| + \frac{NC - MB}{2C\sqrt{B^2 - AC}} \ln \left| \frac{Cx + B - \sqrt{B^2 - AC}}{Cx + B + \sqrt{B^2 - AC}} \right| & \text{for } [AC < B^2] \end{aligned}$$

**The Ostrogradskiy–Hermite method**

**2.104** By means of the Ostrogradskiy-Hermite method, we can find the rational part of $\int \frac{\varphi(x)}{f(x)} \, dx$ without finding the roots of the equation $f(x) = 0$ and without decomposing the integrand into partial fractions:
