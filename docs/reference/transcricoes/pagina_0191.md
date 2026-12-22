# Hyperbolic Functions
**142** ... **2.475**

5. $$\int x \cosh^2 x \, dx = \frac{x}{4} \sinh 2x - \frac{1}{8} \cosh 2x + \frac{x^2}{4}$$

6. $$\int x^2 \cosh^2 x \, dx = \frac{1}{4} \left( x^2 + \frac{1}{2} \right) \sinh 2x - \frac{x}{4} \cosh 2x + \frac{x^3}{6}$$ MZ 261

7. $$\begin{aligned} \int x^n \sinh^3 x \, dx \\ = \frac{n!}{4} \sum_{k=0}^{[n/2]} \left\{ \frac{x^{n-2k}}{(n-2k)!} \left( \frac{\cosh 3x}{3^{2k+1}} - 3 \cosh x \right) - \frac{x^{n-2k-1}}{(n-2k-1)!} \left( \frac{\sinh 3x}{3^{2k+2}} - 3 \sinh x \right) \right\} \end{aligned}$$
GU (353)(2f)

8. $$\begin{aligned} \int x^n \cosh^3 x \, dx \\ = \frac{n!}{4} \sum_{k=0}^{[n/2]} \left\{ \frac{x^{n-2k}}{(n-2k)!} \left( \frac{\sinh 3x}{3^{2k+1}} + 3 \sinh x \right) - \frac{x^{n-2k-1}}{(n-2k-1)!} \left( \frac{\cosh 3x}{3^{2k+2}} + 3 \cosh x \right) \right\} \end{aligned}$$
GU (353)(3f)

9. $$\int x \sinh^3 x \, dx = \frac{3}{4} \sinh x - \frac{1}{36} \sinh 3x - \frac{3}{4} x \cosh x - \frac{x}{12} \cosh 3x$$

10. $$\int x^2 \sinh^3 x \, dx = -\left( \frac{3x^2}{4} + \frac{3}{2} \right) \cosh x + \left( \frac{x^2}{12} + \frac{1}{54} \right) \cosh 3x + \frac{3x}{2} \sinh x - \frac{x}{18} \sinh 3x.$$ MZ 257

11. $$\int x \cosh^3 x \, dx = -\frac{3}{4} \cosh x - \frac{1}{36} \cosh 3x + \frac{3}{4} x \sinh x + \frac{x}{12} \sinh 3x$$

12. $$\int x^2 \cosh^3 x \, dx = \left( \frac{3}{4} x^2 + \frac{3}{2} \right) \sinh x + \left( \frac{x^2}{12} + \frac{1}{54} \right) \sinh 3x - \frac{3}{2} x \cosh x - \frac{x}{18} \cosh 3x$$ MZ 262

**2.475**

1. $$\begin{aligned} \int \frac{\sinh^q x}{x^p} \, dx = & -\frac{(p-2) \sinh^q x + qx \sinh^{q-1} x \cosh x}{(p-1)(p-2) x^{p-1}} \\ & + \frac{q(q-1)}{(p-1)(p-2)} \int \frac{\sinh^{q-2} x}{x^{p-2}} \, dx + \frac{q^2}{(p-1)(p-2)} \int \frac{\sinh^q x}{x^{p-2}} \, dx \quad [p > 2] \end{aligned}$$
GU (353)(6a)

2. $$\begin{aligned} \int \frac{\cosh^q x}{x^p} \, dx = & -\frac{(p-2) \cosh^q x + qx \cosh^{q-1} x \sinh x}{(p-1)(p-2) x^{p-1}} \\ & - \frac{q(q-1)}{(p-1)(p-2)} \int \frac{\cosh^{q-2} x}{x^{p-2}} \, dx + \frac{q^2}{(p-1)(p-2)} \int \frac{\cosh^q x}{x^{p-2}} \, dx \quad [p > 2] \end{aligned}$$
GU (353)(7a)

3. $$\int \frac{\sinh x}{x^{2n}} \, dx = -\frac{1}{x(2n-1)!} \left\{ \sum_{k=0}^{n-2} \frac{(2k+1)!}{x^{2k+1}} \cosh x + \sum_{k=0}^{n-1} \frac{(2k)!}{x^{2k}} \sinh x \right\} + \frac{1}{(2n-1)!} \operatorname{chi}(x)$$
GU (353)(6b)

4. $$\int \frac{\sinh x}{x^{2n+1}} \, dx = -\frac{1}{x(2n)!} \left\{ \sum_{k=0}^{n-1} \frac{(2k)!}{x^{2k}} \cosh x + \sum_{k=0}^{n-1} \frac{(2k+1)!}{x^{2k+1}} \sinh x \right\} + \frac{1}{(2n)!} \operatorname{shi}(x)$$
GU (353)(6b)
