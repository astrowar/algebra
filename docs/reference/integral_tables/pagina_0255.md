# Trigonometric Functions
**206** ... **2.611**

$$F(x,k) \quad \text{should be replaced with} \quad \int \frac{dx}{\Delta}$$

$$E(x,k) \quad \text{should be replaced with} \quad \int \Delta \, dx$$

$$-\frac{1}{k} \ln(k \cos x + \Delta) \quad \text{should be replaced with} \quad \int \frac{\sin x \, dx}{\Delta}$$

$$\frac{1}{k} \arcsin(k \sin x) \quad \text{should be replaced with} \quad \int \frac{\cos x \, dx}{\Delta}$$

$$\frac{1}{2} \ln \frac{\Delta - \cos x}{\Delta + \cos x} \quad \text{should be replaced with} \quad \int \frac{dx}{\Delta \sin x}$$

$$\frac{1}{2k'} \ln \frac{\Delta + k' \sin x}{\Delta - k' \sin x} \quad \text{should be replaced with} \quad \int \frac{dx}{\Delta \cos x}$$

$$\frac{1}{2k'} \ln \frac{\Delta + k'}{\Delta - k'} \quad \text{should be replaced with} \quad \int \frac{\tan x}{\Delta} \, dx$$

$$\frac{1}{2} \ln \frac{1 - \Delta}{1 + \Delta} \quad \text{should be replaced with} \quad \int \frac{\cot x}{\Delta} \, dx$$

(2) Then, on both sides of the equations, we should replace $\Delta$ with $i\sqrt{a^2 \sin^2 x - 1}$, $k$ with $a$ and $k'^2$ with $1 - a^2$.

(3) Both sides of the resulting equations should be multiplied by $i$, as a result of which only real functions $(a^2 > 1)$ should appear on both sides of the equations.

(4) The integrals on the right sides of the equations should be replaced with their values found from formulas **2.599**.

Examples:

1. We rewrite equation **2.584** 4 in the form

$$\int \frac{\sin^2 x}{i\sqrt{a^2 \sin^2 x - 1}} \, dx = \frac{1}{a^2} \int \frac{dx}{i\sqrt{a^2 \sin^2 x - 1}} - \frac{1}{a^2} \int i\sqrt{a^2 \sin^2 x - 1} \, dx,$$

from which we get

$$\int \frac{\sin^2 x \, dx}{\sqrt{a^2 \sin^2 x - 1}} = \frac{1}{a^2} \left\{ \int \frac{dx}{\sqrt{a^2 \sin^2 x - 1}} + \int \sqrt{a^2 \sin^2 x - 1} \, dx \right\} = -\frac{1}{a} E\left(\alpha, \frac{\sqrt{a^2 - 1}}{a}\right)$$

$$[a^2 > 1]$$

2. We rewrite equation **2.584** 58 as follows:

$$\begin{aligned} \int \frac{dx}{i^5 \sqrt{(a^2 \sin^2 x - 1)^5}} = & -\frac{2a^4 (a^2 - 2) \sin^2 x - (3a^2 - 5) a^2}{3 (1 - a^2)^2 i^3 \sqrt{(a^2 \sin^2 x - 1)^3}} \sin x \cos x \\ & - \frac{1}{3(1 - a^2)} \int \frac{dx}{i\sqrt{a^2 \sin^2 x - 1}} - \frac{2a^2 - 4}{3(1 - a^2)^2} \int i\sqrt{a^2 \sin^2 x - 1} \, dx \end{aligned}$$
