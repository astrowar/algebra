# Associated Legendre functions
**769** ... **7.113**

## 7.1–7.2 Associated Legendre Functions

### 7.11 Associated Legendre functions

**7.111** $$\int_{\cos\varphi}^{1} P_{\nu}(x)\, dx = \sin\varphi\, P_{\nu}^{-1}(\cos\varphi)$$ MO 90

**7.112**

1. $$\begin{aligned} \int_{-1}^{1} P_n^m(x)\, P_k^m(x)\, dx &= 0 & [n \neq k] \\ &= \frac{2}{2n+1}\, \frac{(n+m)!}{(n-m)!} & [n = k] \end{aligned}$$

SM III 185, WH

2. $$\int_{-1}^{1} Q_n^m(x)\, P_k^m(x)\, dx = (-1)^m\, \frac{1 - (-1)^{n+k}(n+m)!}{(k-n)(k+n+1)(n-m)!}$$ EH I 171(18)

3. $$\int_{-1}^{1} P_{\nu}(x)\, P_{\sigma}(x)\, dx$$
$$= \frac{2\pi \sin \pi(\sigma-\nu) + 4 \sin(\pi\nu)\, \sin(\pi\sigma)\, [\psi(\nu+1) - \psi(\sigma+1)]}{\pi^2 (\sigma-\nu)(\sigma+\nu+1)} \qquad [\sigma+\nu+1 \neq 0]$$ EH I 170(7)
$$= \frac{\pi^2 - 2 (\sin \pi\nu)^2\, \psi'(\nu+1)}{\pi^2 \left(\nu + \frac{1}{2}\right)} \qquad [\sigma = \nu]$$ EH I 170(9)a

4. $$\int_{-1}^{1} Q_{\nu}(x)\, Q_{\sigma}(x)\, dx = \frac{[\psi(\nu+1) - \psi(\sigma+1)]\, [1 + \cos(\pi\sigma)\cos(\nu\pi)] - \frac{\pi}{2} \sin \pi(\nu-\sigma)}{(\sigma-\nu)(\sigma+\nu+1)}$$
$$[\sigma+\nu+1 \neq 0;\quad \nu,\quad \sigma \neq -1, -2, -3, \ldots]$$ EH I 170(11)
$$= \frac{\frac{1}{2}\pi^2 - \psi'(\nu+1)\, \left[1 + (\cos \nu\pi)^2\right]}{2\nu+1}$$
$$[\nu = \sigma,\quad \nu \neq -1, -2, -3, \ldots]$$ EH I 170(12)

5. $$\int_{-1}^{1} P_{\nu}(x)\, Q_{\sigma}(x)\, dx = \frac{1 - \cos \pi(\sigma-\nu) - 2\pi^{-1} \sin(\pi\nu)\, \cos(\pi\sigma)\, [\psi(\nu+1) - \psi(\sigma+1)]}{(\nu-\sigma)(\nu+\sigma+1)}$$
$$[\operatorname{Re} \nu > 0,\quad \operatorname{Re} \sigma > 0,\quad \sigma \neq \nu]$$ EH I 170(13)
$$= -\frac{\sin(2\nu\pi)\, \psi'(\nu+1)}{\pi(2\nu+1)}$$
$$[\operatorname{Re} \nu > 0,\quad \sigma = \nu]$$ EH I 171(14)

**7.113** Notation: $$A = \frac{\Gamma\left(\frac{1}{2} + \frac{\nu}{2}\right) \Gamma\left(1 + \frac{\sigma}{2}\right)}{\Gamma\left(\frac{1}{2} + \frac{\sigma}{2}\right) \Gamma\left(1 + \frac{\nu}{2}\right)}$$

1. $$\int_{0}^{1} P_{\nu}(x)\, P_{\sigma}(x)\, dx = \frac{A \sin \frac{\pi\sigma}{2} \cos \frac{\pi\nu}{2} - A^{-1} \sin \frac{\pi\nu}{2} \cos \frac{\pi\sigma}{2}}{\frac{1}{2}\pi(\sigma-\nu)(\sigma+\nu+1)}$$ EH I 171(15)
