# Inverse Trigonometric Functions
**244** ... **2.841**

2. $$\int \frac{x \arcsin x}{\sqrt{(1-x^2)^3}} \, dx = \frac{\arcsin x}{\sqrt{1-x^2}} + \frac{1}{2} \ln \frac{1-x}{1+x}$$

**2.84 Combinations of the arcsecant and arccosecant with powers of $x$**

**2.841**

1. $$\begin{aligned} \int x \operatorname{arcsec} \frac{x}{a} \, dx &= \int \arccos \frac{a}{x} \, dx = \frac{1}{2} \left\{ x^2 \arccos \frac{a}{x} - a \sqrt{x^2 - a^2} \right\} \quad \left[ 0 < \arccos \frac{a}{x} < \frac{\pi}{2} \right] \\ &= \frac{1}{2} \left\{ x^2 \arccos \frac{a}{x} + a \sqrt{x^2 - a^2} \right\} \quad \left[ \frac{\pi}{2} < \arccos \frac{a}{x} < \pi \right] \end{aligned}$$

DW

2. $$\begin{aligned} \int x^2 \operatorname{arcsec} \frac{x}{a} \, dx &= \int \arccos \frac{a}{x} \, dx = \frac{1}{3} \left\{ x^3 \arccos \frac{a}{x} - \frac{a}{2} x \sqrt{x^2 - a^2} - \frac{a^3}{2} \ln \left( x + \sqrt{x^2 - a^2} \right) \right\} \quad \left[ 0 < \arccos \frac{a}{x} < \frac{\pi}{2} \right] \\ &= \frac{1}{3} \left\{ x^3 \arccos \frac{a}{x} + \frac{a}{2} x \sqrt{x^2 - a^2} + \frac{a^3}{2} \ln \left( x + \sqrt{x^2 - z^2} \right) \right\} \quad \left[ \frac{\pi}{2} < \arccos \frac{a}{x} < \pi \right] \end{aligned}$$

DW

3. $$\begin{aligned} \int x \operatorname{arccosec} \frac{x}{a} \, dx &= \int \arcsin \frac{a}{x} \, dx = \frac{1}{2} \left\{ x^2 \arcsin \frac{a}{x} + a \sqrt{x^2 - a^2} \right\} \quad \left[ 0 < \arcsin \frac{a}{x} < \frac{\pi}{2} \right] \\ &= \frac{1}{2} \left\{ x^2 \arcsin \frac{a}{x} - a \sqrt{x^2 - a^2} \right\} \quad \left[ -\frac{\pi}{2} < \arcsin \frac{a}{x} < 0 \right] \end{aligned}$$

DW

**2.85 Combinations of the arctangent and arccotangent with algebraic functions**

**2.851** $$\int x^n \arctan \frac{x}{a} \, dx = \frac{x^{n+1}}{n+1} \arctan \frac{x}{a} - \frac{a}{n+1} \int \frac{x^{n+1} \, dx}{a^2 + x^2}$$

**2.852**

1. $$\int x^n \operatorname{arccot} \frac{x}{a} \, dx = \frac{x^{n+1}}{n+1} \operatorname{arccot} \frac{x}{a} + \frac{a}{n+1} \int \frac{x^{n+1} \, dx}{a^2 + x^2}$$

For $n = -1$

2. $$\int \frac{\arctan x}{x} \, dx \text{ cannot be expressed as a finite combination of elementary functions.}$$

3. $$\int \frac{\operatorname{arccot} x}{x} \, dx = \frac{\pi}{2} \ln x - \int \frac{\arctan x}{x} \, dx$$

**2.853**

1. $$\int x \arctan \frac{x}{a} \, dx = \frac{1}{2} \left( x^2 + a^2 \right) \arctan \frac{x}{a} - \frac{ax}{2}$$

2. $$\int x \operatorname{arccot} \frac{x}{a} \, dx = \frac{1}{2} \left( x^2 + a^2 \right) \operatorname{arccot} \frac{x}{a} + \frac{ax}{2}$$
