# The gamma function
**651** ... **6.415**

**6.412**
$$\int_{-i\infty}^{i\infty} \Gamma(\alpha + s)\,\Gamma(\beta + s)\,\Gamma(\gamma - s)\,\Gamma(\delta - s)\, ds = 2\pi i\,\frac{\Gamma(\alpha + \gamma)\,\Gamma(\alpha + \delta)\,\Gamma(\beta + \gamma)\,\Gamma(\beta + \delta)}{\Gamma(\alpha + \beta + \gamma + \delta)}$$
$$[\operatorname{Re}\alpha, \quad \operatorname{Re}\beta, \quad \operatorname{Re}\gamma, \quad \operatorname{Re}\delta > 0]$$
ET II 302(32)

**6.413**
1. $$\int_{0}^{\infty} |\Gamma(a + ix)\,\Gamma(b + ix)|^2\, dx = \frac{\sqrt{\pi}\,\Gamma(a)\,\Gamma\left(a + \frac{1}{2}\right)\Gamma(b)\,\Gamma\left(b + \frac{1}{2}\right)\Gamma(a + b)}{2\,\Gamma\left(a + b + \frac{1}{2}\right)}$$
$$[a > 0, \quad b > 0]$$
ET II 302(27)

2. $$\int_{0}^{\infty} \left|\frac{\Gamma(a + ix)}{\Gamma(b + ix)}\right|^2\, dx = \frac{\sqrt{\pi}\,\Gamma(a)\,\Gamma\left(a + \frac{1}{2}\right)\Gamma\left(b - a - \frac{1}{2}\right)}{2\,\Gamma(b)\,\Gamma\left(b - \frac{1}{2}\right)\Gamma(b - a)}$$
$$\left[0 < a < b - \frac{1}{2}\right]$$
ET II 302(28)

**6.414**
1. $$\int_{-\infty}^{\infty} \frac{\Gamma(\alpha + x)}{\Gamma(\beta + x)}\, dx = 0$$
$$[\operatorname{Im}\alpha \neq 0, \quad \operatorname{Re}(\alpha - \beta) < -1]$$
ET II 297(4)

2. $$\int_{-\infty}^{\infty} \frac{dx}{\Gamma(\alpha + x)\,\Gamma(\beta - x)} = \frac{2^{\alpha+\beta-2}}{\Gamma(\alpha + \beta - 1)}$$
$$[\operatorname{Re}(\alpha + \beta) > 1]$$
ET II 297(5)

3. $$\int_{-\infty}^{\infty} \frac{\Gamma(\gamma + x)\,\Gamma(\delta + x)}{\Gamma(\alpha + x)\,\Gamma(\beta + x)}\, dx = 0$$
$$[\operatorname{Re}(\alpha + \beta - \gamma - \delta) > 1, \quad \operatorname{Im}\gamma, \quad \operatorname{Im}\delta > 0]$$
ET II 299(18)

4. $$\int_{-\infty}^{\infty} \frac{\Gamma(\gamma + x)\,\Gamma(\delta + x)}{\Gamma(\alpha + x)\,\Gamma(\beta + x)}\, dx = \frac{\pm 2\pi^2 i\,\Gamma(\alpha + \beta - \gamma - \delta - 1)}{\sin[\pi(\gamma - \delta)]\,\Gamma(\alpha - \gamma)\,\Gamma(\alpha - \delta)\,\Gamma(\beta - \gamma)\,\Gamma(\beta - \delta)}$$
$$[\operatorname{Re}(\alpha + \beta - \gamma - \delta) > 1, \quad \operatorname{Im}\gamma < 0, \quad \operatorname{Im}\delta < 0. \text{ In the numerator, we take the plus sign if } \operatorname{Im}\gamma > \operatorname{Im}\delta \text{ and the minus sign if } \operatorname{Im}\gamma < \operatorname{Im}\delta.]$$
ET II 300(19)

5. $$\int_{-\infty}^{\infty} \frac{\Gamma(\alpha - \beta - \gamma + x + 1)\, dx}{\Gamma(\alpha + x)\,\Gamma(\beta - x)\,\Gamma(\gamma + x)} = \frac{\pi \exp\left(\pm\frac{1}{2}\pi(\delta - \gamma)i\right)}{\Gamma(\beta + \gamma - 1)\,\Gamma\left(\frac{1}{2}(\alpha + \beta)\right)\Gamma\left(\frac{1}{2}(\gamma - \delta + 1)\right)}$$
$$[\operatorname{Re}(\beta + \gamma) > 1, \quad \delta = \alpha - \beta - \gamma + 1, \quad \operatorname{Im}\delta \neq 0. \text{ The sign is plus in the argument if the exponential for } \operatorname{Im}\delta > 0 \text{ and minus for } \operatorname{Im}\delta < 0.]$$
ET II 300(20)

6. $$\int_{-\infty}^{\infty} \frac{dx}{\Gamma(\alpha + x)\,\Gamma(\beta - x)\,\Gamma(\gamma + x)\,\Gamma(\delta - x)} = \frac{\Gamma(\alpha + \beta + \gamma + \delta - 3)}{\Gamma(\alpha + \beta - 1)\,\Gamma(\beta + \gamma - 1)\,\Gamma(\gamma + \delta - 1)\,\Gamma(\delta + \alpha - 1)}$$
$$[\operatorname{Re}(\alpha + \beta + \gamma + \delta) > 3]$$
ET II 300(21)

**6.415**
1. $$\begin{aligned} \int_{-\infty}^{-\infty} \frac{R(x)\, dx}{\Gamma(\alpha + x)\,\Gamma(\beta - x)\,\Gamma(\gamma + x)\,\Gamma(\delta - x)} \\ = \frac{\Gamma(\alpha + \beta + \gamma + \delta - 3)}{\Gamma(\alpha + \beta - 1)\,\Gamma(\beta + \gamma - 1)\,\Gamma(\gamma + \delta - 1)\,\Gamma(\delta + \alpha - 1)} \int_{0}^{1} R(t)\, dt \end{aligned}$$
$$[\operatorname{Re}(\alpha + \beta + \gamma + \delta) > 3, \quad R(x + 1) = R(x)]$$
ET II 301(24)
