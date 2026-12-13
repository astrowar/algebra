# Hyperbolic functions and powers
**139** ... **2.471**

55. $$\int \frac{dx}{(\cosh x + 1)^2 \sqrt{b \cosh x - a}} = \frac{1}{3\sqrt{(a+b)^3}} \left[ (a+b) F(\alpha, r) \right.$$
$$\left. - (a+3b) E(\alpha, r) \right] + \frac{\sqrt{b \cosh x - a}}{3(a+b)\sinh x} \left( 2\frac{a+3b}{a+b} - \tanh^2 \frac{x}{2} \right)$$
BY (297.80)

**Notation:** In **2.464 56**–**2.464 60**, we set
$$\alpha = \arccos \frac{\sqrt[4]{b^2 - a^2}}{\sqrt{a \sinh x + b \cosh x}},$$
$$r = \frac{1}{\sqrt{2}} \quad \left[ 0 < a < b, \quad -\operatorname{arcsinh} \frac{a}{\sqrt{b^2 - a^2}} < x \right]$$

56. $$\int \frac{dx}{\sqrt{a \sinh x + b \cosh x}} = \sqrt[4]{\frac{4}{b^2 - a^2}}\, F(\alpha, r)$$
BY (299.00)

57. $$\int \sqrt{a \sinh x + b \cosh x}\, dx = \sqrt[4]{4(b^2 - a^2)}\, [F(\alpha, r) - 2 E(\alpha, r)] + \frac{2(a \cosh x + b \sinh x)}{\sqrt{a \sinh x + b \cosh x}}$$
BY (299.02)

58. $$\int \frac{dx}{\sqrt{(a \sinh x + b \cosh x)^3}} = \sqrt[4]{\frac{4}{(b^2 - a^2)^3}}\, [2 E(\alpha, r) - F(\alpha, r)]$$
BY (299.03)

59. $$\int \frac{dx}{\sqrt{(a \sinh x + b \cosh x)^5}} = \frac{1}{3}\sqrt[4]{\frac{4}{(b^2 - a^2)^5}}\, F(\alpha, r) + \frac{2}{3(b^2 - a^2)} \cdot \frac{a \cosh x + b \sinh x}{\sqrt{(a \sinh x + b \cosh x)^3}}$$
BY (299.03)

60. $$\int \frac{(\sqrt{b^2 - a^2} + a \sinh x + b \cosh x)\, dx}{\sqrt{(a \sinh x + b \cosh x)^3}} = 2\sqrt[4]{\frac{4}{b^2 - a^2}}\, E(\alpha, r)$$
BY (299.01)

**2.47 Combinations of hyperbolic functions and powers**

**2.471**

1. $$\int x^r \sinh^p x \cosh^q x \, dx$$
$$= \frac{1}{(p+q)^2} \left[ (p+q) x^r \sinh^{p-1} x \cosh^{q-1} x \right.$$
$$\left. - r x^{r-1} \sinh^p x \cosh^q x + r(r+1) \int x^{r-2} \sinh^p x \cosh^q x \, dx \right.$$
$$\left. + r p \int x^{r-1} \sinh^{p-1} x \cosh^{q-1} x \, dx + (q-1)(p+q) \int x^r \sinh^p x \cosh^{q-2} x \, dx \right]$$
$$= \frac{1}{(p+q)^2} \left[ (p+q) x^r \sinh^{p-1} x \cosh^{q+1} x \right.$$
$$\left. - r x^{r-1} \sinh^p x \cosh^q x + r(r-1) \int x^{r-2} \sinh^p x \cosh^q x \, dx \right.$$
$$\left. - r q \int x^{r-1} \sinh^{p-1} x \cosh^{q-1} x \, dx - (p-1)(p+q) \int x^r \sinh^{p-2} x \cosh^q x \, dx \right]$$
GU (353)(1)
