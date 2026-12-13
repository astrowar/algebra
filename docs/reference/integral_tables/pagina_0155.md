# The Exponential Function
**106** ... **2.311**

## 2.3 The Exponential Function

**2.31 Forms containing $e^{ax}$**

**2.311** $$\int e^{ax}\, dx = \frac{e^{ax}}{a}$$

**2.312** $a^x$ in the integrands should be replaced with $e^{x \ln a} = a^x$

**2.313**

1. $$\int \frac{dx}{a + b e^{mx}} = \frac{1}{am}\left[ mx - \ln\left(a + b e^{mx}\right) \right]$$ PE (410)

2. $$\int \frac{dx}{1 + e^x} = \ln \frac{e^x}{1 + e^x} = x - \ln\left(1 + e^x\right)$$ PE (409)

**2.314** $$\begin{aligned} \int \frac{dx}{a e^{mx} + b e^{-mx}} &= \frac{1}{m\sqrt{ab}} \arctan\left( e^{mx} \sqrt{\frac{a}{b}} \right) \quad [ab > 0] \\ &= \frac{1}{2m\sqrt{-ab}} \ln \left| \frac{b + e^{mx}\sqrt{-ab}}{b - e^{mx}\sqrt{-ab}} \right| \quad [ab < 0] \end{aligned}$$ PE (411)

**2.315** $$\begin{aligned} \int \frac{dx}{\sqrt{a + b e^{mx}}} &= \frac{1}{m\sqrt{a}} \ln \frac{\sqrt{a + b e^{mx}} - \sqrt{a}}{\sqrt{a + b e^{mx}} + \sqrt{a}} \quad [a > 0] \\ &= \frac{2}{m\sqrt{-a}} \arctan \frac{\sqrt{a + b e^{mx}}}{\sqrt{-a}} \quad [a < 0] \end{aligned}$$

**2.32 The exponential combined with rational functions of $x$**

**2.321**

1. $$\int x^n e^{ax}\, dx = \frac{x^n e^{ax}}{a} - \frac{n}{a} \int x^{n-1} e^{ax}\, dx$$

2.$^{11}$ $$\int x^n e^{ax}\, dx = e^{ax} \left( \sum_{k=0}^{n} \frac{(-1)^k k! \binom{n}{k}}{a^{k+1}} x^{n-k} \right)$$

**2.322**

1. $$\int x e^{ax}\, dx = e^{ax} \left( \frac{x}{a} - \frac{1}{a^2} \right)$$

2. $$\int x^2 e^{ax}\, dx = e^{ax} \left( \frac{x^2}{a} - \frac{2x}{a^2} + \frac{2}{a^3} \right)$$

3. $$\int x^3 e^{ax}\, dx = e^{ax} \left( \frac{x^3}{a} - \frac{3x^2}{a^2} + \frac{6x}{a^3} - \frac{6}{a^4} \right)$$

4.$^{10}$ $$\int x^4 e^{ax}\, dx = e^{ax} \left( \frac{x^4}{a} - \frac{4x^3}{a^2} + \frac{12x^2}{a^3} - \frac{24x}{a^4} + \frac{24}{a^5} \right)$$

**2.323** $$\int P_m(x) e^{ax}\, dx = \frac{e^{ax}}{a} \sum_{k=0}^{m} (-1)^k \frac{P^{(k)}(x)}{a^k},$$

where $P_m(x)$ is a polynomial in $x$ of degree $m$ and $P^{(k)}(x)$ is the $k^{\text{th}}$ derivative of $P_m(x)$ with respect to $x$.
