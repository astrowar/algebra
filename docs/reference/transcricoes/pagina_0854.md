# Hermite polynomials
**805** ... **7.385**

**7.379**

1. $$\int_{-\infty}^{\infty} x e^{-x^2} H_{2m+1}(xy)\, dx = \pi^{1/2} \frac{(2m+1)!}{m!} y \left(y^2 - 1\right)^m$$ EH II 195(28)

2. $$\int_{-\infty}^{\infty} x^n e^{-x^2} H_n(xy)\, dx = \pi^{1/2} n! P_n(y)$$ EH II 195(29)

**7.381** $$\int_{-\infty}^{\infty} (x \pm ic)^{\nu} e^{-x^2} H_n(x)\, dx = 2^{n-1-\nu} \pi^{1/2} \frac{\Gamma\left(\frac{n-\nu}{2}\right)}{\Gamma(-\nu)} \exp\left[\pm \frac{1}{2} \pi (\nu + n) i\right]$$
$$[c > 0]$$ ET II 288(3)a

**7.382** $$\int_{0}^{\infty} x^{-1} \left(x^2 + a^2\right)^{-1} e^{-x^2} H_{2n+1}(x)\, dx = (-2)^n \pi^{1/2} a^{-2} \left[2^{\nu} n! - (2n+1)! e^{\frac{1}{2}a^2} D_{-2n-2}\left(a\sqrt{2}\right)\right]$$ ET II 288(4)a

**7.383**

1. $$\int_{0}^{\infty} e^{-xp} H_{2n+1}\left(\sqrt{x}\right)\, dx = (-1)^n 2^n (2n+1)!! \pi^{1/2} (p-1)^n p^{-n-\frac{3}{2}}$$
$$[\operatorname{Re} p > 0]$$ EF 151(261)a, ET I 172(12)a

2. $$\int_{0}^{\infty} e^{-(b-\beta x)} H_{2n+1}\left(\sqrt{(\alpha-\beta)x}\right)\, dx = (-1)^n \sqrt{\pi} \sqrt{\alpha-\beta} \frac{(2n+1)!}{n!} \frac{(b-\alpha)^n}{(b-\beta)^{n+\frac{3}{2}}}$$
$$[\operatorname{Re}(b-\beta) > 0]$$ ET I 172(15)a

3. $$\int_{0}^{\infty} \frac{1}{\sqrt{x}} e^{-(b-\beta x)} H_{2n}\left(\sqrt{(\alpha-\beta)x}\right)\, dx = (-1)^n \sqrt{\pi} \frac{(2n)!}{n!} \frac{(b-\alpha)^n}{(b-\beta)^{n+\frac{1}{2}}}$$
$$[\operatorname{Re}(b-\beta) > 0]$$ ET I 172(16)a

4. $$\begin{aligned} \int_{0}^{\infty} x^{a-\frac{1}{2}n-1} e^{-bx} H_n\left(\sqrt{x}\right)\, dx &= 2^n \Gamma(a) b^{-a} \, {}_2F_1\left(-\frac{1}{2}n, \frac{1}{2}-\frac{1}{2}n; 1-a; b\right) \\ \left[\operatorname{Re} a &> \frac{1}{2}n, \ \text{if } n \text{ is even}, \quad \operatorname{Re} a > \frac{1}{2}n - \frac{1}{2}, \ \text{if } n \text{ is odd}, \quad \operatorname{Re} b > 0,\right. \\ \left.\text{If } a \text{ is even, only the first } 1 + \left\lfloor \frac{n}{2} \right\rfloor \text{ terms are kept in the series for } {}_2F_1\right] \end{aligned}$$ ET I 172(14)a

5. $$\int_{0}^{\infty} x^{-1/2} e^{-px} H_{2n}\left(\sqrt{x}\right)\, dx = (-1)^n 2^n (2n-1)!! \pi^{1/2} (p-1)^n p^{-n-\frac{1}{2}}$$ MO 177a

**7.384** $$\int_{0}^{\infty} \frac{1}{\sqrt{x}} e^{-bx} \left[H_n\left(\frac{a+\sqrt{x}}{\lambda}\right) + H_n\left(\frac{a-\sqrt{x}}{\lambda}\right)\right]\, dx = \sqrt{\frac{2\pi}{b}} \left(1-\lambda^{-2} b^{-1}\right)^{\frac{n}{2}} H_n\left(\frac{a}{\sqrt{\lambda^2 - \frac{1}{b}}}\right)$$
$$[\operatorname{Re} b > 0]$$ ET I 173(17)a

**7.385**

1. $$\int_{0}^{\infty} \frac{e^{-bx}}{\sqrt{e^x - 1}} H_{2n}\left[\sqrt{s\left(1-e^{-x}\right)}\right]\, dx = (-1)^n 2^{2n} \sqrt{\pi} \frac{(2n)! \Gamma\left(b+\frac{1}{2}\right)}{\Gamma(n+b+1)} L_n^n(s)$$
$$\left[\operatorname{Re} b > -\frac{1}{2}\right]$$ ET I 174(23)a
