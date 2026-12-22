# The Weierstrass function $\wp(u)$
**875** ... **8.169**

**8.165** Series representation:

1. $$\wp(u) = \frac{1}{u^2} + \frac{g_2 u^2}{4\cdot 5} + \frac{g_3 u^4}{4\cdot 7} + \frac{g_2^2 u^6}{2^4\cdot 3\cdot 5^2} + \frac{3 g_2 g_3 u^8}{2^4\cdot 5\cdot 7\cdot 11} + \cdots$$ WH

**8.166** Functional relations

1. $$\wp(u) = \wp(-u), \quad \wp'(u) = -\wp'(-u)$$

2. $$\wp(u+v) = -\wp(u) - \wp(v) + \frac{1}{4}\left[\frac{\wp'(u) - \wp'(v)}{\wp(u) - \wp(v)}\right]^2$$ SI 163(32)

**8.167** $$\wp(u; g_2, g_3) = \mu^2 \wp\left(\mu u; \frac{g_2}{\mu^4}, \frac{g_3}{\mu^6}\right)$$ (the formula for homogeneity)

SI 149(13)

The special case: $\mu = i$.

1. $$\wp(u; g_2, g_3) = -\wp(iu; g_2, -g_3)$$

**8.168** An arbitrary elliptic function can be expressed in terms of the elliptic function $\wp(u)$ having the same periods as the original function and its derivative $\wp'(u)$. This expression is rational with respect to $\wp(u)$ and linear with respect to $\wp'(u)$.

**8.169** A connection with the Jacobian elliptic functions. For $\Delta > 0$ (see **8.164** 1).

1. $$\begin{aligned} \wp\left(\frac{u}{\sqrt{e_1 - e_2}}\right) &= e_1 + (e_1 - e_3)\frac{\operatorname{cn}^2(u; k)}{\operatorname{sn}^2(u; k)} \\ &= e_2 + (e_1 - e_3)\frac{\operatorname{dn}^2(u; k)}{\operatorname{sn}^2(u; k)} \\ &= e_3 + (e_1 - e_3)\frac{1}{\operatorname{sn}^2(u; k)} \end{aligned}$$

SI 145(5), ZH 120(197–199)a

2. $$\omega_1 = \frac{\boldsymbol{K}}{\sqrt{e_1 - e_3}}, \quad \omega_2 = \frac{i\boldsymbol{K}'}{\sqrt{e_1 - e_3}},$$ SI 154(29)

where

3. $$k = \sqrt{\frac{e_2 - e_3}{e_1 - e_3}}, \quad k' = \sqrt{\frac{e_1 - e_2}{e_1 - e_3}}$$ SI 145(7)

For $\Delta < 0$ (see **8.164** 2)

4. $$\wp\left(\frac{u}{\sqrt[4]{9\alpha^2 + \beta^2}}\right) = e_2 + \sqrt{9\alpha^2 + \beta^2}\frac{1 + \operatorname{cn}(2u; k)}{1 - \operatorname{cn}(2u; k)};$$ SI 147(12)

5. $$\omega' = \frac{\boldsymbol{K} - i\boldsymbol{K}'}{2\sqrt{9\alpha^2 + \beta^2}}, \quad \omega'' = \frac{\boldsymbol{K} + i\boldsymbol{K}'}{\sqrt[4]{9\alpha^2 + \beta^2}},$$ SI 153(28)

where

6.$^{11}$ $$k = \sqrt{\frac{1}{2} - \frac{3e_2}{4\sqrt{9\alpha^2 + \beta^2}}}; \quad k' = \sqrt{\frac{1}{2} + \frac{3e_2}{4\sqrt{9\alpha^2 + \beta^2}}}$$ SI 147

For $\Delta = 0$, all the roots $e_1$, $e_2$, and $e_3$ are real, and if $g_2 g_3 \neq 0$, two of them are equal to each other. If $e_1 = e_2 \neq e_3$, then
