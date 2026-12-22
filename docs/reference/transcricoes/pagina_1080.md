# Confluent hypergeometric series of two variables
**1031** ... **9.262**

**9.255** Differential equations leading to parabolic cylinder functions:

1. $$ \frac{d^2 u}{d z^2} + \left(p + \frac{1}{2} - \frac{z^2}{4}\right) u = 0 $$

The solutions are $u = D_p(z), D_p(-z), D_{-p-1}(iz)$, and $D_{-p-1}(-iz)$.
(These four solutions are linearly dependent. See **9.248**.)

2. $$ \frac{d^2 u}{d z^2} + (z^2 + \lambda) u = 0, \qquad u = D_{-\frac{1+i\lambda}{2}}[\pm(1+i)z] $$ EH II 118(12,13)a, MO 123

3.$^7$ $$ \frac{d^2 u}{d z^2} + z \frac{du}{dz} + (p+1) u = 0, \qquad u = e^{-z^2/4} D_p(z) $$ MO 123

**9.26 Confluent hypergeometric series of two variables**

**9.261**

1.$^6$ $$ \Phi_1(\alpha, \beta, \gamma, x, y) = \sum_{m,n=0}^{\infty} \frac{(\alpha)_{m+n}(\beta)_m}{(\gamma)_{m+n} m! n!} x^m y^n \qquad [|x| < 1] $$ EH I 225(20)

2. $$ \Phi_2(\beta, \beta', \gamma, x, y) = \sum_{m,n=0}^{\infty} \frac{(\beta)_m (\beta')_n}{(\gamma)_{m+n} m! n!} x^m y^n $$ EH I 225(21)a, ET I 385

3. $$ \Phi_3(\beta, \gamma, x, y) = \sum_{m,n=0}^{\infty} \frac{(\beta)_m}{(\gamma)_{m+n} m! n!} x^m y^n $$ EH I 225(22)

The functions $\Phi_1$, $\Phi_2$, $\Phi_3$ satisfy the following systems of partial differential equations:

**9.262**

1. $z = \Phi_1(\alpha, \beta, \gamma, x, y)$ EH I 235(23)

$$ \begin{aligned} x(1-x) \frac{\partial^2 z}{\partial x^2} + y(1-x) \frac{\partial^2 z}{\partial x \partial y} + [\gamma - (\alpha + \beta + 1)x] \frac{\partial z}{\partial x} - \beta y \frac{\partial z}{\partial y} - \alpha \beta z = 0, \\ y \frac{\partial^2 z}{\partial y^2} + x \frac{\partial^2 z}{\partial x \partial y} + (\gamma - y) \frac{\partial z}{\partial y} - x \frac{\partial z}{\partial x} - \alpha z = 0 \end{aligned} $$

2. $z = \Phi_2(\beta, \beta', \gamma, x, y)$ EH I 235(24)

$$ \begin{aligned} x \frac{\partial^2 z}{\partial x^2} + y \frac{\partial^2 z}{\partial x \partial y} + (\gamma - x) \frac{\partial z}{\partial x} - \beta z = 0, \\ y \frac{\partial^2 z}{\partial y^2} + x \frac{\partial^2 z}{\partial x \partial y} + (\gamma - y) \frac{\partial z}{\partial y} - \beta' z = 0 \end{aligned} $$
