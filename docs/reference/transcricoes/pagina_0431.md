# Hyperbolic Functions
**382** ... **3.534**

4.$^{11}$ $$\begin{aligned} \int_0^\infty x^{2m+1} \frac{\sinh x \, dx}{(\cosh x - \cos 2a\pi)^2} &= 2(2m+1)! \operatorname{cosec} 2a\pi \sum_{k=1}^\infty \frac{\sin 2ka\pi}{k^{2m+1}} \qquad \left[0 < a < 1,\quad a \ne \tfrac{1}{2}\right] \\ &= 2(2m+1) \left(2^{2m-1} - 1\right) \pi^{2m} |B_{2m}| \qquad \left[a = \tfrac{1}{2}\right] \end{aligned}$$

BI (88)(14)

**3.534**

1. $$\int_0^1 \sqrt{1-x^2} \cosh ax \, dx = \frac{\pi}{2a} I_1(a)$$ WA 94(9)

2. $$\int_0^1 \frac{\cosh ax}{\sqrt{1-x^2}} \, dx = \frac{\pi}{2} I_0(a)$$ WA 94(9)

**3.535** $$\int_0^1 \frac{x}{\sqrt{\cosh 2a - \cosh 2ax}} \cdot \frac{dx}{\sinh ax} = \frac{\pi}{2\sqrt{2} a^2} \cdot \frac{\arcsin(\tanh a)}{\sinh a} \qquad [a > 0]$$ BI (80)(11)

**3.536**

1.$^{11}$ $$\int_0^\infty \frac{x^2}{\cosh^2 x} \, dx = \frac{\pi^2}{12}$$ BI (98)(7)

2. $$\int_0^\infty \frac{x^2 \tanh x^2}{\cosh^2 x} \, dx = \frac{\sqrt{\pi}}{2} \sum_{k=0}^\infty \frac{(-1)^k}{\sqrt{2k+1}}$$ BI (98)(8)

3. $$\begin{aligned} \int_0^\infty \sinh(\nu \operatorname{arcsinh} x) \frac{x^{\mu-1}}{\sqrt{1+x^2}} \, dx &= \frac{\sin \frac{\mu\pi}{2} \sin \frac{\nu\pi}{2}}{2^\mu \pi} \Gamma(\mu) \Gamma\left(\frac{1-\mu-\nu}{2}\right) \times \Gamma\left(\frac{1-\mu+\nu}{2}\right) \\ &\quad \left[-1 < \operatorname{Re} \mu < 1 - |\operatorname{Re} \nu|\right] \end{aligned}$$ ET I 324(14)

4. $$\begin{aligned} \int_0^\infty \cosh(\nu \operatorname{arccosh} x) \frac{x^{\mu-1}}{\sqrt{1+x^2}} \, dx &= \frac{\cos \frac{\mu\pi}{2} \cos \frac{\nu\pi}{2}}{2^\mu \pi} \Gamma(\mu) \Gamma\left(\frac{1-\mu-\nu}{2}\right) \times \Gamma\left(\frac{1-\mu+\nu}{2}\right) \\ &\quad \left[0 < \operatorname{Re} \mu < 1 - |\operatorname{Re} \nu|\right] \end{aligned}$$ ET I 324(15)

**3.54 Combinations of hyperbolic functions and exponentials**

**3.541**

1. $$\int_0^\infty e^{-\mu x} \sinh^\nu \beta x \, dx = \frac{1}{2^{\nu+1} \beta} \operatorname{B}\left(\frac{\mu}{2\beta} - \frac{\nu}{2}, \nu + 1\right) \qquad [\operatorname{Re} \beta > 0,\quad \operatorname{Re} \nu > -1, \operatorname{Re} \mu > \operatorname{Re} \beta\nu]$$

EH I 11(25), ET I 163(5)

2. $$\int_0^\infty e^{-\mu x} \frac{\sinh \beta x}{\sinh bx} \, dx = \frac{1}{2b} \left[ \psi\left(\frac{1}{2} + \frac{\mu+\beta}{2b}\right) - \psi\left(\frac{1}{2} + \frac{\mu-\beta}{2b}\right) \right]$$

$$[\operatorname{Re}(\mu + b \pm \beta) > 0]$$ EH I 16(14)a

3. $$\int_{-\infty}^\infty e^{-\mu x} \frac{\sinh \mu x}{\sinh \beta x} \, dx = \frac{\pi}{2\beta} \tan \frac{\mu\pi}{\beta} \qquad [\operatorname{Re} \beta > 2|\operatorname{Re} \mu|]$$ BI (18)(6)

4. $$\int_0^\infty e^{-x} \frac{\sinh ax}{\sinh x} \, dx = \frac{1}{a} - \frac{\pi}{2} \cot \frac{a\pi}{2} \qquad [0 < a < 2]$$ BI (4)(3)

5. $$\int_0^\infty \frac{e^{-px} \, dx}{(\cosh px)^{2q+1}} = \frac{2^{2q-2}}{p} \operatorname{B}(q,q) - \frac{1}{2qp} \qquad [p > 0,\quad q > 0]$$ LI (27)(19)
