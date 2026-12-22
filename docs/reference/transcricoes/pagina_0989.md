# Bessel Functions and Functions Associated with Them
**940** ... **8.530**

## 8.53 Expansion in products of Bessel functions

“Summation theorems”

**8.530** Suppose that $r > 0$, $\varrho > 0$, $\varphi > 0$, and $R = \sqrt{r^2 + \varrho^2 - 2r\varrho\cos\varphi}$; that is, suppose that $r$, $\varrho$, and $R$ are the sides of a triangle such that the angle between the sides $r$ and $\varrho$ is equal to $\varphi$. Suppose also that $\varrho < r$ and that $\psi$ is the angle opposite the side $\varrho$, so that

1. $$0 < \psi < \frac{\pi}{2}, \qquad e^{2i\psi} = \frac{r - \varrho e^{-i\varphi}}{r - \varrho e^{i\varphi}}$$

When these conditions are satisfied, we have the “summation theorem” for Bessel functions:

1. $$e^{i\nu\psi}\, Z_\nu(mR) = \sum_{k=-\infty}^{\infty} J_k(m\varrho)\, Z_{\nu+k}(mr)\, e^{ik\varphi} \qquad [m \text{ is an arbitrary complex number}]$$

WA 394(6)

For $Z_\nu = J_\nu$ and $\nu$ an integer, the restriction $\varrho < r$ is superfluous.

MO 31

**8.531** Special cases:

1. $$J_0(mR) = J_0(m\varrho)\, J_0(mr) + 2\sum_{k=1}^{\infty} J_k(m\varrho)\, J_k(mr) \cos k\varphi$$

WA 391(1)

2. $$H_0^{(1,2)}(mR) = J_0(m\varrho)\, H_0^{(1,2)}(mr) + 2\sum_{k=1}^{\infty} J_k(m\varrho)\, H_k^{(1,2)}(mr) \cos k\varphi$$

MO 31

3. $$\begin{aligned} J_0(z\sin\alpha) &= J_0^2\left(\frac{z}{2}\right) + 2\sum_{k=1}^{\infty} J_k^2\left(\frac{z}{2}\right) \cos 2k\alpha \\ &= \sqrt{\frac{2\pi}{z}} \sum_{k=0}^{\infty} \left(2k + \frac{1}{2}\right) \frac{(2k-1)!!}{2^k k!}\, J_{2k+\frac{1}{2}}(z)\, P_{2k}(\cos\alpha) \end{aligned}$$

MO 31

**8.532** The term “summation theorem” is also applied to the formula

1. $$\frac{Z_\nu(mR)}{R^\nu} = 2^\nu m^{-\nu} \Gamma(\nu) \sum_{k=0}^{\infty} (\nu+k)\, \frac{J_{\nu+k}(m\varrho)}{\varrho^\nu}\, \frac{Z_{\nu+k}(mr)}{r^\nu}\, C_k^\nu(\cos\varphi)$$

$[\nu \neq -1, -2, -3, \ldots$; the conditions on $r$, $\varrho$, $R$, $\varphi$, and $m$ are the same as in formula **8.530**; for $Z_\nu = J_\nu$ and $\nu$ an integer, formula **8.532** 1 is valid for arbitrary $r$, $\varrho$, and $\varphi$].

WA 398(4)

**8.533** Special cases:

1. $$\frac{e^{imR}}{R} = \frac{\pi i}{2\sqrt{r\varrho}} \sum_{k=0}^{\infty} (2k+1)\, J_{k+\frac{1}{2}}(m\varrho)\, H_{k+\frac{1}{2}}^{(1)}(mr)\, P_k(\cos\varphi)$$

MO 31

2. $$\frac{e^{-imR}}{R} = -\frac{\pi i}{2\sqrt{r\varrho}} \sum_{k=0}^{\infty} (2k+1)\, J_{k+\frac{1}{2}}(m\varrho)\, H_{k+\frac{1}{2}}^{(2)}(mr)\, P_k(\cos\varphi)$$

MO 31
