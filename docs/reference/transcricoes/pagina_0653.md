# Inverse Trigonometric Functions
**604** ... **4.536**

15.$^{9}$ $$\int_{-\infty}^{\infty} \frac{x \arctan \left(\alpha/x\right) dx}{\left(x^2+\beta^2\right) \left(x^2+\gamma^2\right)} = \begin{cases} \frac{\pi}{\beta^2-\gamma^2} \ln \left(\frac{1+|\alpha/\gamma|}{1+|\alpha/\beta|}\right) \operatorname{sign}(\alpha) & (\alpha, \beta, \gamma \text{ real}; \quad \beta \neq \gamma) \\ \frac{\pi\alpha}{2\beta^2 (|\beta|+|\alpha|)} & (\beta = \gamma) \end{cases}$$

**4.536**
1. $$\int_{0}^{\infty} \arctan qx \arcsin x \frac{dx}{x^2} = \frac{1}{2}q\pi \ln \frac{1+\sqrt{1+q^2}}{\sqrt{1+q^2}} + \frac{\pi}{2} \ln \left(q+\sqrt{1+q^2}\right) - \frac{\pi}{2} - \arctan q$$
BI (230)(7)

2. $$\int_{0}^{\infty} \frac{\arctan px - \arctan qx}{x} dx = \frac{\pi}{2} \ln \frac{p}{q} \quad [p>0, \quad q>0]$$
FI II 635

3. $$\int_{0}^{\infty} \frac{\arctan px \arctan qx}{x^2} dx = \frac{\pi}{2} \ln \frac{(p+q)^{p+q}}{p^p q^q} \quad [p>0, \quad q>0]$$
FI II 745

**4.537**
1.$^{8}$ $$\int_{0}^{1} \arctan \left(\sqrt{1-x^2}\right) \frac{dx}{1-x^2 \cos^2 \lambda} = \frac{\pi}{2 \cos \lambda} \ln \left[\cos \left(\frac{\pi-4\lambda}{8}\right) \operatorname{cosec} \left(\frac{\pi+4\lambda}{8}\right)\right]$$
BI (245)(9)

2. $$\int_{0}^{1} \arctan \left(p\sqrt{1-x^2}\right) \frac{dx}{1-x^2} = \frac{1}{2}\pi \ln \left(p+\sqrt{1+p^2}\right)$$
$$[p>0]$$
BI (245)(10)

3. $$\begin{aligned} \int_{0}^{1} \arctan \left(\tan \lambda \sqrt{1-k^2 x^2}\right) \sqrt{\frac{1-x^2}{1-k^2 x^2}} dx &= \frac{\pi}{2k^2} \left[E(\lambda, k) - k'^2 F(\gamma, k)\right] \\ &\quad - \frac{\pi}{2k^2} \cot \gamma \left(1-\sqrt{1-k^2 \sin^2 \gamma}\right) \end{aligned}$$
BI (245)(12)

4. $$\int_{0}^{1} \arctan \left(\tan \lambda \sqrt{1-k^2 x^2}\right) \sqrt{\frac{1-k^2 x^2}{1-x^2}} dx = \frac{\pi}{2} E(\lambda, k) - \frac{\pi}{2} \cot \lambda \left(1-\sqrt{1-k^2 \sin^2 \lambda}\right)$$
BI (245)(11)

5. $$\int_{0}^{1} \frac{\arctan \left(\tan \lambda \sqrt{1-k^2 x^2}\right)}{\sqrt{(1-x^2)(1-k^2 x^2)}} dx = \frac{\pi}{2} F(\lambda, k)$$
BI (245)(13)

**4.538**
1. $$\int_{0}^{\infty} \arctan x^2 \frac{dx}{1+x^2} = \int_{0}^{\infty} \arctan x^3 \frac{dx}{1+x^2}$$
BI (252)(10, 11)
$$= \int_{0}^{\infty} \operatorname{arccot} x^2 \frac{dx}{1+x^2} = \int_{0}^{\infty} \operatorname{arccot} x^3 \frac{dx}{1+x^2} = \frac{\pi^2}{8}$$
BI (252)(18, 19)

2. $$\int_{0}^{\infty} \frac{1-x^2}{x^2} \arctan x^2 dx = \frac{\pi}{2} \left(\sqrt{2}-1\right)$$
BI (244)(10)a

**4.539** $$\int_{0}^{\infty} x^{s-1} \arctan \left(ae^{-x}\right) dx = 2^{-s-1} \Gamma(s) a \Phi \left(-a^2, s+1, \frac{1}{2}\right)$$
ET I 222(47)

**4.541** $$\int_{0}^{\infty} \arctan \left(\frac{p \sin qx}{1+p \cos qx}\right) \frac{x dx}{1+x^2} = \frac{\pi}{2} \ln \left(1+pe^{-q}\right) \quad [p>-e^q]$$
BI (341)(14)a
