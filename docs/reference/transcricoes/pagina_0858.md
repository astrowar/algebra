# Laguerre polynomials
**809** ... **7.414**

**7.412**

1. $$\int_0^1 (1-x)^{\mu-1} x^\alpha L_n^\alpha(ax)\, dx = \frac{\Gamma(\alpha+n+1)\,\Gamma(\mu)}{\Gamma(\alpha+\mu+n+1)}\, L_n^{\alpha+\mu}(a)$$
$$[\operatorname{Re}\alpha > -1,\quad \operatorname{Re}\mu > 0]$$
EH II 191(30)a, BU 129(14c)

2. $$\int_0^1 (1-x)^{\mu-1} x^{\lambda-1} L_n^\alpha(\beta x)\, dx = \frac{\Gamma(\alpha+n+1)\,\Gamma(\lambda)\,\Gamma(\mu)}{n!\,\Gamma(\alpha+1)\,\Gamma(\lambda+\mu)}\; {}_2F_2(-n,\lambda;\alpha+1,\lambda+\mu:\beta)$$
$$[\operatorname{Re}\lambda > 0,\quad \operatorname{Re}\mu > 0]$$
ET II 192(50)a

**7.413** $$\int_0^1 x^\alpha (1-x)^\beta L_m^\alpha(xy)\, L_n^\beta[(1-x)y]\, dx = \frac{(m+n)!\,\Gamma(\alpha+m+1)\,\Gamma(\beta+n+1)}{m!\,n!\,\Gamma(\alpha+\beta+m+n+2)}\, L_{m+n}^{\alpha+\beta+1}(y)$$
$$[\operatorname{Re}\alpha > -1,\quad \operatorname{Re}\beta > -1]$$
ET II 293(7)

**7.414**

1.$^{11}$ $$\int_y^\infty e^{-x} L_n^\alpha(x)\, dx = e^{-y}\left[L_n^\alpha(y) - L_{n-1}^\alpha(y)\right]$$
EH II 191(29)

2. $$\int_0^\infty e^{-bx} L_n(\lambda x)\, L_n(\mu x)\, dx = \frac{(b-\lambda-\mu)^n}{b^{n+1}}\, P_n\left[\frac{b^2-(\lambda+\mu)b+2\lambda\mu}{b(b-\lambda-\mu)}\right]$$
$$[\operatorname{Re}b > 0]$$
ET I 175(34)

3.$^8$ $$\int_0^\infty e^{-x} x^\alpha L_n^\alpha(x)\, L_m^\alpha(x)\, dx = 0 \qquad [m \neq n,\quad \operatorname{Re}\alpha > -1]$$
BU 115(8), ET II 293(3)
$$= \frac{\Gamma(\alpha+n+1)}{n!} \qquad [m = n,\quad \operatorname{Re}\alpha > 0]$$
BU 115(8), ET II 292(2)

4. $$\begin{aligned}\int_0^\infty e^{-bx} x^\alpha L_n^\alpha(\lambda x)\, L_m^\alpha(\mu x)\, dx &= \frac{\Gamma(m+n+\alpha+1)}{m!\,n!}\, \frac{(b-\lambda)^n (b-\mu)^m}{b^{m+n+\alpha+1}} \\ &\quad \times F\left[-m,-n;-m-n-\alpha,\frac{b(b-\lambda-\mu)}{(b-\lambda)(b-\mu)}\right]\end{aligned}$$
$$[\operatorname{Re}\alpha > -1,\quad \operatorname{Re}b > 0]$$
ET I 175(35)

4(1)$^9$. $$\begin{aligned}\int_0^\infty e^{-x} x^{\alpha+1/2} L_n^\alpha(x)\, L_m^\alpha(x)\, dx &= \frac{\Gamma(\alpha+n+1)^2\, \Gamma(\alpha+m+1)\, \Gamma\left(\alpha+\frac{3}{2}\right)\Gamma\left(m-\frac{1}{2}\right)}{n!\,m!\,\Gamma(\alpha+1)\,\Gamma\left(-\frac{1}{2}\right)} \\ &\quad \times\; {}_3F_2\left(-n,\alpha+\frac{3}{2},\frac{3}{2};\alpha+1,\frac{3}{2}-m;1\right)\end{aligned}$$

5. $$\int_0^\infty e^{-bx} L_n^a(x)\, dx = \sum_{m=0}^n \binom{a+m-1}{m}\, \frac{(b-1)^{n-m}}{b^{n-m+1}} \qquad [\operatorname{Re}b > 0]$$
ET I 174(27)

6. $$\int_0^\infty e^{-bx} L_n(x)\, dx = (b-1)^n b^{-n-1} \qquad [\operatorname{Re}b > 0]$$
ET I 174(25)

7. $$\int_0^\infty e^{-st} t^\beta L_n^\alpha(t)\, dt = \frac{\Gamma(\beta+1)\,\Gamma(\alpha+n+1)}{n!\,\Gamma(\alpha+1)}\, s^{-\beta-1}\, F\left(-n,\beta+1;\alpha+1;\frac{1}{s}\right)$$
$$[\operatorname{Re}\beta > -1,\quad \operatorname{Re}s > 0]$$
BU 119(4b), EH II 191(133)

8. $$\int_0^\infty e^{-st} t^\alpha L_n^\alpha(t)\, dt = \frac{\Gamma(\alpha+n+1)(s-1)^n}{n!\, s^{\alpha+n+1}} \qquad [\operatorname{Re}\alpha > -1,\quad \operatorname{Re}s > 0]$$
EH II 191(32), MO 176a
