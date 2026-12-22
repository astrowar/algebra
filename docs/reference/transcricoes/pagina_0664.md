# Multiple integrals
**615** ... **4.638**

2.$^{8}$ $$\iint \cdots \int_{\substack{x_1 \geqslant 0, x_2 \geqslant 0, \ldots, x_n \geqslant 0 \\ x_1^{\alpha_1} + x_2^{\alpha_2} + \cdots + x_n^{\alpha_n} \leqslant 1}} \frac{x_1^{p_1-1} x_2^{p_2-1} \ldots x_n^{p_n-1}}{(x_1^{\alpha_1} + x_2^{\alpha_2} + \cdots + x_n^{\alpha_n})^\mu} \, dx_1 \, dx_2 \, \ldots \, dx_n$$
$$= \frac{1}{\alpha_1 \alpha_2 \ldots \alpha_n \left( \frac{p_1}{\alpha_1} + \frac{p_2}{\alpha_2} + \cdots + \frac{p_n}{\alpha_n} - \mu \right)} \frac{\Gamma\left(\frac{p_1}{\alpha_1}\right) \Gamma\left(\frac{p_2}{\alpha_2}\right) \ldots \Gamma\left(\frac{p_n}{\alpha_n}\right)}{\Gamma\left(\frac{p_1}{\alpha_1} + \frac{p_2}{\alpha_2} + \cdots + \frac{p_n}{\alpha_n}\right)}$$
$$\left[ \mu < \frac{p_1}{\alpha_1} + \frac{p_2}{\alpha_2} + \cdots + \frac{p_n}{\alpha_n} \right]$$
FI III 480

3.$^{8}$ $$\iint \cdots \int_{\substack{x_1 \geqslant 0, x_2 \geqslant 0, \ldots, x_n \geqslant 0 \\ x_1^{\alpha_1} + x_2^{\alpha_2} + \cdots + x_n^{\alpha_n} \leqslant 1}} x_1^{p_1-1} x_2^{p_2-1} \ldots x_n^{p_n-1} \sqrt{\frac{1 - x_1^{\alpha_1} - x_2^{\alpha_2} - \cdots - x_n^{\alpha_n}}{1 + x_1^{\alpha_1} + x_2^{\alpha_2} + \cdots + x_n^{\alpha_n}}} \, dx_1 \, dx_2 \, \ldots \, dx_n$$
$$= \frac{\sqrt{\pi}}{2} \frac{\Gamma\left(\frac{p_1}{\alpha_1}\right) \Gamma\left(\frac{p_1}{\alpha_2}\right) \ldots \Gamma\left(\frac{p_n}{\alpha_n}\right)}{\alpha_1 \alpha_2 \ldots \alpha_n} \frac{1}{\Gamma(m)} \left\{ \frac{\Gamma\left(\frac{m}{2}\right)}{\Gamma\left(\frac{m+1}{2}\right)} - \frac{\Gamma\left(\frac{m+1}{2}\right)}{\Gamma\left(\frac{m+2}{2}\right)} \right\},$$
where $m = \frac{p_1}{\alpha_1} + \frac{p_2}{\alpha_2} + \cdots + \frac{p_n}{\alpha_n}$.
FI III 480

**4.637**$^{8}$ $$\iint \cdots \int_{\substack{x_1 \geqslant 0, \quad x_2 \geqslant 0, \ldots, x_n \geqslant 0 \\ x_1 + x_2 + \cdots + x_n \leqslant 1}} f(x_1 + x_2 + \cdots + x_n) \frac{x_1^{p_1-1} x_2^{p_2-1} \ldots x_n^{p_n-1} \, dx_1 \, dx_2 \, \ldots \, dx_n}{(q_1 x_1 + q_2 x_2 + \cdots + q_n x_n + r)^{p_1+p_2+\cdots+p_n}}$$
$$= \frac{\Gamma(p_1) \Gamma(p_2) \ldots \Gamma(p_n)}{\Gamma(p_1 p_2 + \cdots p_n)} \int_0^1 f(x) \frac{x^{p_1 p_2 + \cdots p_n - 1}}{(q_1 x + r)^{p_1} (q_2 x + r)^{p_2} \ldots (q_n x + r)^{p_n}} \, dx,$$
$$[q_1 \geqslant 0, \quad q_2 \geqslant 0, \ldots, q_n \geqslant 0; \quad r > 0]$$
where $f(x)$ is continuous on the interval $(0, 1)$.

**4.638**

1. $$\int_0^\infty \int_0^\infty \ldots \int_0^\infty \frac{x_1^{p_1-1} x_2^{p_2-1} \ldots x_n^{p_n-1} e^{-(q_1 x_1 + q_2 x_2 + \cdots + q_n x_n)}}{(r_0 + r_1 x_1 + r_2 x_2 + \cdots + r_n x_n)^s} \, dx_1 \, dx_2 \, \ldots \, dx_n$$
$$= \frac{\Gamma(p_1) \Gamma(p_2) \ldots \Gamma(p_n)}{\Gamma(s)} \int_0^\infty \frac{e^{r_0 x} x^{s-1} \, dx}{(q_1 r_1 x)^{p_1} (q_2 r_2 x)^{p_2} \ldots (q_n r_n x)^{p_n}}$$
where $p_i$, $q_i$, $r_i$, and $s$ are positive. This result is also valid for $r_0 = 0$, provided $p_1 + p_2 + \cdots + p_n > s$.

2. $$\int_0^\infty \int_0^\infty \ldots \int_0^\infty \frac{x_1^{p_1-1} x_2^{p_2-1} \ldots x_n^{p_n-1}}{(r_0 + r_1 x_1 + r_2 x_2 + \cdots + r_n x_n)^s} \, dx_1 \, dx_2 \, \ldots \, dx_n$$
$$= \frac{\Gamma(p_1) \Gamma(p_2) \ldots \Gamma(p_n) \Gamma(s p_1 p_2 - \cdots - p_n)}{r_1^{p_1} r_2^{p_2} \ldots r_n^{p_n} r_0^{s-p_1-p_2-\cdots-p_n} \Gamma(s)}$$
$$[p_i > 0, \quad r_i > 0, \quad s > 0]$$

3.$^{8}$ $$\int_0^\infty \int_0^\infty \ldots \int_0^\infty \frac{x_1^{p_1-1} x_2^{p_2-1} \ldots x_n^{p_n-1}}{[1 + (r_1 x_1)^{q_1} + (r_2 x_2)^{q_2} + \cdots + (r_n x_n)^{q_n}]^s} \, dx_1 \, dx_2 \, \ldots \, dx_n$$
$$= \frac{\Gamma\left(\frac{p_1}{q_1}\right) \Gamma\left(\frac{p_2}{q_2}\right) \ldots \Gamma\left(\frac{p_n}{q_n}\right) \Gamma\left(s - \frac{p_1}{q_1} - \frac{p_2}{q_2} - \cdots - \frac{p_n}{q_n}\right)}{q_1 q_2 \ldots q_n r_1^{p_1 q_1} r_2^{p_2 q_2} \ldots r_n^{p_n q_n} \Gamma(s)}$$
$$[p_i > 0, \quad q_i > 0, \quad r_i > 0, \quad s > 0]$$
