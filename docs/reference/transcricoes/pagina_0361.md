# Power and Algebraic Functions
**312** ... **3.173**

18. $$\int_u^\infty \sqrt{\frac{x^2-a^2}{(x^2-b^2)^3}}\, dx = \frac{a}{b^2}\,[F(\nu,t)-E(\nu,t)] + \frac{1}{u}\sqrt{\frac{u^2-a^2}{u^2-b^2}}$$
$[u \ge a > b > 0]$ BY (215.03)

**3.173**
1. $$\int_u^1 \frac{dx}{x^2}\sqrt{\frac{x^2+1}{1-x^2}} = \sqrt{2}\left[F\left(\arccos u,\, \frac{\sqrt{2}}{2}\right) - E\left(\arccos u,\, \frac{\sqrt{2}}{2}\right)\right] + \frac{\sqrt{1-u^4}}{u}$$
$[u < 1]$ BY (259.77)
2. $$\int_1^u \frac{dx}{x^2}\sqrt{\frac{x^2+1}{x^2-1}} = \sqrt{2}\, E\left(\arccos \frac{1}{u},\, \frac{\sqrt{2}}{2}\right)$$
$[u > 1]$ BY (260.76)

**3.174** Notation: In **3.174** and **3.175**, we take: $\alpha = \arccos \frac{1+(1-\sqrt{3})\,u}{1+(1+\sqrt{3})\,u},$
$$\beta = \arccos \frac{1-(1+\sqrt{3})\,u}{1+(\sqrt{3}-1)\,u}, \qquad p = \frac{\sqrt{2+\sqrt{3}}}{2}, \qquad q = \frac{\sqrt{2-\sqrt{3}}}{2}.$$

1. $$\int_0^u \frac{dx}{\left[1+(1+\sqrt{3})\,x\right]^2}\sqrt{\frac{1-x+x^2}{x(1+x)}} = \frac{1}{\sqrt[4]{3}}\, E(\alpha,p)$$
$[u > 0]$ BY (260.51)
2. $$\int_0^u \frac{dx}{\left[1+(\sqrt{3}-1)\,x\right]^2}\sqrt{\frac{1+x+x^2}{x(1-x)}} = \frac{1}{\sqrt[4]{3}}\, E(\beta,q)$$
$[1 \ge u > 0]$ BY (259.51)
3. $$\begin{aligned}
\int_0^u \frac{dx}{1-x+x^2}\sqrt{\frac{x(1+x)}{1-x+x^2}} &= \frac{1}{\sqrt[4]{27}}\, E(\alpha,p) + -\frac{2-\sqrt{3}}{\sqrt[4]{27}}\, F(\alpha,p) - \frac{2\,(2+\sqrt{3})}{\sqrt{3}}\, \frac{1+(1-\sqrt{3})\,u}{1+(1+\sqrt{3})\,u} \\
&\quad \times \sqrt{\frac{u(1+u)}{1-u+u^2}}
\end{aligned}$$
$[u > 0]$ BY (260.54)
4. $$\begin{aligned}
\int_0^u \frac{dx}{1+x+x^2}\sqrt{\frac{x(1-x)}{1+x+x^2}} &= \frac{4}{\sqrt[4]{27}}\, E(\beta,q) - \frac{2+\sqrt{3}}{\sqrt[4]{27}}\, F(\beta,q) - \frac{2\,(2-\sqrt{3})}{\sqrt{3}}\, \frac{1-(1+\sqrt{3})\,u}{1+(\sqrt{3}-1)\,u} \\
&\quad \times \sqrt{\frac{u(1-u)}{1+u+u^2}}
\end{aligned}$$
$[1 \ge u > 0]$ BY (259.55)

**3.175**
1. $$\int_0^u \frac{dx}{1+x}\sqrt{\frac{x}{1+x^3}} = \frac{1}{\sqrt[4]{27}}\,[F(\alpha,p)-2\,E(\alpha,p)] + \frac{2}{\sqrt{3}}\, \frac{\sqrt{u}\,(1-u+u^2)}{\sqrt{1+u}\,\left[1+(1+\sqrt{3})\,u\right]}$$
$[u > 0]$ BY (260.55)
2. $$\int_0^u \frac{dx}{1-x}\sqrt{\frac{x}{1-x^3}} = \frac{1}{\sqrt[4]{27}}\,[F(\beta,q)-2\,E(\beta,q)] + \frac{2}{\sqrt{3}}\, \frac{\sqrt{u}\,(1+u+u^2)}{\sqrt{1-u}\,\left[1+(\sqrt{3}-1)\,u\right]}$$
$[0 < u < 1]$ BY (259.52)
