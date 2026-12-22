# Trigonometric Functions
**218** ... **2.638**

2. $$\int x^n \cos^3 x \, dx = \frac{n!}{4} \left\{ \sum_{k=0}^{[n/2]} \frac{(-1)^k x^{n-2k}}{(n-2k)!} \left( \frac{\sin 3x}{3^{2k+1}} + 3 \sin x \right) \right.$$
$$\left. + \sum_{k=0}^{[(n-1)/2]} (-1)^k \frac{x^{n-2k-1}}{(n-2k-1)!} \left( \frac{\cos 3x}{3^{2k+2}} + 3 \cos x \right) \right\}$$
GU(333)(3f)

3. $$\int x \sin^3 x \, dx = \frac{3}{4} \sin x - \frac{1}{36} \sin 3x - \frac{3}{4} x \cos x + \frac{x}{12} \cos 3x$$

4. $$\int x^2 \sin^3 x \, dx = - \left( \frac{3}{4} x^2 + \frac{3}{2} \right) \cos x + \left( \frac{x^2}{12} + \frac{1}{54} \right) \cos 3x + \frac{3}{2} x \sin x - \frac{x}{18} \sin 3x$$
MZ 241

5. $$\int x \cos^3 x \, dx = \frac{3}{4} \cos x + \frac{1}{36} \cos 3x + \frac{3}{4} x \sin x + \frac{x}{12} \sin 3x$$

6. $$\int x^2 \cos^3 x \, dx = \left( \frac{3}{4} x^2 - \frac{3}{2} \right) \sin x + \left( \frac{x^2}{12} - \frac{1}{54} \right) \sin 3x + \frac{3}{2} x \cos x + \frac{x}{18} \cos 3x$$
MZ 245, 246

**2.638**

1. $$\begin{aligned} \int \frac{\sin^q x}{x^p} \, dx = & - \frac{\sin^{q-1} x \left[ (p-2) \sin x + qx \cos x \right]}{(p-1)(p-2)x^{p-1}} \\ & - \frac{q^2}{(p-1)(p-2)} \int \frac{\sin^q x \, dx}{x^{p-2}} + \frac{q(q-1)}{(p-1)(p-2)} \int \frac{\sin^{q-2} x \, dx}{x^{p-2}} \end{aligned}$$
$[p \neq 1, \quad p \neq 2]$
TI (496)

2. $$\begin{aligned} \int \frac{\cos^q x}{x^p} \, dx = & - \frac{\cos^{q-1} x \left[ (p-2) \cos x - qx \sin x \right]}{(p-1)(p-2)x^{p-1}} \\ & - \frac{q^2}{(p-1)(p-2)} \int \frac{\cos^q x \, dx}{x^{p-2}} + \frac{q(q-1)}{(p-1)(p-2)} \int \frac{\cos^{q-2} x \, dx}{x^{p-2}} \end{aligned}$$
$[p \neq 1, \quad p \neq 2]$
TI (495)

3.$^6$ $$\begin{aligned} \int \frac{\sin x \, dx}{x^p} = & - \frac{\sin x}{(p-1)x^{p-1}} + \frac{1}{p-1} \int \frac{\cos x \, dx}{x^{p-1}} \\ = & - \frac{\sin x}{(p-1)x^{p-1}} - \frac{\cos x}{(p-1)(p-2)x^{p-2}} - \frac{1}{(p-1)(p-2)} \int \frac{\sin x \, dx}{x^{p-2}} \end{aligned}$$
$(p > 2)$
TI (492)

4.$^6$ $$\begin{aligned} \int \frac{\cos x \, dx}{x^p} = & - \frac{\cos x}{(p-1)x^{p-1}} - \frac{1}{p-1} \int \frac{\sin x \, dx}{x^{p-1}} \\ = & - \frac{\cos x}{(p-1)x^{p-1}} + \frac{\sin x}{(p-1)(p-2)x^{p-2}} - \frac{1}{(p-1)(p-2)} \int \frac{\cos x \, dx}{x^{p-2}} \end{aligned}$$
$(p > 2)$
TI (491)
