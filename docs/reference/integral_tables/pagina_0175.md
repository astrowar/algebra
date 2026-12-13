# Hyperbolic Functions
**126** ... **2.443**

**2.443**

1. $$\int \frac{A + B \cosh x}{(a + b \cosh x)^n}\, dx = \frac{aB - bA}{(n-1)(a^2 - b^2)} \cdot \frac{\sinh x}{(a + b \cosh x)^{n-1}} + \frac{1}{(n-1)(a^2 - b^2)} \int \frac{(n-1)(aA - bB) + (n-2)(aB - bA)\cosh x}{(a + b \cosh x)^{n-1}}\, dx$$

For $n = 1$:

2. $$\int \frac{A + B \cosh x}{a + b \cosh x}\, dx = \frac{B}{b}x - \frac{aB - bA}{b}\int \frac{dx}{a + b \cosh x} \qquad \text{(see } \mathbf{2.443}\ 3\text{)}$$

3. $$\begin{aligned} \int \frac{dx}{a + b \cosh x} &= \frac{1}{\sqrt{b^2 - a^2}} \arcsin \frac{b + a \cosh x}{a + b \cosh x} \\ &= -\frac{1}{\sqrt{b^2 - a^2}} \arcsin \frac{b + a \cosh x}{a + b \cosh x} \\ &= \frac{1}{\sqrt{a^2 - b^2}} \ln \frac{a + b + \sqrt{a^2 - b^2}\,\tanh \frac{x}{2}}{a + b - \sqrt{a^2 - b^2}\,\tanh \frac{x}{2}} \end{aligned} \qquad \begin{aligned} &\left[b^2 > a^2, \quad x < 0\right] \\ &\left[b^2 > a^2, \quad x > 0\right] \\ &\left[a^2 > b^2\right] \end{aligned}$$

**2.444**

1. $$\begin{aligned} \int \frac{dx}{\cosh a + \cosh x} &= \operatorname{cosech} a \left[ \ln \cosh \frac{x+a}{2} - \ln \cosh \frac{x-a}{2} \right] \\ &= 2 \operatorname{cosech} a \operatorname{arctanh} \left( \tanh \frac{x}{2} \tanh \frac{a}{2} \right) \end{aligned}$$

2.$^{11}$ $$\int \frac{dx}{\cos a + \cosh x} = 2 \operatorname{cosec} a \arctan \left( \tanh \frac{x}{2} \tan \frac{a}{2} \right)$$

**2.445**

1. $$\int \frac{B \sinh x}{(a + b \cosh x)^n}\, dx = -\frac{B}{(n-1)b(a + b \cosh x)^{n-1}} \qquad [n \neq 1]$$

For $n = 1$:

2. $$\int \frac{B \sinh x}{a + b \cosh x}\, dx = \frac{B}{b} \ln (a + b \cosh x) \qquad \text{(see } \mathbf{2.443}\ 3\text{)}$$

In evaluating definite integrals by use of formulas **2.441**–**2.443** and **2.445**, one may not take the integral over points at which the integrand becomes infinite, that is, over the points

$$x = \operatorname{arcsinh}\left(-\frac{a}{b}\right)$$

in formulas **2.441** or **2.442** or over the points

$$x = \operatorname{arccosh}\left(-\frac{a}{b}\right)$$

in formulas **2.443** or **2.445**. Formulas **2.443** are not applicable for $a^2 = b^2$. Instead, we may use the following formulas in these cases:
