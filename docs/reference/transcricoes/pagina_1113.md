# Differentiation of Definite Integral Containing a Parameter
**1064** ... **12.21**

$$\int_a^\infty f(x)g(x)\,dx = \mu \int_a^\infty g(x)\,dx,$$ CA 123

where $m \le \mu \le M$ and $m, M$ are, respectively, the lower and upper bounds of $f(x)$ for $x \ge a$.

**12.114 Second mean value theorem for infinite integrals**

Let $f(x)$ be bounded and monotonic when $x \ge a$, and $g(x)$ be bounded and integrable in the arbitrary interval $[a, b]$ in which it experiences only a finite number of changes of sign. Then, provided $\int_a^\infty g(x)\,dx$ is finite,

$$\int_a^\infty f(x)g(x)\,dx = f(a+0) \int_a^\xi g(x)\,dx + f(\infty) \int_\xi^\infty g(x)\,dx,$$ CA 123

with $a \le \xi \le \infty$.

**12.21 Differentiation of Definite Integral Containing a Parameter**

**12.211 Differentiation when limits are finite**

Let $\phi(\alpha)$ and $\psi(\alpha)$ be twice differentiable functions in some interval $c \le \alpha \le d$, and let $f(x, \alpha)$ be both integrable with respect to $x$ over the interval $\phi(\alpha) \le x \le \psi(\alpha)$ and differentiable with respect to $\alpha$. Then,

$$\frac{d}{d\alpha} \int_{\phi(\alpha)}^{\psi(\alpha)} f(x, \alpha)\,dx = \left(\frac{d\psi}{d\alpha}\right) f(\psi(\alpha), \alpha) - \left(\frac{d\phi}{d\alpha}\right) f(\phi(\alpha), \alpha) + \int_{\phi(\alpha)}^{\psi(\alpha)} \frac{\partial f}{\partial \alpha}\,dx.$$ FI II 680

**12.212 Differentiation when a limit is infinite**

Let $f(x, \alpha)$ and $\partial f / \partial \alpha$ both be integrable with respect to $x$ over the semi-infinite region $x \ge a$, $b \le \alpha < c$. Then, if the integral

$$f(\alpha) = \int_a^\infty f(x, \alpha)\,dx$$

exists for all $b \le \alpha \le c$, and if $\int_a^\infty \frac{\partial f}{\partial \alpha}\,dx$ is uniformly convergent for $\alpha$ in $[b, c]$, it follows that

$$\frac{d}{d\alpha} \int_a^\infty f(x, \alpha)\,dx = \int_a^\infty \frac{\partial f}{\partial \alpha}\,dx$$

**12.31 Integral Inequalities**

**12.311 Cauchy-Schwarz-Buniakovsky inequality for integrals**

Let $f(x)$ and $g(x)$ be any two real integrable functions on $[a, b]$. Then,

$$\left(\int_a^b f(x)g(x)\,dx\right)^2 \le \left(\int_a^b f^2(x)\,dx\right) \left(\int_a^b g^2(x)\,dx\right),$$

and the equality will hold if, and only if, $f(x) = kg(x)$, with $k$ real. BB 21

**12.312 Hölder's inequality for integrals**

Let $f(x)$ and $g(x)$ be any two real functions for which $|f(x)|^p$ and $|g(x)|^q$ are integrable on $[a, b]$ with $p > 1$ and $\frac{1}{p} + \frac{1}{q} = 1$; then
