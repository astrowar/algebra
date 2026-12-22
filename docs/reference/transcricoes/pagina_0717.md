# Bessel Functions
**668** ... **6.523**

18.$^{11}$
$$\begin{aligned}
\int_0^\infty t^{\mu-\nu+\rho+1}\, J_\mu(ct)\, J_\nu(bt)\, K_\rho(at)\, dt\\
=\frac{2^{1+\mu-\nu+\rho}a^\rho}{c^\mu b^\nu\, \Gamma(\nu-\mu-\rho)}\int_0^{\ell_1}\frac{x^{1+2\mu+2\rho}\left[(\ell_1^2-x^2)(\ell_2^2-x^2)\right]^{\nu-\mu-\rho-1}}{(c^2-x^2)^{\nu-\mu}}\,dx
\end{aligned}$$
$$\ell_1=\frac{1}{2}\left[\sqrt{(b+c)^2+a^2}-\sqrt{(b-c)^2+a^2}\right],\quad \ell_2=\frac{1}{2}\left[\sqrt{(b+c)^2+a^2}+\sqrt{(b-c)^2+a^2}\right]$$
$$[\operatorname{Re} a > |\operatorname{Im} b|,\quad c>0]$$

**6.523**
$$\int_0^\infty x\left[2\pi^{-1}K_0(ax)-Y_0(ax)\right]K_0(bx)\,dx=2\pi^{-1}\left[(a^2+b^2)^{-1}+(b^2-a^2)^{-1}\right]\ln\frac{b}{a}$$
$$[\operatorname{Re} b > |\operatorname{Im} a|,\quad \operatorname{Re}(a+b)>0]$$
ET II 145(50)

**6.524**

1.
$$\begin{aligned}
\int_0^\infty x\,J_\nu^2(ax)\,J_\nu(bx)\,Y_\nu(bx)\,dx &= 0 && \left[0<a<b,\quad \operatorname{Re}\nu>-\tfrac{1}{2}\right]\\
&= -(2\pi ab)^{-1} && \left[0<b<a,\quad \operatorname{Re}\nu>-\tfrac{1}{2}\right]
\end{aligned}$$
ET II 352(14)

2.
$$\int_0^\infty x\left[J_0(ax)\,K_0(bx)\right]^2 dx=\frac{\pi}{8ab}-\frac{1}{4ab}\arcsin\left(\frac{b^2-a^2}{b^2+a^2}\right)$$
$$[a>0,\quad b>0]$$
ET II 373(9)

**6.525** **Notation:** $\ell_1=\frac{1}{2}\left[\sqrt{(b+c)^2+a^2}-\sqrt{(b-c)^2+a^2}\right],\ \ell_2=\frac{1}{2}\left[\sqrt{(b+c)^2+a^2}+\sqrt{(b-c)^2+a^2}\right]$

1.$^{10}$
$$\int_0^\infty x^2 J_1(ax)\,K_0(bx)\,J_0(cx)\,dx=2a\left(a^2+b^2-c^2\right)\left[(a^2+b^2+c^2)^2-4a^2c^2\right]^{-\frac{3}{2}}$$
$$[c>0,\quad \operatorname{Re} b\geq |\operatorname{Im} a|,\quad \operatorname{Re} a>0]$$
ET II 15(26)

alternatively, with $a$ and $b$ interchanged
$$\int_0^\infty x^2 J_1(bx)\,K_0(ax)\,J_0(cx)\,dx=\frac{2b\left(a^2+b^2-c^2\right)}{(\ell_2^2-\ell_1^2)^3}\qquad [\operatorname{Re} a > |\operatorname{Im} b|,\quad \operatorname{Re} b>0,\quad c>0]$$

2.$^{10}$
$$\int_0^\infty x^2 I_0(ax)\,K_1(bx)\,J_0(cx)\,dx=2b\left(b^2+c^2-a^2\right)\left[(a^2+b^2+c^2)^2-4a^2b^2\right]^{-\frac{3}{2}}$$
$$[\operatorname{Re} b > |\operatorname{Re} a|,\quad c>0]$$
ET II 16(28)

3.$^{10}$
$$\int_0^\infty x^2 I_0(cx)\,K_0(bx)\,J_0(ax)\,dx=\frac{2b\left(a^2+b^2-c^2\right)}{(\ell_2^2-\ell_1^2)^3}\qquad [\operatorname{Re} a > |\operatorname{Im} b|,\quad c>0]$$

**6.526**

1.
$$\int_0^\infty x\,J_{\frac{1}{2}\nu}(ax^2)\,J_\nu(bx)\,dx=(2a)^{-1}J_{\frac{1}{2}\nu}\left(\frac{b^2}{4a}\right)$$
$$[a>0,\quad b>0,\quad \operatorname{Re}\nu>-1]$$
ET II 56(1)
