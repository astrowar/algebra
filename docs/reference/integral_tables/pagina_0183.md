# Hyperbolic Functions
**134** ... **2.463**

13. $$\begin{aligned} \int \frac{\coth x \, dx}{\sqrt{a + b \sinh x}} &= 2\sqrt{a} \operatorname{arccoth} \sqrt{1 + \frac{b}{a} \sinh x} \\ &= 2\sqrt{a} \operatorname{arctanh} \sqrt{1 + \frac{b}{a} \sinh x} \\ &= 2\sqrt{-a} \operatorname{arctanh} \sqrt{-\left(1 + \frac{b}{a} \sinh x\right)} \end{aligned} \qquad \begin{aligned} [b \sinh x > 0, \quad a > 0] \\ [b \sinh x < 0, \quad a > 0] \\ a < 0 \end{aligned}$$

14. $$\begin{aligned} \int \frac{\tanh x \, dx}{\sqrt{a + b \cosh x}} &= 2\sqrt{a} \operatorname{arccoth} \sqrt{1 + \frac{b}{a} \cosh x} \\ &= 2\sqrt{a} \operatorname{arctanh} \sqrt{1 + \frac{b}{a} \cosh x} \\ &= 2\sqrt{-a} \operatorname{arctanh} \sqrt{-\left(1 + \frac{b}{a} \cosh x\right)} \end{aligned} \qquad \begin{aligned} [b \cosh x > 0, \quad a > 0] \\ [b \cosh x < 0, \quad a > 0] \\ [a < 0] \end{aligned}$$

MZ 220, 221

**2.463**

1. $$\begin{aligned} \int \frac{\sinh x \sqrt{a + b \cosh x}}{p + q \cosh x} \, dx &= 2\sqrt{\frac{aq - bp}{q}} \operatorname{arccoth} \sqrt{\frac{q (a + b \cosh x)}{aq - bp}} \\ &= 2\sqrt{\frac{aq - bp}{q}} \operatorname{arctanh} \sqrt{\frac{q (a + b \cosh x)}{aq - bp}} \\ &= 2\sqrt{\frac{bp - aq}{q}} \operatorname{arctanh} \sqrt{\frac{q (a + b \cosh x)}{bp - aq}} \end{aligned} \qquad \begin{aligned} \left[b \cosh x > 0, \quad \frac{aq - bp}{q} > 0\right] \\ \left[b \cosh x < 0, \quad \frac{aq - bp}{q} > 0\right] \\ \left[\frac{aq - bp}{q} < 0\right] \end{aligned}$$

MZ 220

2. $$\begin{aligned} \int \frac{\cosh x \sqrt{a + b \sinh x}}{p + q \sinh x} \, dx &= 2\sqrt{\frac{aq - bp}{q}} \operatorname{arccoth} \sqrt{\frac{q (a + b \sinh x)}{aq - bp}} \\ &= 2\sqrt{\frac{aq - bp}{q}} \operatorname{arctanh} \sqrt{\frac{q (a + b \sinh x)}{aq - bp}} \\ &= 2\sqrt{\frac{bp - aq}{q}} \operatorname{arctanh} \sqrt{\frac{q (a + b \sinh x)}{bp - aq}} \end{aligned} \qquad \begin{aligned} \left[b \sinh x > 0, \quad \frac{aq - bp}{q} > 0\right] \\ \left[b \sinh x < 0, \quad \frac{aq - bp}{q} > 0\right] \\ \left[\frac{aq - bp}{q} < 0\right] \end{aligned}$$

MZ 221

**2.464**

1. $$\int \frac{dx}{\sqrt{k^2 + k'^2 \cosh^2 x}} = \int \frac{dx}{\sqrt{1 + k'^2 \sinh^2 x}} = F(\arcsin(\tanh x), k)$$
$$[x > 0]$$
BY (295.00)(295.10)

2. $$\int \frac{dx}{\sqrt{\cosh^2 x - k^2}} = \int \frac{dx}{\sqrt{\sinh^2 x + k'^2}} = F\left(\arcsin\left(\frac{1}{\cosh x}\right), k\right)$$
$$[x > 0]$$
BY (295.40)(295.30)
