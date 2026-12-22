# Power and Algebraic Functions
**322** ... **3.238**

**3.238**

1. $$\int_{-\infty}^{\infty} \frac{|x|^{\nu-1}}{x-u}\, dx = -\pi \cot \frac{\nu\pi}{2} |u|^{\nu-1} \operatorname{sign} u$$
$[0 < \operatorname{Re} \nu < 1 \quad u \text{ real}, \quad u \neq 0]$
ET II 249(29)

2. $$\int_{-\infty}^{\infty} \frac{|x|^{\nu-1}}{x-u} \operatorname{sign} x\, dx = \pi \tan \frac{\nu\pi}{2} |u|^{\nu-1}$$
$[0 < \operatorname{Re} \nu < 1 \quad u \text{ real}, \quad u \neq 0]$
ET II 249(30)

3. $$\int_{a}^{b} \frac{(b-x)^{\mu-1}(x-a)^{\nu-1}}{|x-u|^{\mu+\nu}}\, dx = \frac{(b-a)^{\mu+\nu-1}}{|a-u|^{\mu}|b-u|^{\nu}} \frac{\Gamma(\mu)\,\Gamma(\nu)}{\Gamma(\mu+\nu)}$$
$[\operatorname{Re} \mu > 0, \quad \operatorname{Re} \nu > 0, \quad 0 < u < a < b \text{ and } 0 < a < b < u]$ MO 7

**3.24–3.27 Powers of $x$, of binomials of the form $\alpha + \beta x^{p}$ and of polynomials in $x$**

**3.241**

1. $$\int_{0}^{1} \frac{x^{\mu-1}\, dx}{1+x^{p}} = \frac{1}{p} \beta\left(\frac{\mu}{p}\right)$$
$[\operatorname{Re} \mu > 0, \quad p > 0]$ WH, BI (2)(13)

2. $$\int_{0}^{\infty} \frac{x^{\mu-1}\, dx}{1+x^{\nu}} = \frac{\pi}{\nu} \operatorname{cosec} \frac{\mu\pi}{\nu} = \frac{1}{\nu} \mathrm{B}\left(\frac{\mu}{\nu}, \frac{\nu-\mu}{\nu}\right)$$
$[\operatorname{Re} \nu > \operatorname{Re} \mu > 0]$
ET I 309(15)a, BI (17)(10)

3.$^{11}$ $$\operatorname{PV} \int_{0}^{\infty} \frac{x^{p-1}\, dx}{1-x^{q}} = \frac{\pi}{q} \cot \frac{p\pi}{q}$$
$[p < q]$ BI (17)(11)

4.$^{11}$ $$\int_{0}^{\infty} \frac{x^{\mu-1}\, dx}{(p+qx^{\nu})^{n+1}} = \frac{1}{\nu p^{n+1}} \left(\frac{p}{q}\right)^{\mu/\nu} \frac{\Gamma\left(\frac{\mu}{\nu}\right) \Gamma\left(1+n-\frac{\mu}{\nu}\right)}{\Gamma(1+n)}$$
$\left[0 < \frac{\mu}{\nu} < n+1, \quad p \neq 0, \quad q \neq 0\right]$
BI (17)(22)a

5. $$\int_{0}^{\infty} \frac{x^{p-1}\, dx}{(1+x^{q})^{2}} = \frac{(p-q)\pi}{q^{2}} \operatorname{cosec} \frac{(p-q)\pi}{q}$$
$[p < 2q]$ BI (17)(18)

6.$^{10}$ $$G(x) = \int_{a}^{b} \operatorname{sign}\left[\frac{x}{c} - \left(\frac{b-u}{b-a}\right)^{p}\right] du = (b-a) F\left[\left(\frac{x}{c}\right)^{1/p}\right]$$
where
$$F(x) = \int_{0}^{1} \operatorname{sign}(x-t)\, dt = \begin{cases} -1 & x \le 0 \\ 2x-1 & 0 < x < 1 \\ 1 & x \ge 1 \end{cases}$$

**3.242**

1. $$\int_{-\infty}^{\infty} \frac{x^{2m}\, dx}{x^{4n} + 2x^{2n} \cos t + 1} = \frac{\pi}{n} \sin\left[\frac{(2n-2m-1)}{2n} t\right] \operatorname{cosec} t \operatorname{cosec} \frac{(2m+1)\pi}{2n}$$
$[m < n, \quad t^{2} < \pi^{2}]$ FI II 642
