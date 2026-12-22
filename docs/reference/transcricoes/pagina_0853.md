# Complete System of Orthogonal Step Functions
**804** ... **7.375**

7. $$\int_{-\infty}^{\infty} e^{-(x-y)^2} H_m(x) H_n(x)\, dx = 2^n \pi^{1/2} m! y^{n-m} L_m^{n-m}(-2y^2)$$
$$[m \le n]$$ BU 148(15), ET II 289(13)a

8. $$\int_{-\infty}^{\infty} e^{-(x-y)^2} H_n(\alpha x)\, dx = \pi^{1/2} (1-\alpha^2)^{\frac{n}{2}} H_n\left[ \frac{\alpha y}{(1-\alpha^2)^{1/2}} \right]$$ ET II 290(17)a

9. $$\begin{aligned} \int_{-\infty}^{\infty} e^{-(x-y)^2} H_m(\alpha x) H_n(\alpha x)\, dx \\ = \pi^{1/2} \sum_{k=0}^{\min(m,n)} 2^k k! \binom{m}{k} \binom{n}{k} (1-\alpha^2)^{\frac{m+n}{2}-k} H_{m+n-2k} \left[ \frac{\alpha y}{(1-\alpha^2)^{1/2}} \right] \end{aligned}$$
ET II 291(26)a

10. $$\int_{-\infty}^{\infty} e^{-\frac{(x-y)^2}{2u}} H_n(x)\, dx = (2\pi u)^{1/2} (1-2u)^{\frac{n}{2}} H_n\left[ y(1-2u)^{-1/2} \right]$$
$$\left[ 0 \le u < \frac{1}{2} \right]$$ EH II 195(30)

**7.375**

1. $$\int_{-\infty}^{\infty} e^{-2x^2} H_k(x) H_m(x) H_n(x)\, dx = \pi^{-1} 2^{\frac{1}{2}(m+n+k-1)} \Gamma(s-k)\, \Gamma(s-m)\, \Gamma(s-n)$$
$$2s = k+m+n+1 \qquad [k+m+n \text{ is even}]$$ ET II 290(14)a

2. $$\int_{-\infty}^{\infty} e^{-x^2} H_k(x) H_m(x) H_n(x)\, dx = \frac{2^{\frac{m+n+k}{2}} \pi^{1/2} k! m! n!}{(s-k)! (s-m)! (s-n)!},$$
$$2s = m+n+k \qquad [k+m+n \text{ is even}]$$
ET II 290(15)a

**7.376**

1. $$\int_{-\infty}^{\infty} e^{ixy} e^{-\frac{x^2}{2}} H_n(x)\, dx = (2\pi)^{1/2} e^{-\frac{y^2}{2}} H_n(y) i^n$$ MO 165a

2. $$\int_{0}^{\infty} e^{-2\alpha x^2} x^\nu H_{2n}(x)\, dx = (-1)^n 2^{2n-\frac{3}{2}-\frac{1}{2}\nu} \frac{\Gamma\left(\frac{\nu+1}{2}\right) \Gamma\left(n+\frac{1}{2}\right)}{\sqrt{\pi} \alpha^{\frac{1}{2}(\nu+1)}} F\left(-n, \frac{\nu+1}{2}; \frac{1}{2}; \frac{1}{2\alpha}\right)$$
$$[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \nu > -1]$$ BU 150(18a)

3. $$\int_{0}^{\infty} e^{-2\alpha x^2} x^\nu H_{2n+1}(x)\, dx = (-1)^n 2^{2n-\frac{1}{2}\nu} \frac{\Gamma\left(\frac{\nu}{2}+1\right) \Gamma\left(n+\frac{3}{2}\right)}{\sqrt{\pi} \alpha^{\frac{1}{2}\nu+1}} F\left(-n, \frac{\nu}{2}+1; \frac{3}{2}; \frac{1}{2\alpha}\right)$$
$$[\operatorname{Re} \alpha > 0, \quad \operatorname{Re} \nu > -2]$$ BU 150(18b)

**7.377**$^8$ $$\int_{-\infty}^{\infty} e^{-x^2} H_m(x+y) H_n(x+z)\, dx = 2^n \pi^{1/2} m! z^{n-m} L_m^{n-m}(-2yz)$$
$$[m \le n]$$ ET II 292(30)a

**7.378** $$\int_{0}^{\infty} x^{\alpha-1} e^{-\beta x} H_n(x)\, dx = 2^n \sum_{m=0}^{\lfloor \frac{n}{2} \rfloor} \frac{n! \Gamma(\alpha+n-2m)}{m! (n-2m)!} (-1)^m 2^{-2m} \beta^{2m-\alpha-n}$$
$$[\operatorname{Re} \alpha > 0, \text{ if } n \text{ is even}; \quad \operatorname{Re} \alpha > -1, \text{ if } n \text{ is odd}; \quad \operatorname{Re} \beta > 0]$$ ET I 172(11)a
