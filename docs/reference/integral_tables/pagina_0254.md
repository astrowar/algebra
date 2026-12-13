# Elliptic and pseudo-elliptic integrals
**205** ... **2.611**

2. $$\int \frac{dx}{\sqrt{\left(1 + p^2 \sin^2 x\right)^3}} = \frac{1}{\sqrt{1 + p^2}}\, E\left(\alpha, \frac{p}{\sqrt{1 + p^2}}\right)$$

**2.599** Integrals of the form $\int R\left(\sin x, \cos x, \sqrt{a^2 \sin^2 x - 1}\right)\, dx$ $\quad\left[a^2 > 1\right]$

**Notation:** $\alpha = \arcsin\left(\frac{a \cos x}{\sqrt{a^2 - 1}}\right)$.

**Basic formulas:**

1. $$\int \frac{dx}{\sqrt{a^2 \sin^2 x - 1}} = -\frac{1}{a}\, F\left(\alpha, \frac{\sqrt{a^2 - 1}}{a}\right) \quad \left[a^2 > 1\right]$$ BY (285.00)a

2. $$\begin{aligned} \int \sqrt{a^2 \sin^2 x - 1}\; dx &= \frac{1}{a}\, F\left(\alpha, \frac{\sqrt{a^2 - 1}}{a}\right) - a\, E\left(\alpha, \frac{\sqrt{a^2 - 1}}{a}\right) \\ &\quad \left[a^2 > 1\right] \end{aligned}$$ BY (285.06)a

3. $$\begin{aligned} \int \frac{dx}{\left(1 - r^2 \sin^2 x\right) \sqrt{a^2 \sin^2 x - 1}} &= \frac{1}{a\left(r^2 - 1\right)}\, \Pi\left(\alpha, \frac{r^2\left(a^2 - 1\right)}{a^2\left(r^2 - 1\right)}, \frac{\sqrt{a^2 - 1}}{a}\right) \\ &\quad \left[a^2 > 1, \quad r^2 > 1\right] \end{aligned}$$ BY (285.02)a

4. $$\int \frac{\sin x\; dx}{\sqrt{a^2 \sin^2 x - 1}} = -\frac{\alpha}{a} \quad \left[a^2 > 1\right]$$

5. $$\int \frac{\cos x\; dx}{\sqrt{a^2 \sin^2 x - 1}} = \frac{1}{a}\, \ln\left(a \sin x + \sqrt{a^2 \sin^2 x - 1}\right) \quad \left[a^2 > 1\right]$$

6. $$\int \frac{dx}{\sin x \sqrt{a^2 \sin^2 x - 1}} = -\arctan \frac{\cos x}{\sqrt{a^2 \sin^2 x - 1}} \quad \left[a^2 > 1\right]$$

7. $$\begin{aligned} \int \frac{dx}{\cos x \sqrt{a^2 \sin^2 x - 1}} &= \frac{1}{2\sqrt{a^2 - 2}}\, \ln \frac{\sqrt{a^2 - 1}\, \sin x + \sqrt{a^2 \sin^2 x - 1}}{\sqrt{a^2 - 1}\, \sin x - \sqrt{a^2 \sin^2 x - 1}} \\ &\quad \left[a^2 > 1\right] \end{aligned}$$

8. $$\begin{aligned} \int \frac{\tan x\; dx}{\sqrt{a^2 \sin^2 x - 1}} &= \frac{1}{2\sqrt{a^2 - 1}}\, \ln \frac{\sqrt{a^2 - 1} + \sqrt{a^2 \sin^2 x - 1}}{\sqrt{a^2 - 1} - \sqrt{a^2 \sin^2 x - 1}} \\ &\quad \left[a^2 > 1\right] \end{aligned}$$

9. $$\int \frac{\cot x\; dx}{\sqrt{a^2 \sin^2 x - 1}} = -\arcsin\left(\frac{1}{a \sin x}\right) \quad \left[a^2 > 1\right]$$

**2.611** To calculate integrals of the type $\int R\left(\sin x, \cos x, \sqrt{a^2 \sin^2 x - 1}\right)\, dx$ for $a^2 > 1$, we may use formulas **2.583** and **2.584**. In doing so, we should follow the procedure outlined below:

(1) In the right members of these formulas, the following functions should be replaced with integrals equal to them:
