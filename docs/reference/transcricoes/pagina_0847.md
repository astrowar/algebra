# Complete System of Orthogonal Step Functions
**798** ... **7.324**

2.$^{11}$ $$\begin{aligned} \int_0^{\pi} C_n^{\nu}(\cos\psi\cos\psi' + \sin\psi\sin\psi'\cos\varphi)\,(\sin\varphi)^{2\nu-1}\,d\varphi \\ = 2^{2\nu-1}n!\,[\Gamma(\nu)]^2\,C_n^{\nu}(\cos\psi)\,C_n^{\nu}(\cos\psi')\,[\Gamma(2\nu+n)]^{-1} \\ [\operatorname{Re}\nu > 0] \qquad \text{EH I 177(20)} \end{aligned}$$

**7.324**

1. $$\begin{aligned} \int_0^1 (1-x^2)^{\nu-\frac{1}{2}}\,C_{2n+1}^{\nu}(x)\sin ax\,dx &= (-1)^n\pi\,\frac{\Gamma(2n+2\nu+1)\,J_{2n+\nu+1}(a)}{(2n+1)!\,\Gamma(\nu)\,(2a)^{\nu}} \\ &\qquad \left[\operatorname{Re}\nu > -\frac{1}{2}, \quad a > 0\right] \qquad \text{ET I 94(4)} \end{aligned}$$

2. $$\begin{aligned} \int_0^1 (1-x^2)^{\nu-\frac{1}{2}}\,C_{2n}^{\nu}(x)\cos ax\,dx &= \frac{(-1)^n\pi\,\Gamma(2n+2\nu)\,J_{\nu+2n}(a)}{(2n)!\,\Gamma(\nu)\,(2a)^{\nu}} \\ &\qquad \left[\operatorname{Re}\nu > -\frac{1}{2}, \quad a > 0\right] \qquad \text{ET I 38(3)a} \end{aligned}$$

## 7.325* Complete System of Orthogonal Step Functions

Let $s_j(x) = (-1)^{\lfloor 2jx \rfloor}$ for $j \in \mathbb{N}$ and $c_j(x) = (-1)^{\lfloor 2jx+1/2 \rfloor}$ for $j \in 0+\mathbb{N}$ where $\lfloor z \rfloor$ denotes the integer part of $z$. Thus, $c_j(z)$ and $s_j(z)$ have minimal period $j^{-1}$ and manifest even and odd symmetry about $x = 1/2$, respectively, and so are the discrete analogues of $\cos 2\pi jx$ and $\sin 2\pi jx$. Furthermore, for $j \in \mathbb{N}$ let $\underline{j}$ denote its odd part: the quotient of $j$ by its highest power-of-two factor. Then for all $j$ and $k \in \mathbb{N}$, if $(\underline{j}, \underline{k})$ denotes their highest common factor and $[j, k]$ denotes their lowest common multiple:

1. $$\int_0^1 s_j(x)s_k(x)\,dx = \begin{cases} \frac{(j,k)}{[j,k]} & \text{if } j/\underline{j} = k/\underline{k} \\ 0 & \text{otherwise} \end{cases}$$

2. $$\int_0^1 c_j(x)c_k(x)\,dx = \begin{cases} (-1)^{(j+k)/2+1}\frac{(j,k)}{[j,k]} & \text{if } j/\underline{j} = k/\underline{k} \\ 0 & \text{otherwise} \end{cases}$$

## 7.33 Combinations of the polynomials $C_n^{\nu}(x)$ and Bessel functions; Integration of Gegenbauer functions with respect to the index

**7.331**

1. $$\begin{aligned} \int_1^{\infty} x^{2n+1-\nu}\,(x^2-1)^{\nu-2n-\frac{1}{2}}\,C_{2n}^{\nu-2n}\left(\frac{1}{x}\right)J_{\nu}(xy)\,dx \\ = (-1)^n 2^{2n-\nu+1}y^{-\nu+2n-1}\,[(2n)!]^{-1}\,\Gamma(2\nu-2n)\,[\Gamma(\nu-2n)]^{-1}\cos y \\ \left[y > 0, \quad 2n - \frac{1}{2} < \operatorname{Re}\nu < 2n + \frac{1}{2}\right] \qquad \text{ET II 44(10)a} \end{aligned}$$
