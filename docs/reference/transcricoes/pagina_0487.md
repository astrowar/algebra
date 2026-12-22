# Trigonometric Functions
**438** ... **3.764**

2. $$\begin{aligned}\int_0^\infty \frac{\sin(ax)\,\sin(bx)\,\sin(cx)}{x}\,dx &= 0 \\ &= \frac{\pi}{8} \\ &= \frac{\pi}{4}\end{aligned} \quad \begin{aligned}[c < a-b \ \text{and}\ c > a+b] \\ [c = a-b \ \text{and}\ c = a+b] \\ [a-b < c < a+b] \\ [a \ge b > 0,\quad c > 0]\end{aligned} \quad \text{FI II 645}$$

3. $$\begin{aligned}\int_0^\infty \frac{\sin(ax)\,\sin(bx)\,\sin(cx)}{x^2}\,dx &= \frac{1}{4}(c+a+b)\ln(c+a+b) \\ &\quad - \frac{1}{4}(c+a-b)\ln(c+a-b) - \frac{1}{4}|c-a-b|\ln|c-a-b| \\ &\quad \times \operatorname{sign}(a+b-c) + \frac{1}{4}|c-a+b|\ln|c-a+b|\operatorname{sign}(a-b-c)\end{aligned}$$
$$[a \ge b > 0,\quad c > 0] \quad \text{BI(157)(8)a, ET I 79(11)}$$

4. $$\begin{aligned}\int_0^\infty \frac{\sin(ax)\,\sin(bx)\,\sin(cx)}{x^3}\,dx &= \frac{\pi b c}{2} \\ &= \frac{\pi b c}{2} - \frac{\pi(a-b-c)^2}{8}\end{aligned} \quad \begin{aligned}[0 < c < a-b \ \text{and}\ c > a+b] \\ [a-b < c < a+b] \\ [a \ge b > 0,\quad c > 0]\end{aligned} \quad \text{BI(157)(20), ET I 79(12)}$$

**3.764**

1. $$\int_0^\infty x^p \sin(ax+b)\,dx = \frac{1}{a^{p+1}}\,\Gamma(1+p)\cos\left(b+\frac{p\pi}{2}\right) \quad [a>0,\quad -1 < p < 0] \quad \text{GW (333)(30a)}$$

2. $$\int_0^\infty x^p \cos(ax+b)\,dx = -\frac{1}{a^{p+1}}\,\Gamma(1+p)\sin\left(b+\frac{\pi p}{2}\right)$$
$$[a>0,\quad -1 < p < 0] \quad \text{GW (333)(30b)}$$

**3.765**

1.$^{10}$ $$\begin{aligned}\int_0^\infty \frac{\sin ax}{x^\nu (x+b)}\,dx &= a^{1+\nu} b \cos\frac{\pi\nu}{2}\,\Gamma(-1-\nu)\, {}_1F_2\left(1;\,1+\frac{\nu}{2},\,\frac{3}{2}+\frac{\nu}{2};\,-\frac{1}{4}a^2b^2\right)\operatorname{sign}(a) \\ &\quad - \frac{\pi\,\operatorname{cosec}(\pi\nu)\sin(ab)}{b^\nu} - a^\nu\,\Gamma(-\nu)\, {}_1F_2\left(1;\,1+\frac{\nu}{2},\,1+\frac{\nu}{2};\,-\frac{1}{4}a^2b^2\right)\operatorname{sign}(a)\sin\frac{\pi\nu}{2}\end{aligned}$$
$$[\operatorname{Im} a = 0,\quad -1 < \operatorname{Re} b < 2,\quad \arg b \ne \pi] \quad \text{MC}$$

2. $$\int_0^\infty \frac{\cos(ax)}{x^\nu (x+\beta)}\,dx = \frac{\Gamma(1-\nu)}{2\beta^\nu}\left[e^{ia\beta}\,\Gamma(\nu,ia\beta) + e^{-ia\beta}\,\Gamma(\nu,-ia\beta)\right]$$
$$[a>0,\quad |\operatorname{Re}\nu| < 1,\quad |\arg\beta| < \pi] \quad \text{ET II 221(52)}$$

**3.766**

1.$^{10}$ $$\begin{aligned}\int_0^\infty \frac{x^{\mu-1}\sin ax}{1+x^2}\,dx &= -a^{2-\mu}\,\Gamma(\mu-2)\, {}_1F_2\left(1;\,\frac{3-\mu}{2},\,\frac{4-\mu}{2};\,\frac{a^2}{4}\right)\operatorname{sign}(a)\sin\frac{\pi\mu}{2} + \frac{\pi}{2}\sec\frac{\pi\mu}{2}\sinh(a)\end{aligned}$$
$$[\operatorname{Im} a = 0,\quad -1 < \operatorname{Re}\mu < 3] \quad \text{MC}$$
