# Euler's Integrals of the First and Second Kinds
**902** ... **8.357**

10.* $$\begin{aligned} \gamma(a-k, x) &= (a-k-1)\,\gamma(a-k-1, x) - x^{a-k-1}e^{-x} \\ &= \frac{1}{a-k}\left[\gamma(a-k+1, x) + x^{a-k}e^{-x}\right] \end{aligned}$$

**8.357** Asymptotic representation for large values of $|x|$:

1. $$\begin{aligned} \Gamma(\alpha, x) &= x^{\alpha-1}e^{-x}\left[\sum_{m=0}^{M-1}\frac{(-1)^m\,\Gamma(1-\alpha+m)}{x^m\,\Gamma(1-\alpha)} + O\left(|x|^{-M}\right)\right] \\ &\quad\left[|x|\to\infty,\ -\frac{3\pi}{2} < \arg x < \frac{3\pi}{2},\quad M = 1, 2, \ldots\right] \end{aligned}$$ EH II 135(6), NH 37(7), LE 340(3)

**8.358** Representation as a continued fraction:

$$\Gamma(\alpha, x) = \cfrac{e^{-x}x^{\alpha}}{x + \cfrac{1-\alpha}{1 + \cfrac{1}{x + \cfrac{2-\alpha}{1 + \cfrac{2}{x + \cfrac{3-\alpha}{1 + \dots}}}}}}$$ EH II 136(13), NH 42(9)

**8.359** Relationships with other functions:

1. $$\Gamma(0, x) = -\operatorname{Ei}(-x)$$ EH II 143(1)
2. $$\Gamma\left(0, \ln\frac{1}{x}\right) = -\operatorname{li}(x)$$ EH II 143(2)
3. $$\Gamma\left(\frac{1}{2}, x^2\right) = \sqrt{\pi} - \sqrt{\pi}\,\Phi(x)$$ EH II 147(2)
4.$^{11}$ $$\gamma\left(\frac{1}{2}, x^2\right) = \sqrt{\pi}\,\Phi(x)$$ EH II 147(1)

**8.36** **The psi function** $\psi(x)$

**8.360** Definition:

1. $$\psi(x) = \frac{d}{dx}\ln\Gamma(x)$$

**8.361** Integral representations:

1.$^{8}$ $$\psi(z) = \frac{d\ln\Gamma(z)}{dz} = \int_0^\infty \left(\frac{e^{-t}}{t} - \frac{e^{-zt}}{1-e^{-t}}\right)dt \quad [\operatorname{Re} z > 0]$$ NH 183(1), WH

2. $$\psi(z) = \int_0^\infty \left\{e^{-t} - \frac{1}{(1+t)^z}\right\}\frac{dt}{t} \quad [\operatorname{Re} z > 0]$$ NH 184(7), WH

3. $$\psi(z) = \ln z - \frac{1}{2z} - 2\int_0^\infty \frac{t\,dt}{(t^2+z^2)\,(e^{2\pi t}-1)} \quad [\operatorname{Re} z > 0]$$ WH

4. $$\psi(z) = \int_0^1 \left(\frac{1}{-\ln t} - \frac{t^{z-1}}{1-t}\right)dt \quad [\operatorname{Re} z > 0]$$ WH
