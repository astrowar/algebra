# The Sine Integral and the Cosine Integral
**628** ... **5.231**

10.* $$\int_0^\infty x^2 \operatorname{Ei}\left(-\frac{x}{a}\right) \operatorname{Ei}\left(-\frac{x}{b}\right) \, dx = \frac{2}{3} \left[ (a^3 + b^3) \ln(a+b) - a^3 \ln a - b^3 \ln b - \frac{ab}{a+b} (a^2 - ab + b^2) \right]$$
$$[a > 0, \quad b > 0]$$

**5.23 Combinations of the exponential integral and the exponential**

**5.231**

1. $$\int_0^x e^x \operatorname{Ei}(-x) \, dx = -\ln x - C + e^x \operatorname{Ei}(-x)$$ ET II 308(11)

1. $$\int_0^x e^{-\beta x} \operatorname{Ei}(-\alpha x) \, dx = -\frac{1}{\beta} \left\{ e^{-\beta x} \operatorname{Ei}(-\alpha x) + \ln \left( 1 + \frac{\beta}{\alpha} \right) - \operatorname{Ei}[-(\alpha + \beta)x] \right\}$$ ET II 308(12)

**5.3 The Sine Integral and the Cosine Integral**

**5.31**

1. $$\int \cos \alpha x \operatorname{ci}(\beta x) \, dx = \frac{\sin \alpha x \operatorname{ci}(\beta x)}{\alpha} - \frac{\operatorname{si}(\alpha x + \beta x) + \operatorname{si}(\alpha x - \beta x)}{2\alpha}$$ NT 49(1)

2. $$\int \sin \alpha x \operatorname{ci}(\beta x) \, dx = -\frac{\cos \alpha x \operatorname{ci}(\beta x)}{\alpha} + \frac{\operatorname{ci}(\alpha x + \beta x) + \operatorname{ci}(\alpha x - \beta x)}{2\alpha}$$ NT 49(2)

**5.32**

1. $$\int \cos \alpha x \operatorname{si}(\beta x) \, dx = \frac{\sin \alpha x \operatorname{si}(\beta x)}{\alpha} + \frac{\operatorname{ci}(\alpha x + \beta x) - \operatorname{ci}(\alpha x - \beta x)}{2\alpha}$$ NT 49(3)

2. $$\int \sin \alpha x \operatorname{si}(\beta x) \, dx = -\frac{\cos \alpha x \operatorname{si}(\beta x)}{\alpha} + \frac{\operatorname{si}(\alpha x + \beta x) - \operatorname{si}(\alpha x - \beta x)}{2\alpha}$$ NT 49(4)

**5.33**

1. $$\begin{aligned} \int \operatorname{ci}(\alpha x) \operatorname{ci}(\beta x) \, dx =\ & x \operatorname{ci}(\alpha x) \operatorname{ci}(\beta x) + \frac{1}{2\alpha} (\operatorname{si}(\alpha x + \beta x) + \operatorname{si}(\alpha x - \beta x)) \\ & + \frac{1}{2\beta} (\operatorname{si}(\alpha x + \beta x) + \operatorname{si}(\beta x - \alpha x)) - \frac{1}{\alpha} \sin \alpha x \operatorname{ci}(\beta x) - \frac{1}{\beta} \sin \beta x \operatorname{ci}(\alpha x) \end{aligned}$$ NT 53(5)

2. $$\begin{aligned} \int \operatorname{si}(\alpha x) \operatorname{si}(\beta x) \, dx =\ & x \operatorname{si}(\alpha x) \operatorname{si}(\beta x) - \frac{1}{2\beta} (\operatorname{si}(\alpha x + \beta x) + \operatorname{si}(\alpha x - \beta x)) \\ & - \frac{1}{2\alpha} (\operatorname{si}(\alpha x + \beta x) + \operatorname{si}(\beta x + \alpha x)) + \frac{1}{\alpha} \cos \alpha x \operatorname{si}(\beta x) + \frac{1}{\beta} \cos \beta x \operatorname{si}(\alpha x) \end{aligned}$$ NT 54(6)

3. $$\begin{aligned} \int \operatorname{si}(\alpha x) \operatorname{ci}(\beta x) \, dx =\ & x \operatorname{si}(\alpha x) \operatorname{ci}(\beta x) + \frac{1}{\alpha} \cos \alpha x \operatorname{ci}(\beta x) \\ & - \frac{1}{\beta} \sin \beta x \operatorname{si}(\alpha x) - \left( \frac{1}{2\alpha} + \frac{1}{2\beta} \right) \operatorname{ci}(\alpha x + \beta x) - \left( \frac{1}{2\alpha} - \frac{1}{2\beta} \right) \operatorname{ci}(\alpha x - \beta x) \end{aligned}$$ NT 54(10)
