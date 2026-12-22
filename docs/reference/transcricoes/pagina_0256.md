# Elliptic and pseudo-elliptic integrals
**207** ... **2.613**

from which we obtain

$$
\begin{aligned}
\int \frac{dx}{\sqrt{\left(a^2 \sin^2 x - 1\right)^5}} &= \frac{2a^4 \left(a^2 - 2\right) \sin^2 x - \left(3a^2 - 5\right) a^2}{3 \left(1 - a^2\right)^2 \sqrt{\left(a^2 \sin^2 x - 1\right)^3}} \sin x \cos x + \frac{1}{3 \left(1 - a^2\right)^2 a} \\
&\quad \times \left\{ \left(a^2 - 3\right) F\left( \alpha, \frac{\sqrt{a^2 - 1}}{a} \right) - 2a^2 \left(a^2 - 2\right) E\left( \alpha, \frac{\sqrt{a^2 - 1}}{a} \right) \right\} \\
&\quad \left[a^2 > 1\right]
\end{aligned}
$$

3. We rewrite equation **2.584** 71 in the form

$$
\int \frac{dx}{\sin x \cos x i \sqrt{a^2 \sin^2 x - 1}} = \int \frac{\cot x \, dx}{i \sqrt{a^2 \sin^2 x - 1}} + \int \frac{\tan x \, dx}{i \sqrt{a^2 \sin^2 x - 1}},
$$

from which we obtain

$$
\begin{aligned}
\int \frac{dx}{\sin x \cos x \sqrt{a^2 \sin^2 x - 1}} &= \frac{1}{2\sqrt{a^2 - 1}} \ln \frac{\sqrt{a^2 - 1} + \sqrt{a^2 \sin^2 x - 1}}{\sqrt{a^2 - 1} - \sqrt{a^2 \sin^2 x - 1}} - \arcsin\left( \frac{1}{a \sin x} \right) \\
&\quad \left[a^2 > 1\right]
\end{aligned}
$$

**2.612** Integrals of the form $\int R\left(\sin x, \cos x, \sqrt{1 - k^2 \cos^2 x}\right) dx$.

To find integrals of the form $\int R\left(\sin x, \cos x, \sqrt{1 - k^2 \cos^2 x}\right) dx$, we make the substitution $x = \frac{\pi}{2} - y$, which yields

$$
\int R\left(\sin x, \cos x, \sqrt{1 - k^2 \cos^2 x}\right) dx = -\int R\left(\cos y, \sin y, \sqrt{1 - k^2 \sin^2 y}\right) dy.
$$

The integrals $\int R\left(\cos y, \sin y, \sqrt{1 - k^2 \sin^2 y}\right) dy$ are found from formulas **2.583** and **2.584**. As a result of the use of these formulas (where it is assumed that the original integral can be reduced only to integrals of the first and second Legendre forms), when we replace the functions $F(x, k)$ and $E(x, k)$ with the corresponding integrals, we obtain an expression of the form

$$
- g\left(\cos y, \sin y\right) - A \int \frac{dy}{\sqrt{1 - k^2 \sin^2 y}} - B \int \sqrt{1 - k^2 \sin^2 y} \, dy
$$

Returning now to the original variable $x$, we obtain

$$
\int R\left(\sin x, \cos x, \sqrt{1 - k^2 \cos^2 x}\right) dx = - g\left(\sin x, \cos x\right) - A \int \frac{dx}{\sqrt{1 - k^2 \cos^2 x}} - B \int \sqrt{1 - k^2 \cos^2 x} \, dx
$$

The integrals appearing in this expression are found from the formulas

1. $$\int \frac{dx}{\sqrt{1 - k^2 \cos^2 x}} = F\left( \arcsin\left( \frac{\sin x}{\sqrt{1 - k^2 \cos^2 x}} \right), k \right)$$

2. $$\int \sqrt{1 - k^2 \cos^2 x} \, dx = E\left( \arcsin\left( \frac{\sin x}{\sqrt{1 - k^2 \cos^2 x}} \right), k \right) - \frac{k^2 \sin x \cos x}{\sqrt{1 - k^2 \cos^2 x}}$$

**2.613** Integrals of the form $\int R\left(\sin x, \cos x, \sqrt{1 - p^2 \cos^2 x}\right) dx$ $\quad [p > 1]$.

To find integrals of the type $\int R\left(\sin x, \cos x, \sqrt{1 - p^2 \cos^2 x}\right) dx$, where $[p > 1]$, we proceed as in section **2.612**. Here, we use the formulas
