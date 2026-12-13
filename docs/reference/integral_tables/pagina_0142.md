# Forms containing $\sqrt{a+bx+cx^2}$
**93** ... **2.252**

**2.252** Besides the Euler substitutions, there is also the following method of calculating integrals of the form $\int R\left(x,\sqrt{a+bx+cx^2}\right)\,dx$. By removing the irrational expressions in the denominator and performing simple algebraic operations, we can reduce the integrand to the sum of some rational function of $x$ and an expression of the form $\frac{P_1(x)}{P_2(x)\sqrt{a+bx+cx^2}}$, where $P_1(x)$ and $P_2(x)$ are both polynomials.

By separating the integral portion of the rational function $\frac{P_1(x)}{P_2(x)}$ from the remainder and decomposing the latter into partial fractions, we can reduce the integral of these partial fractions to the sum of integrals, each of which is in one of the following three forms:

1. $$\int \frac{P(x)\,dx}{\sqrt{a+bx+cx^2}},$$ where $P(x)$ is a polynomial of some degree $r$;

2. $$\int \frac{dx}{(x+p)^k\sqrt{a+bx+cx^2}};$$

3. $$\int \frac{(Mx+N)\,dx}{(a+\beta x+x^2)^m\sqrt{c\,(a_1+b_1 x+x^2)}}, \qquad \left(a_1=\frac{a}{c}, \quad b_1=\frac{b}{c}\right).$$

In more detail:

1. $$\int \frac{P(x)\,dx}{\sqrt{a+bx+cx^2}} = Q(x)\sqrt{a+bx+cx^2} + \lambda\int \frac{dx}{\sqrt{a+bx+cx^2}},$$ where $Q(x)$ is a polynomial of degree $(r-1)$. Its coefficients, and also the number $\lambda$, can be calculated by the method of undetermined coefficients from the identity

$$P(x) = Q'(x)\left(a+bx+cx^2\right) + \frac{1}{2}Q(x)(b+2cx) + \lambda$$ LI II 77

Integrals of the form $\int \frac{P(x)\,dx}{\sqrt{a+bx+cx^2}}$ (where $r \le 3$) can also be calculated by use of formulas **2.26**.

2. Integrals of the form $\int \frac{P(x)\,dx}{(x+p)^k\sqrt{a+bx+cx^2}}$, where the degree $n$ of the polynomial $P(x)$ is lower than $k$ can, by means of the substitution $t = \frac{1}{x+p}$, be reduced to an integral of the form $\int \frac{P(t)\,dt}{\sqrt{a+\beta t+\gamma t^2}}$. (See also **2.281**).

3. Integrals of the form $\int \frac{(Mx+N)\,dx}{(\alpha+\beta x+x^2)^m\sqrt{c\,(a_1+b_1 x+x^2)}}$ can be calculated by the following procedure:

- If $b_1 \ne \beta$, by using the substitution

$$x = \frac{a_1-\alpha}{\beta b_1} + \frac{t-1}{t+1}\,\frac{\sqrt{(a_1-\alpha)^2 - (\alpha b_1 - a_1\beta)(\beta - b_1)}}{\beta - b_1}$$
