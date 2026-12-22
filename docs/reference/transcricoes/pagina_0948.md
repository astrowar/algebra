# The incomplete gamma function
**899** ... **8.352**

2. $$\ln \Gamma(z) = z \ln z - z - \frac{1}{2} \ln z + \ln \sqrt{2\pi} + \frac{1}{2} \sum_{m=1}^{\infty} \frac{m}{(m+1)(m+2)} \sum_{n=1}^{\infty} \frac{1}{(z+n)^{m+1}}$$
$$[|\arg z| < \pi]$$
MO 9

**8.344**$^{7}$ Asymptotic expansion for large values of $|z|$:
$$\ln \Gamma(z) = z \ln z - z - \frac{1}{2} \ln z + \ln \sqrt{2\pi} + \sum_{k=1}^{n-1} \frac{B_{2k}}{2k(2k-1)z^{2k-1}} + R_n(z),$$
where
$$|R_n(z)| < \frac{|B_{2n}|}{2n(2n-1)|z|^{2n-1} \cos^{2n-1} \left( \frac{1}{2} \arg z \right)}$$
MO5
For integrals of $\ln \Gamma(x)$, see **6.44**.

**8.35 The incomplete gamma function**

**8.350** Definition:

1. $$\gamma(\alpha, x) = \int_0^x e^{-t} t^{\alpha-1} \, dt$$
$[\operatorname{Re} \alpha > 0]$
EH II 133(1), NH 1(1)

2.$^{11}$ $$\Gamma(\alpha, x) = \int_x^{\infty} e^{-t} t^{\alpha-1} \, dt$$
EH II 133(2), NH 2(2), LE 339

3.$^{*}$ $$\Gamma(z, 0) = \Gamma(z)$$

4.$^{*}$ $$\Gamma(a, \infty) = 0$$

5.$^{*}$ $$\gamma(a, 0) = 0$$

**8.351**

1. $$\gamma^*(\alpha, x) = \frac{x^{-\alpha}}{\Gamma(\alpha)} \gamma(\alpha, x)$$ is an analytic function with respect to $\alpha$ and $x$
EH II 133(5)

2. Another definition of $\Gamma(\alpha, x)$ that is also suitable for the case $\operatorname{Re} \alpha \le 0$:
$$\gamma(\alpha, x) = \frac{x^{\alpha}}{\alpha} e^{-x} \Phi(1, 1+\alpha; x) = \frac{x^{\alpha}}{\alpha} \Phi(a, 1+a; -x)$$
EH II 133(3)

3. For fixed $x$, $\Gamma(\alpha, x)$ is an entire function of $\alpha$. For non-integral $\alpha$, $\Gamma(\alpha, x)$ is a multiple-valued function of $x$ with a branch point at $x = 0$.

4. A second definition of $\Gamma(\alpha, x)$:
$$\Gamma(\alpha, x) = x^{\alpha} e^{-x} \Psi(1, 1+\alpha; x) = e^{-x} \Psi(1-\alpha, 1-\alpha; x)$$
EH II 133(4)

**8.352** Special cases:

1. $$\gamma(1+n, x) = n! \left[ 1 - e^{-x} \left( \sum_{m=0}^{n} \frac{x^m}{m!} \right) \right]$$
$[n = 0, 1, \ldots]$
EH II 136(17, 16), NH 6(11)

2. $$\Gamma(1+n, x) = n! e^{-x} \sum_{m=0}^{n} \frac{x^m}{m!}$$
$[n = 0, 1, \ldots]$
EH II 136(16, 18)
