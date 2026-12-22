# Rational Functions
**78** ... **2.151**

**2.15 Forms containing pairs of binomials: $a + bx$ and $\alpha + \beta x$**

Notation: $z = a + bx$; $\quad t = \alpha + \beta x$; $\quad \Delta = a\beta - \alpha b$

**2.151** $$\int z^n t^m \, dx = \frac{z^{n+1} t^m}{(m+n+1)b} - \frac{m\Delta}{(m+n+1)b} \int z^n t^{m-1} \, dx$$

**2.152**

1. $$\int \frac{z}{t} \, dx = \frac{bx}{\beta} + \frac{\Delta}{\beta^2} \ln t$$

2. $$\int \frac{t}{z} \, dx = \frac{\beta x}{b} - \frac{\Delta}{b^2} \ln z$$

**2.153** $$\begin{aligned} \int \frac{t^m \, dx}{z^n} &= \frac{1}{(m-n+1)b} \frac{t^m}{z^{n-1}} - \frac{m\Delta}{(m-n+1)b} \int \frac{t^{m-1} \, dx}{z^n} \\ &= \frac{1}{(n-1)\Delta} \frac{t^{m+1}}{z^{n-1}} - \frac{(m-n+2)\beta}{(n-1)\Delta} \int \frac{t^m \, dx}{z^{n-1}} \\ &= -\frac{1}{(n-1)b} \frac{t^m}{z^{n-1}} + \frac{m\beta}{(n-1)b} \int \frac{t^{m-1}}{z^{n-1}} \, dx \end{aligned}$$

**2.154** $$\int \frac{dx}{zt} = \frac{1}{\Delta} \ln \frac{t}{z}$$

**2.155** $$\begin{aligned} \int \frac{dx}{z^n t^m} &= -\frac{1}{(m-1)\Delta} \frac{1}{t^{m-1} z^{n-1}} - \frac{(m+n-2)b}{(m-1)\Delta} \int \frac{dx}{t^{m-1} z^n} \\ &= \frac{1}{(n-1)\Delta} \frac{1}{t^{m-1} z^{n-1}} + \frac{(m+n-2)\beta}{(n-1)\Delta} \int \frac{dx}{t^m z^{n-1}} \end{aligned}$$

**2.156** $$\int \frac{x \, dx}{zt} = \frac{1}{\Delta} \left( \frac{a}{b} \ln z - \frac{\alpha}{\beta} \ln t \right)$$

**2.16 Forms containing the trinomial $a + bx^k + cx^{2k}$**

**2.160** Reduction formulas for $R_k = a + bx^k + cx^{2k}$.

1. $$\int x^{m-1} R_k^n \, dx = \frac{x^m R_k^{n+1}}{ma} - \frac{(m+k+nk)b}{ma} \int x^{m+k-1} R_k^n \, dx - \frac{(m+2k+2kn)c}{ma} \int x^{m+2k-1} R_k^n \, dx$$

2. $$\int x^{m-1} R_k^n \, dx = \frac{x^m R_k^n}{m} - \frac{bkn}{m} \int x^{m+k-1} R_k^{n-1} \, dx - \frac{2ckn}{m} \int x^{m+2k-1} R_k^{n-1} \, dx$$

3. $$\begin{aligned} \int x^{m-1} R_k^n \, dx &= \frac{x^{m-2k} R_k^{n+1}}{(m+2kn)c} - \frac{(m-2k)a}{(m+2kn)c} \int x^{m-2k-1} R_k^n \, dx - \frac{(m-k+kn)b}{(m+2kn)c} \int x^{m-k-1} R_k^n \, dx \\ &= \frac{x^m R_k^n}{m+2kn} + \frac{2kna}{m+2kn} \int x^{m-1} R_k^{n-1} \, dx + \frac{bkn}{m+2kn} \int x^{m+k-1} R_k^{n-1} \, dx \end{aligned}$$

**2.161** Forms containing the trinomial $R_2 = a + bx^2 + cx^4$.

Notation: $$\begin{aligned} f &= \frac{b}{2} - \frac{1}{2} \sqrt{b^2 - 4ac}, \quad g = \frac{b}{2} + \frac{1}{2} \sqrt{b^2 - 4ac}, \\ h &= \sqrt{b^2 - 4ac}, \quad q = \sqrt[4]{\frac{a}{c}}, \quad l = 2a(n-1) \left( b^2 - 4ac \right), \quad \cos \alpha = -\frac{b}{2\sqrt{ac}} \end{aligned}$$
