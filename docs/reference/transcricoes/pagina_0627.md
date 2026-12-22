# Logarithmic Functions
**578** ... **4.365**

2. $$\begin{aligned}
\int_0^\infty e^{-\mu x} \ln(x+a+b) \left( \frac{1}{x+a} + \frac{1}{x+b} \right) dx
&= (1+\ln a \ln b) \ln(a+b) + e^{-(a+b)\mu} \{\operatorname{Ei}(-a\mu) \operatorname{Ei}(-b\mu)\} \\
&\quad + (1-\ln(ab)) \operatorname{Ei}[-(a+b)\mu] \\
&\quad [a>0,\quad b>0,\quad \operatorname{Re}\mu>0] \quad \text{BI (354)(12)}
\end{aligned}$$

**4.365** $$\int_0^\infty \left[ e^{-x} - \frac{x}{(1+x)^{p+1} \ln(1+x)} \right] \frac{dx}{x} = \ln p \quad [p>0] \quad \text{BI (354)(15)}$$

**4.366**

1. $$\int_0^\infty e^{-\mu x} \ln\left(1+\frac{x^2}{a^2}\right) \frac{dx}{x} = [\operatorname{ci}(a\mu)]^2 + [\operatorname{si}(a\mu)]^2 \quad [\operatorname{Re}\mu>0] \quad \text{NT 32(11)a}$$

2. $$\int_0^\infty e^{-\mu x} \ln\left|1-\frac{x^2}{a^2}\right| \frac{dx}{x} = \operatorname{Ei}(a\mu) \operatorname{Ei}(-a\mu) \quad [\operatorname{Re}\mu>0] \quad \text{ME 18}$$

3. $$\begin{aligned}
\int_0^\infty x e^{-\mu x^2} \ln\left|\frac{1+x^2}{1-x^2}\right| dx &= \frac{1}{\mu} [\cosh\mu \sinh(i\mu) - \sinh\mu \cosh(i\mu)] \\
&\quad [\operatorname{Re}\mu>0]; \quad (\text{cf. } \mathbf{4.339}) \quad \text{MI 27}
\end{aligned}$$

**4.367** $$\int_0^\infty x e^{-\mu x^2} \ln \frac{x+\sqrt{x^2+2\beta}}{\sqrt{2\beta}} \, dx = \frac{e^{\beta\mu}}{4\mu} K_0(\beta\mu) \quad [|\operatorname{arg}\beta|<\pi,\quad \operatorname{Re}\mu>0] \quad \text{ET I 149(19)}$$

**4.368** $$\begin{aligned}
\int_0^{2u} e^{-\mu x^2} \ln \frac{x^2(4u^2-x^2)}{u^4} \frac{dx}{\sqrt{4u^2-x^2}} &= \frac{\pi}{2} e^{-2u^2\mu} \left[ \frac{\pi}{2} Y_0(2iu^2\mu) - (C-\ln 2) J_0(2iu^2\mu) \right] \\
&\quad [\operatorname{Re}\mu>0] \quad \text{ET I 149(21)a}
\end{aligned}$$

**4.369**

1. $$\int_0^\infty x^{\nu-1} e^{-\mu x} [\psi(\nu)-\ln x] \, dx = \frac{\Gamma(\nu) \ln\mu}{\mu^\nu} \quad [\operatorname{Re}\nu>0] \quad \text{ET I 149(12)}$$

2. $$\begin{aligned}
\int_0^\infty x^n e^{-\mu x} \left\{ [\ln x - \tfrac{1}{2}\psi(n+1)]^2 - \tfrac{1}{2}\psi'(n+1) \right\} dx &= \frac{n!}{\mu^{n+1}} \left\{ \left[ \ln\mu - \tfrac{1}{2}\psi(n+1) \right]^2 + \tfrac{1}{2}\psi'(n+1) \right\} \\
&\quad [\operatorname{Re}\mu>0] \quad \text{MI 26}
\end{aligned}$$

**4.37 Combinations of logarithms and hyperbolic functions**

**4.371**

1. $$\int_0^\infty \frac{\ln x}{\cosh x} \, dx = \pi \ln \left[ \frac{\sqrt{2\pi} \, \Gamma\left(\frac{3}{4}\right)}{\Gamma\left(\frac{1}{4}\right)} \right] \quad \text{LI (260)(1)a}$$

2. $$\int_0^\infty \frac{\ln x \, dx}{\cosh x + \cos t} = \frac{\pi}{\sin t} \ln \frac{(2\pi)^{t/\pi} \Gamma\left( \frac{\pi+t}{2\pi} \right)}{\Gamma\left( \frac{\pi-t}{2\pi} \right)} \quad [t^2<\pi^2] \quad \text{BI (257)(7)a}$$
