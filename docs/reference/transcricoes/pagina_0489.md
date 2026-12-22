# Trigonometric Functions
**440** ... **3.768**

Here $C_\nu(a)$ is the Young’s function given by:

$$C_\nu(a) = \frac{\tfrac{1}{2}a^\nu}{\Gamma(\nu+1)}\left[\, _1F_1(1;\nu+1;ia) + \, _1F_1(1;\nu+1;-ia)\right] = \sum_{n=0}^{\infty} \frac{(-1)^n a^{\nu+2n}}{\Gamma(\nu+2n+1)}.$$

4.$^3$ $$\begin{aligned} \int_0^1 (1-x)^\nu \cos(ax)\, dx &= \frac{i}{2}a^{-\nu-1}\left\{\exp\left[\frac{i}{2}(\nu\pi - 2a)\right]\gamma(\nu+1,-ia)\right. \\ &\quad \left. - \exp\left[-\frac{i}{2}(\nu\pi - 2a)\right]\gamma(\nu+1,ia)\right\} \\ &= \Gamma(\nu+1)\sum_{n=0}^{\infty} \frac{(-a^2)^n}{\Gamma(\nu+2+2n)} \end{aligned}$$
$$[a > 0, \quad \operatorname{Re}\nu > -1]$$ ET I 11(3)a

5. $$\int_0^u x^{\nu-1}(u-x)^{\mu-1}\sin(ax)\, dx = \frac{u^{\mu+\nu-1}}{2i}\operatorname{B}(\mu,\nu)\left[\, _1F_1(\nu;\mu+\nu;i a u) - \, _1F_1(\nu;\mu+\nu;-i a u)\right]$$
$$[a > 0, \quad \operatorname{Re}\mu > 0, \quad \operatorname{Re}\nu > -1, \quad \nu \neq 0]$$ ET II 189(26)

6. $$\int_0^u x^{\nu-1}(u-x)^{\mu-1}\cos(ax)\, dx = \frac{u^{\mu+\nu-1}}{2}\operatorname{B}(\mu,\nu)\left[\, _1F_1(\nu;\mu+\nu;i a u) + \, _1F_1(\nu;\mu+\nu;-i a u)\right]$$
$$[a > 0, \quad \operatorname{Re}\mu > 0, \quad \operatorname{Re}\nu > 0]$$ ET II 189(32)

7. $$\int_0^u x^{\mu-1}(u-x)^{\mu-1}\sin(ax)\, dx = \sqrt{\pi}\left(\frac{u}{a}\right)^{\mu-1/2}\sin\frac{au}{2}\,\Gamma(\mu)\,J_{\mu-1/2}\left(\frac{au}{2}\right)$$
$$[\operatorname{Re}\mu > 0]$$ ET II 189(25)

8. $$\begin{aligned} \int_u^{\infty} x^{\mu-1}(x-u)^{\mu-1}\sin(ax)\, dx &= \frac{\sqrt{\pi}}{2}\left(\frac{u}{a}\right)^{\mu-1/2}\Gamma(\mu)\left[\cos\frac{au}{2}\,J_{1/2-\mu}\left(\frac{au}{2}\right) - \sin\frac{au}{2}\,Y_{1/2-\mu}\left(\frac{au}{2}\right)\right] \end{aligned}$$
$$[a > 0, \quad 0 < \operatorname{Re}\mu < \tfrac{1}{2}]$$ ET II 203(20)

9. $$\int_0^u x^{\mu-1}(u-x)^{\mu-1}\cos(ax)\, dx = \sqrt{\pi}\left(\frac{u}{a}\right)^{\mu-\frac{1}{2}}\cos\frac{au}{2}\,\Gamma(\mu)\,J_{\mu-\frac{1}{2}}\left(\frac{au}{2}\right)$$
$$[\operatorname{Re}\mu > 0]$$ ET II 189(31)

10. $$\int_u^{\infty} x^{\mu-1}(x-u)^{\mu-1}\cos(ax)\, dx = -\frac{\sqrt{\pi}}{2}\left(\frac{u}{a}\right)^{\mu-\frac{1}{2}}\Gamma(\mu)\left[\sin\frac{au}{2}\,J_{\frac{1}{2}-\mu}\left(\frac{au}{2}\right) - \cos\frac{au}{2}\,Y_{\frac{1}{2}-\mu}\left(\frac{au}{2}\right)\right]$$
$$[a > 0, \quad 0 < \operatorname{Re}\mu < \tfrac{1}{2}]$$ ET II 204(25)

11.$^3$ $$\int_0^1 x^{\nu-1}(1-x)^{\mu-1}\sin(ax)\, dx = -\frac{i}{2}\operatorname{B}(\mu,\nu)\left[\, _1F_1(\nu;\nu+\mu;ia) - \, _1F_1(\nu;\nu+\mu;-ia)\right]$$
$$[\operatorname{Re}\mu > 0, \quad \operatorname{Re}\nu > -1, \quad \nu \neq 0]$$ ET I 68 (5)a, ET I 317(5)

12.$^3$ $$\int_0^1 x^{\nu-1}(1-x)^{\mu-1}\cos(ax)\, dx = \frac{1}{2}\operatorname{B}(\mu,\nu)\left[\, _1F_1(\nu;\nu+\mu;ia) + \, _1F_1(\nu;\nu+\mu;-ia)\right]$$
$$[\operatorname{Re}\mu > 0, \quad \operatorname{Re}\nu > 0]$$ ET I 11(5)
