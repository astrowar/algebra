# Euler's Integrals of the First and Second Kinds
**900** ... **8.353**

3.$^{11}$ $$\Gamma(-n,x) = \frac{(-1)^n}{n!}\left[\operatorname{Ei}(-z) - \frac{1}{2}\ln(-z) + \frac{1}{2}\ln\left(-\frac{1}{z}\right) - \ln z\right] - e^{-z}\sum_{k=1}^{n}\frac{z^{k-n-1}}{(-n)_k}$$

$$[n = 1, 2, \ldots]$$

4.* $$\Gamma(n,x) = (n-1)! e^{-x} \sum_{m=0}^{n-1} \frac{x^m}{m!}$$

5.* $$\Gamma(-n+1,x) = \frac{(-1)^{n+1}}{(n-1)!}\left[\Gamma(0,x) - e^{-z}\sum_{m=0}^{n-2}(-1)^m \frac{m!}{x^{m+1}}\right]$$

$$[n = 2, 3, \ldots]$$

6.* $$\gamma(n,x) = (n-1)!\left[1 - e^{-x}\sum_{m=0}^{n-1}\frac{x^m}{m!}\right] \qquad [n = 1, 2, \ldots]$$

7.* $$\Gamma(n,x) = (n-1)! e^{-x}\sum_{m=0}^{n-1}\frac{x^m}{m!} \qquad [n = 1, 2, \ldots]$$

8.* $$\Gamma(-n+k,x) = \frac{(-1)^{n-k}}{(n-k)!}\left[\Gamma(0,x) - e^{-x}\sum_{m=0}^{n-k-1}(-1)^m \frac{m!}{x^{m+1}}\right]$$

$$[n - k \geq 1, \quad k = 0, 1, \ldots]$$

**8.353** Integral representations:

1. $$\gamma(\alpha,x) = x^{\alpha}\operatorname{cosec}\pi\alpha \int_0^{\pi} e^x \cos\theta \cos(\alpha\theta + x\sin\theta)\, d\theta \qquad [x \neq 0,\quad \operatorname{Re}\alpha > 0,\quad \alpha \neq 1, 2, \ldots]$$

EH II 137(2)

2. $$\gamma(\alpha,x) = x^{\frac{1}{2}\alpha}\int_0^{\infty} e^{-t} t^{\frac{1}{2}\alpha - 1} J_{\alpha}\left(2\sqrt{xt}\right)\, dt \qquad [\operatorname{Re}\alpha > 0]$$

EH II 138(4)

3. $$\Gamma(\alpha,x) = \frac{\rho^{-x} x^{\alpha}}{\Gamma(1-\alpha)}\int_0^{\infty} \frac{e^{-t} t^{-\alpha}}{x+t}\, dt \qquad [\operatorname{Re}\alpha < 1,\quad x > 0]$$

EH II 137(3), NH 19(12)

4. $$\Gamma(\alpha,x) = \frac{2 x^{\frac{1}{2}\alpha} e^{-x}}{\Gamma(1-\alpha)}\int_0^{\infty} e^{-t} t^{-\frac{1}{2}\alpha} K_{\alpha}\left[2\sqrt{xt}\right]\, dt \qquad [\operatorname{Re}\alpha < 1]$$

EH II 138(5)

5. $$\Gamma(\alpha,xy) = y^{\alpha} e^{-xy}\int_0^{\infty} e^{-ty}(t+x)^{\alpha-1}\, dt$$

$$[\operatorname{Re} y > 0,\quad x > 0,\quad \operatorname{Re}\alpha > 1] \qquad (\text{See also } \mathbf{3.936}\ 5,\ \mathbf{3.944}\ 1\text{--}4) \qquad \text{NH } 19(10)$$

For integrals of the gamma function, see **6.45**.

**8.354** Series representations:

1. $$\gamma(\alpha,x) = \sum_{n=0}^{\infty} \frac{(-1)^n x^{\alpha+n}}{n!(\alpha+n)} \qquad \text{EH II } 135(4)$$
