# Combinations of Bessel, trigonometric, and exponential functions and powers
**743** ... **6.752**

1. $$\int_0^\infty e^{-\frac{1}{2}ax} \sin(bx)\, I_0\left(\frac{1}{2}ax\right) dx = \frac{1}{\sqrt{2b}}\, \frac{1}{\sqrt{b^2+a^2}}\, \sqrt{b+\sqrt{b^2+a^2}}$$
$$[\operatorname{Re} a > 0,\quad b>0]$$ ET I 105(44)

2. $$\int_0^\infty e^{-\frac{1}{2}ax} \cos(bx)\, I_0\left(\frac{1}{2}ax\right) dx = \frac{a}{\sqrt{2b}}\, \frac{1}{\sqrt{a^2+b^2}\,\sqrt{b+\sqrt{a^2+b^2}}}$$
$$[\operatorname{Re} a > 0,\quad b>0]$$ ET I 48(38)

3.$^{10}$ $$\int_0^\infty e^{-bx} \cos(ax)\, J_0(cx)\, dx = \frac{\left[\sqrt{(b^2+c^2-a^2)^2+4a^2b^2} + b^2+c^2-a^2\right]^{1/2}}{\sqrt{2}\,\sqrt{(b^2+c^2-a^2)^2+4a^2b^2}}$$
$$[c>0]$$ ET II 11(46)

alternatively, with $a$ and $b$ interchanged,

$$\int_0^\infty e^{-ax} \cos(bx)\, J_0(cx)\, dx = \frac{\sqrt{\ell_2^2-b^2}}{\ell_2^2-\ell_1^2}$$
$$[c>0]$$

**6.752**

1.$^{10}$ $$\int_0^\infty e^{-ax} J_0(bx) \sin(cx)\, \frac{dx}{x} = \arcsin\left(\frac{2c}{\sqrt{a^2+(c+b)^2}+\sqrt{a^2+(c-b)^2}}\right) = \arcsin\left(\frac{c}{\ell_2}\right)$$
$$[\operatorname{Re} a > |\operatorname{Im} b|,\quad c>0]$$ ET I 101(17)

2.$^{10}$ $$\int_0^\infty e^{-ax} J_1(cx) \sin(bx)\, \frac{dx}{x} = \frac{b}{c}(1-r) = \frac{b-\sqrt{b^2-\ell_1^2}}{c},$$
$$\left[b^2 = \frac{c^2}{1-r^2} - \frac{a^2}{r^2},\quad c>0\right]$$ ET II 19(15)

**Notation**: For integrals 6.752 3–6.752 5 we define the auxiliary functions

$$\ell_1(a) \equiv \ell_1(a,\rho,z) = \frac{1}{2}\left[\sqrt{(a+\rho)^2+z^2} - \sqrt{(a-\rho)^2+z^2}\right]$$
$$\ell_2(a) \equiv \ell_2(a,\rho,z) = \frac{1}{2}\left[\sqrt{(a+\rho)^2+z^2} + \sqrt{(a-\rho)^2+z^2}\right]$$

when $a \ge 0$, $\rho \ge 0$, and $z \ge 0$.

3.$^{10}$ $$\begin{aligned} \sqrt{\frac{\pi}{2}} \int_0^\infty e^{-zx} J_{\nu+1/2}(ax) J_{\nu+1}(\rho x) \sqrt{x}\, dx \\ = a^{-\nu-3/2} \rho^{-\nu-1} \frac{\ell_1^{2\nu+2}}{\sqrt{\rho^2-\ell_1^2}}\, \frac{a\left(\rho^2-\ell_1^2\right)}{\ell_1\left(\ell_2^2-\ell_1^2\right)} \\ = a^{\nu+1/2} \frac{\rho^{\nu+1}}{\ell_2^{2\nu+2}}\, \frac{\sqrt{\ell_2^2-a^2}}{\ell_2^2-\ell_1^2} \end{aligned}$$
$$[\operatorname{Re} z > |\operatorname{Im} a| + |\operatorname{Im} \rho|]$$
