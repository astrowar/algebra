# Bessel functions and powers
**685** ... **6.578**

**6.577**

1.$^{8}$ $$\int_0^\infty x^{\nu-\mu+1+2n} J_\mu(ax)\, J_\nu(bx)\, \frac{dx}{x^2+c^2} = (-1)^n c^{\nu-\mu+2n} I_\mu(ac)\, K_\nu(bc)$$
$$[a>0,\quad b>a,\quad \operatorname{Re} c>0,\quad 2+\operatorname{Re}\mu-2n>\operatorname{Re}\nu>-1-n,\quad n\geq 0 \text{ an integer}] \quad \text{ET II 49(13)}$$

2.$^{8}$ $$\int_0^\infty x^{\mu-\nu+1+2n} J_\mu(ax)\, J_\nu(bx)\, \frac{dx}{x^2+c^2} = (-1)^n c^{\mu-\nu+2n} I_\nu(bc)\, K_\mu(ac)$$
$$[b>0,\quad a>b,\quad \operatorname{Re}\nu-2n+2>\operatorname{Re}\mu>-n-1,\quad n\geq 0 \text{ an integer}] \quad \text{ET II 49(15)}$$

**6.578**

1. $$\int_0^\infty x^{\varrho-1} J_\lambda(ax)\, J_\mu(bx)\, J_\nu(cx)\, dx = \frac{2^{\varrho-1} a^\lambda b^\mu c^{-\lambda-\mu-\varrho} \Gamma\left(\frac{\lambda+\mu+\nu+\varrho}{2}\right)}{\Gamma(\lambda+1)\,\Gamma(\mu+1)\,\Gamma\left(1-\frac{\lambda+\mu-\nu+\varrho}{2}\right)}$$
$$\times\; F_4\left(\frac{\lambda+\mu-\nu+\varrho}{2}, \frac{\lambda+\mu+\nu+\varrho}{2};\, \lambda+1, \mu+1;\, \frac{a^2}{c^2}, \frac{b^2}{c^2}\right)$$
$$\left[\operatorname{Re}(\lambda+\mu+\nu+\varrho)>0,\quad \operatorname{Re}\varrho<\frac{5}{2},\quad a>0,\quad b>0,\quad c>0,\quad c>a+b\right] \quad \text{ET II 351(9)}$$

2. $$\int_0^\infty x^{\varrho-1} J_\lambda(ax)\, J_\mu(bx)\, K_\nu(cx)\, dx$$
$$\begin{aligned} = \frac{2^{\varrho-2} a^\lambda b^\mu c^{-\varrho-\lambda-\mu}}{\Gamma(\lambda+1)\,\Gamma(\mu+1)}\, \Gamma\left(\frac{\varrho+\lambda+\mu-\nu}{2}\right) \Gamma\left(\frac{\varrho+\lambda+\mu+\nu}{2}\right) \\ \times\; F_4\left(\frac{\varrho+\lambda+\mu-\nu}{2}, \frac{\varrho+\lambda+\mu+\nu}{2};\, \lambda+1, \mu+1;\, -\frac{a^2}{c^2}, -\frac{b^2}{c^2}\right) \end{aligned}$$
$$[\operatorname{Re}(\varrho+\lambda+\mu)>|\operatorname{Re}\nu|,\quad \operatorname{Re} c>|\operatorname{Im} a|+|\operatorname{Im} b|] \quad \text{ET II 373(8)}$$

3. $$\int_0^\infty x^{\lambda-\mu-\nu+1} J_\nu(ax)\, J_\mu(bx)\, J_\lambda(cx)\, dx = 0$$
$$\left[\operatorname{Re}\lambda>-1,\quad \operatorname{Re}(\lambda-\mu-\nu)<\frac{1}{2},\quad c>b>0,\quad 0<a<c-b\right] \quad \text{ET II 53(36)}$$

4. $$\int_0^\infty x^{\lambda-\mu-\nu-1} J_\nu(ax)\, J_\mu(bx)\, J_\lambda(cx)\, dx = \frac{2^{\lambda-\mu-\nu-1} a^\nu b^\mu \Gamma(\lambda)}{c^\lambda\, \Gamma(\mu+1)\, \Gamma(\nu+1)}$$
$$\left[\operatorname{Re}\lambda>0,\quad \operatorname{Re}(\lambda-\mu-\nu)<\frac{5}{2},\quad c>b>0,\quad 0<a<c-b\right] \quad \text{ET II 53(37)}$$

5. $$\int_0^\infty x^{1+\mu} Y_\mu(ax)\, J_\nu(bx)\, J_\nu(cx)\, dx = 0 \quad [0<b<c,\quad 0<a<c-b]$$
$$\text{ET II 352(13)}$$

6.$^{11}$ $$\int_0^\infty x^{\mu+1} K_\mu(ax)\, J_\nu(bx)\, J_\nu(cx)\, dx = \frac{1}{\sqrt{2\pi}} a^\mu b^{-\mu-1} c^{-\mu-1} e^{-(\mu+\frac{1}{2})\pi i} (u^2-1)^{-\frac{1}{2}\mu-\frac{1}{4}} Q_{\nu-\frac{1}{2}}^{\mu+\frac{1}{2}}(u)$$
$$[2bcu = a^2+b^2+c^2,\quad \operatorname{Re} a>|\operatorname{Im} b|+|\operatorname{Im} c|,\quad \operatorname{Re}\nu>-1,\quad \operatorname{Re}(\mu+\nu)>-1]$$
$$\text{WA 452(2), ET II 64(12)}$$

7.$^{11}$ $$\int_0^\infty x^{\mu+1} I_\nu(ax)\, K_\mu(bx)\, J_\nu(cx)\, dx = \frac{1}{\sqrt{2\pi}} a^{-\mu-1} b^\mu c^{-\mu-1} e^{-(\mu-\frac{1}{2}\nu+\frac{1}{4})\pi i} (v^2+1)^{-\frac{1}{2}\mu-\frac{1}{4}} Q_{\nu-\frac{1}{2}}^{\mu+\frac{1}{2}}(iv),$$
$$2acv = b^2-a^2+c^2 \quad [\operatorname{Re} b>|\operatorname{Re} a|+|\operatorname{Im} c|;\quad \operatorname{Re}\nu>-1,\quad \operatorname{Re}(\mu+\nu)>-1] \quad \text{ET II 66(22)}$$
