# Forms containing $\sqrt{a+bx+cx^2}$ and polynomials
**103** ... **2.284**

3. $$\int \frac{dx}{x^6 u} = \frac{1}{a^3}\left(-\frac{u^5}{5x^5} + \frac{2}{3}\frac{cu^3}{x^3} - \frac{c^2 u}{x}\right)$$ DW

4. $$\int \frac{dx}{x^6 u^{2n+1}} = \frac{1}{a^{n+3}}\left\{-\frac{u^5}{5x^5} + \frac{1}{3}\binom{n+2}{1}\frac{cu^3}{x^3} - \binom{n+2}{2}\frac{c^2 u}{x} + \sum_{k=3}^{n+2}\frac{(-1)^k}{2k-5}\binom{n+2}{k}c^k\left(\frac{x}{u}\right)^{2k-5}\right\}$$

**2.28 Forms containing $\sqrt{a+bx+cx^2}$ and first- and second-degree polynomials**

Notation: $R = a + bx + cx^2$

**See also 2.252**

**2.281**$^3$ $$\int \frac{dx}{(x+p)^n\sqrt{R}} = -\int \frac{t^{n-1}\,dt}{\sqrt{c + (b-2pc)t + (a-bp+cp^2)\,t^2}}$$

$$\left[t = \frac{1}{x+p} > 0\right]$$

**2.282**

1.$^3$ $$\int \frac{\sqrt{R}\,dx}{x+p} = c\int \frac{x\,dx}{\sqrt{R}} + (b-cp)\int \frac{dx}{\sqrt{R}} + (a-bp+cp^2)\int \frac{dx}{(x+p)\sqrt{R}}$$

$$[x+p>0]$$

2. $$\int \frac{dx}{(x+p)(x+q)\sqrt{R}} = \frac{1}{q-p}\int \frac{dx}{(x+p)\sqrt{R}} + \frac{1}{p-q}\int \frac{dx}{(x+q)\sqrt{R}}$$

3. $$\int \frac{\sqrt{R}\,dx}{(x+p)(x+q)} = \frac{1}{q-p}\int \frac{\sqrt{R}\,dx}{x+p} + \frac{1}{p-q}\int \frac{\sqrt{R}\,dx}{x+q}$$

4. $$\int \frac{(x+p)\sqrt{R}\,dx}{x+q} = \int \sqrt{R}\,dx + (p-q)\int \frac{\sqrt{R}\,dx}{x+q}$$

5. $$\int \frac{(rx+s)\,dx}{(x+p)(x+q)\sqrt{R}} = \frac{s-pr}{q-p}\int \frac{dx}{(x+p)\sqrt{R}} + \frac{s-qr}{p-q}\int \frac{dx}{(x+q)\sqrt{R}}$$

**2.283** $$\int \frac{(Ax+B)\,dx}{(p+R)^n\sqrt{R}} = \frac{A}{c}\int \frac{du}{(p+u^2)^n} + \frac{2Bc-Ab}{2c}\int \frac{(1-cv^2)^{n-1}\,dv}{\left[p+a-\dfrac{b^2}{4c}-cpv^2\right]^n},$$

where $u = \sqrt{R}$ and $v = \dfrac{b+2cx}{2c\sqrt{R}}$.

**2.284** $$\int \frac{Ax+B}{(p+R)\sqrt{R}}\,dx = \frac{A}{c}I_1 + \frac{2Bc-Ab}{\sqrt{c^2p\left[b^2-4(a+p)c\right]}}\,I_2,$$

where

$$\begin{aligned}I_1 = \frac{1}{\sqrt{p}}\arctan\sqrt{\frac{R}{p}} \qquad [p>0] \\ = \frac{1}{2\sqrt{-p}}\ln\frac{\sqrt{-p}-\sqrt{R}}{\sqrt{-p}+\sqrt{R}} \qquad [p<0]\end{aligned}$$
