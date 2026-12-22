# Bessel functions and powers
**677** ... **6.564**

17. $$\int_0^\infty \frac{J_\nu(ax)}{x^{\nu-q}}\,dx = \frac{\Gamma\left(\frac{1}{2}q+\frac{1}{2}\right)}{2^{\nu-q}a^{q-\nu+1}\,\Gamma\left(\nu-\frac{1}{2}q+\frac{1}{2}\right)}\qquad \left[-1<\operatorname{Re}q<\operatorname{Re}\nu-\frac{1}{2}\right]$$

WA 428(1), KU 144(5)

18. $$\int_0^\infty \frac{Y_\nu(x)}{x^{\nu-\mu}}\,dx = \frac{\Gamma\left(\frac{1}{2}+\frac{1}{2}\mu\right)\Gamma\left(\frac{1}{2}+\frac{1}{2}\mu-\nu\right)\sin\left(\frac{1}{2}\mu-\nu\right)\pi}{2^{\nu-\mu}\pi}$$

$$\left[|\operatorname{Re}\nu|<\operatorname{Re}(1+\mu-\nu)<\frac{3}{2}\right]$$

WA 430(5)

19. $$\int_0^1 x^{2m+n+1/2}\,K_{n+1/2}(\alpha x)\,dx = \sqrt{\frac{\pi}{2}}\sum_{k=0}^{n}\frac{(n+k)!}{k!(n-k)!}\,\frac{\gamma(2m+n-k+1,\alpha)}{\alpha^{2m+n+3/2}2^k}$$

STR

**6.562**

1. $$\begin{aligned}\int_0^\infty x^\mu\,Y_\nu(bx)\,\frac{dx}{x+a} &= (2a)^\mu\pi^{-1}\left\{\sin\left[\frac{1}{2}\pi(\mu-\nu)\right]\Gamma\left[\frac{1}{2}(\mu+\nu+1)\right]\Gamma\left[\frac{1}{2}(1+\mu-\nu)\right]S_{-\mu,\nu}(ab)\right.\\ &\quad\left.-2\cos\left[\frac{1}{2}\pi(\mu-\nu)\right]\Gamma\left(1+\frac{1}{2}\mu+\frac{1}{2}\nu\right)\Gamma\left(1+\frac{1}{2}\mu-\frac{1}{2}\nu\right)S_{-\mu-1,\nu}(ab)\right\}\end{aligned}$$

$$\left[b>0,\quad |\arg a|<\pi,\quad \operatorname{Re}(\mu\pm\nu)>-1,\quad \operatorname{Re}\mu<\frac{3}{2}\right]$$

ET II 98(8)

2. $$\int_0^\infty \frac{x^\nu\,J_\nu(ax)}{x+k}\,dx = \frac{\pi k^\nu}{2\cos\nu\pi}\left[\mathbf{H}_{-\nu}(ak)-Y_{-\nu}(ak)\right]\qquad \left[-\frac{1}{2}<\operatorname{Re}\nu<\frac{3}{2},\quad a>0,\quad |\arg k|<\pi\right]$$

WA 479(7)

3. $$\begin{aligned}\int_0^\infty x^\mu\,K_\nu(bx)\,\frac{dx}{x+a} &= 2^{\mu-2}\,\Gamma\left[\frac{1}{2}(\mu+\nu)\right]\Gamma\left[\frac{1}{2}(\mu-\nu)\right]b^{-\mu}\,{}_1F_2\left(1;1-\frac{\mu+\nu}{2},1-\frac{\mu-\nu}{2};\frac{a^2b^2}{4}\right)\\ &\quad -2^{\mu-3}\,\Gamma\left[\frac{1}{2}(\mu-\nu-1)\right]\Gamma\left[\frac{1}{2}(\mu+\nu-1)\right]ab^{1-\mu}\,{}_1F_2\left(1;\frac{3-\mu-\nu}{2},\frac{3-\mu+\nu}{2};\frac{a^2b^2}{4}\right)\\ &\quad -\pi a^\mu\operatorname{cosec}[\pi(\mu-\nu)]\left\{K_\nu(ab)+\pi\cos(\mu\pi)\operatorname{cosec}[\pi(\nu+\mu)]I_\nu(ab)\right\}\end{aligned}$$

$$\left[\operatorname{Re}b>0,\quad |\arg a|<\pi,\quad \operatorname{Re}\mu>|\operatorname{Re}\nu|-1\right]$$

ET II 127(4)

**6.563**

1. $$\begin{aligned}\int_0^\infty x^{\varrho-1}\,J_\nu(bx)\,\frac{dx}{(x+a)^{1+\mu}} &= \frac{\pi a^{\varrho-\mu-1}}{\sin[(\varrho+\nu-\mu)\pi]\,\Gamma(\mu+1)}\\ &\quad\times\left\{\sum_{m=0}^\infty \frac{(-1)^m\left(\frac{1}{2}ab\right)^{\nu+2m}\Gamma(\varrho+\nu+2m)}{m!\,\Gamma(\nu+m+1)\,\Gamma(\varrho+\nu-\mu+2m)}\right.\\ &\quad\quad\left.-\sum_{m=0}^\infty \frac{\left(\frac{1}{2}ab\right)^{\mu+1-\varrho+m}\Gamma(\mu+m+1)}{m!\,\Gamma\left[\frac{1}{2}(\mu+\nu-\varrho+m+3)\right]}\,\frac{\sin\left[\frac{1}{2}(\varrho+\nu-\mu-m)\pi\right]}{\Gamma\left[\frac{1}{2}(\mu-\nu-\varrho+m+3)\right]}\right\}\end{aligned}$$

$$\left[b>0,\quad |\arg a|<\pi,\quad \operatorname{Re}(\varrho+\nu)>0,\quad \operatorname{Re}(\varrho-\mu)<\frac{5}{2}\right]$$

ET II 23(10), WA 479

**6.564**

1. $$\int_0^\infty x^{\nu+1}\,J_\nu(bx)\,\frac{dx}{\sqrt{x^2+a^2}} = \sqrt{\frac{2}{\pi b}}\,a^{\nu+\frac{1}{2}}\,K_{\nu+\frac{1}{2}}(ab)\qquad \left[\operatorname{Re}a>0,\quad b>0,\quad -1<\operatorname{Re}\nu<\frac{1}{2}\right]$$

ET II 23(15)
