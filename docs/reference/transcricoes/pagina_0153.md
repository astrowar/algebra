# Algebraic Functions
**104** ... **2.290**

$$
\begin{aligned}
I_2 &= \arctan \sqrt{\frac{p}{b^2-4(a+p)c}}\, \frac{b+2cx}{\sqrt{R}} && \left[p\{b^2-4(a+p)c\} > 0, \quad p<0\right] \\
&= -\arctan \sqrt{\frac{p}{b^2-4(a+p)c}}\, \frac{b+2cx}{\sqrt{R}} && \left[p\{b^2-4(a+p)c\} > 0, \quad p>0\right] \\
&= \frac{1}{2i} \ln \frac{\sqrt{4(a+p)c-b^2}\sqrt{R} + \sqrt{p}\,(b+2cx)}{\sqrt{4(a+p)c-b^2}\sqrt{R} - \sqrt{p}\,(b+2cx)} && \left[p\{b^2-4(a+p)c\} < 0, \quad p>0\right] \\
&= \frac{1}{2i} \ln \frac{\sqrt{b^2-4(a+p)c}\sqrt{R} - \sqrt{-p}\,(b+2cx)}{\sqrt{b^2-4(a+p)c}\sqrt{R} + \sqrt{-p}\,(b+2cx)} && \left[p\{b^2-4(a+p)c\} < 0, \quad p<0\right]
\end{aligned}
$$

## 2.29 Integrals that can be reduced to elliptic or pseudo-elliptic integrals

**2.290** Integrals of the form $\int R\left(x, \sqrt{P(x)}\right)\, dx$, where $P(x)$ is a third- or fourth-degree polynomial, can, by means of algebraic transformations, be reduced to a sum of integrals expressed in terms of elementary functions and elliptic integrals (see **8.11**). Since the substitutions that transform the given integral into an elliptic integral in the normal Legendre form are different for different intervals of integration, the corresponding formulas are given in the chapter on definite integrals (see **3.13**, **3.17**).

**2.291** Certain integrals of the form $\int R\left(x, \sqrt{P(x)}\right)\, dx$, where $P_n(x)$ is a polynomial of not more than fourth degree, can be reduced to integrals of the form $\int R\left(x, \sqrt[k]{P_n(x)}\right)\, dx$ with $k \geq 2$. Below are examples of this procedure.

1. $$\int \frac{dx}{\sqrt{1-x^6}} = -\int \frac{dz}{\sqrt{3+3z^2+z^4}} \qquad \left[x^2 = \frac{1}{1+z^2}\right]$$

2. $$\begin{aligned} \int \frac{dx}{\sqrt{a+bx^2+cx^4+dx^6}} &= \frac{1}{2} \int \frac{dz}{\sqrt{az+bz^2+cz^3+dz^4}} \\ &\qquad\qquad \left[x^2 = z\right] \end{aligned}$$

3. $$\int \left(a+2bx+cx^2+gx^3\right)^{\pm 1/3} dx = \frac{3}{2} \int \frac{z^2 A^{\pm \frac{1}{3}}\, dz}{B}$$

$$\left[a+2bx+cx^2 = z^3, \quad A = g\left(\frac{-b+\sqrt{b^2+(z^3-a)c}}{c}\right)^3 + z^3, \quad B = \sqrt{b^2+(z^3-a)c}\right]$$

4. $$\begin{aligned} \int \frac{dx}{\sqrt{a+bx+cx^2+dx^3+cx^4+bx^5+ax^6}} \\ &= -\frac{1}{\sqrt{2}} \int \frac{dx}{\sqrt{(z+1)p}} - \frac{1}{\sqrt{2}} \int \frac{dz}{\sqrt{(z-1)p}} \qquad \left[x = z+\sqrt{z^2-1}\right] \\ &= -\frac{1}{\sqrt{2}} \int \frac{d}{\sqrt{(z+1)p}} + \frac{1}{\sqrt{2}} \int \frac{dz}{\sqrt{(z-1)p}} \qquad \left[x = z-\sqrt{z^2-1}\right] \end{aligned}$$

where $p = 2a\left(4z^3-3z\right) + 2b\left(2z^2-1\right) + 2cz + d$.
