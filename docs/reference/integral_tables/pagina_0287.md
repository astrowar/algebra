# Logarithms and Inverse-Hyperbolic Functions
**238** ... **2.721**

**2.72–2.73 Combinations of logarithms and algebraic functions**

**2.721**

1. $$\int x^n \ln^m x \, dx = \frac{x^{n+1} \ln^m x}{n+1} - \frac{m}{n+1} \int x^n \ln^{m-1} x \, dx \quad (\text{see } \mathbf{2.722})$$

For $n = -1$

2. $$\int \frac{\ln^m x \, dx}{x} = \frac{\ln^{m+1} x}{m+1}$$

For $n = -1$ and $m = -1$

3. $$\int \frac{dx}{x \ln x} = \ln(\ln x)$$

**2.722** $$\int x^n \ln^m x \, dx = \frac{x^{n+1}}{m+1} \sum_{k=0}^{m} (-1)^k (m+1)m(m-1)\cdots(m-k+1) \frac{\ln^{m-k} x}{(n+1)^{k+1}} \quad \text{TI (604)}$$

**2.723**

1. $$\int x^n \ln x \, dx = x^{n+1} \left[ \frac{\ln x}{n+1} - \frac{1}{(n+1)^2} \right] \quad \text{TI 375}$$

2. $$\int x^n \ln^2 x \, dx = x^{n+1} \left[ \frac{\ln^2 x}{n+1} - \frac{2 \ln x}{(n+1)^2} + \frac{2}{(n+1)^3} \right] \quad \text{TI 375}$$

3. $$\int x^n \ln^3 x \, dx = x^{n+1} \left[ \frac{\ln^3 x}{n+1} - \frac{3 \ln^2 x}{(n+1)^2} + \frac{6 \ln x}{(n+1)^3} - \frac{6}{(n+1)^4} \right]$$

**2.724**

1. $$\int \frac{x^n \, dx}{(\ln x)^m} = -\frac{x^{n+1}}{(m-1)(\ln x)^{m-1}} + \frac{n+1}{m-1} \int \frac{x^n \, dx}{(\ln x)^{m-1}}$$

For $m = 1$

2. $$\int \frac{x^n \, dx}{\ln x} = \operatorname{li}(x^{n+1})$$

**2.725**

1. $$\int (a+bx)^m \ln x \, dx = \frac{1}{(m+1)b} \left[ (a+bx)^{m+1} \ln x - \int \frac{(a+bx)^{m+1} \, dx}{x} \right] \quad \text{TI 374}$$

2. $$\int (a+bx)^m \ln x \, dx = \frac{1}{(m+1)b} \left[ (a+bx)^{m+1} - a^{m+1} \right] \ln x - \sum_{k=0}^{m} \frac{\binom{m}{k} a^{m-k} b^k x^{k+1}}{(k+1)^2}$$

For $m = -1$, see **2.727** 2.

**2.726**

1. $$\int (a+bx) \ln x \, dx = \left[ \frac{(a+bx)^2}{2b} - \frac{a^2}{2b} \right] \ln x - \left( ax + \frac{1}{4} b x^2 \right)$$

2. $$\int (a+bx)^2 \ln x \, dx = \frac{1}{3b} \left[ (a+bx)^3 - a^3 \right] \ln x - \left( a^2 x + \frac{abx^2}{2} + \frac{b^2 x^3}{9} \right)$$
