# Hyperbolic Functions
**388** ... **3.555**

4. $$\int_0^\infty e^{-\beta x} \left(\frac{1}{x} - \coth x\right) dx = \psi\left(\frac{\beta}{2}\right) - \ln\frac{\beta}{2} + \frac{1}{\beta} \qquad [\operatorname{Re}\beta > 0]$$ ET I 163(11)

5. $$\int_0^\infty \left\{-\frac{\sinh qx}{\sinh\frac{x}{2}} + 2qe^{-x}\right\} \frac{dx}{x} = 2\ln\Gamma\left(q + \frac{1}{2}\right) + \ln\cos\pi q - \ln\pi$$
$$\left[q^2 < \frac{1}{2}\right]$$ WH

6. $$\int_0^\infty x^{\mu-1} e^{-\beta x} (\coth x - 1)\, dx = 2^{1-\mu} \Gamma(\mu) \zeta\left(\mu, \frac{\beta}{2} + 1\right)$$
$$[\operatorname{Re}\beta > 0;\quad \operatorname{Re}\mu > 1]$$ ET I 164(22)

**3.555**

1. $$\int_0^\infty \frac{\sinh^2 ax}{1 - e^{px}} \cdot \frac{dx}{x} = \frac{1}{4} \ln\left(\frac{p}{2a\pi} \sin\frac{2a\pi}{p}\right) \qquad [0 < 2|a| < p] \qquad (\text{cf. } \mathbf{3.545}\ 2)$$
BI (93)(15)

2. $$\int_0^\infty \frac{\sinh^2 ax}{e^x + 1} \cdot \frac{dx}{x} = -\frac{1}{4} \ln(a\pi \cot a\pi) \qquad \left[a < \frac{1}{2}\right] \qquad (\text{cf. } \mathbf{3.545}\ 1)$$ BI (93)(9)

**3.556**

1. $$\int_{-\infty}^\infty x\frac{1 - e^{px}}{\sinh x}\, dx = -\frac{\pi^2}{2} \tan^2\frac{p\pi}{2} \qquad [p < 1] \qquad (\text{cf. } \mathbf{4.255}\ 3)$$ BI (101)(4)

2. $$\int_0^\infty \frac{1 - e^{-px}}{\sinh x} \cdot \frac{1 - e^{-(p+1)x}}{x}\, dx = 2p\ln 2 \qquad [p > -1]$$ BI (95)(8)

**3.557**

1. $$\begin{aligned} \int_0^\infty \frac{e^{-px} - e^{-qx}}{\cosh x - \cos\frac{m}{n}\pi} \cdot \frac{dx}{x} &= 2\operatorname{cosec}\left(\frac{m}{n}\pi\right) \sum_{k=1}^{n-1} (-1)^{k-1} \sin\left(\frac{km}{n}\pi\right) \ln\frac{\Gamma\left(\frac{n+q+k}{2n}\right)\Gamma\left(\frac{p+k}{2n}\right)}{\Gamma\left(\frac{n+p+k}{2n}\right)\Gamma\left(\frac{q+k}{2n}\right)} \qquad [m+n \text{ odd}] \\ &= 2\operatorname{cosec}\left(\frac{m}{n}\pi\right) \sum_{k=1}^{\frac{n-1}{2}} (-1)^{k-1} \sin\left(\frac{km}{n}\pi\right) \ln\frac{\Gamma\left(\frac{n+q-k}{n}\right)\Gamma\left(\frac{p+k}{n}\right)}{\Gamma\left(\frac{n+p-k}{n}\right)\Gamma\left(\frac{q+k}{n}\right)} \qquad [m+n \text{ even}] \\ &\qquad [p > -1,\quad q > -1] \end{aligned}$$ BI (96)(1)

2. $$\begin{aligned} \int_0^\infty \frac{(1 - e^{-x})^2}{\cosh x + \cos\frac{m}{n}\pi} \cdot \frac{dx}{x} &= 2\operatorname{cosec}\left(\frac{m}{n}\pi\right) \sum_{k=1}^{n-1} (-1)^{k-1} \sin\left(\frac{km}{n}\pi\right) \times \ln\frac{\left[\Gamma\left(\frac{n+k+1}{2n}\right)\right]^2 \Gamma\left(\frac{k+2}{2n}\right)\Gamma\left(\frac{k}{2n}\right)}{\left[\Gamma\left(\frac{k+1}{2n}\right)\right]^2 \Gamma\left(\frac{n+k}{2n}\right)\Gamma\left(\frac{n+k+2}{2n}\right)} \qquad [m+n \text{ odd}] \\ &= 2\operatorname{cosec}\left(\frac{m}{n}\pi\right) \sum_{k=1}^{\frac{n-1}{2}} (-1)^{k-1} \sin\left(\frac{km}{n}\pi\right) \times \ln\frac{\left[\Gamma\left(\frac{n-k+1}{n}\right)\right]^2 \Gamma\left(\frac{k+2}{n}\right)\Gamma\left(\frac{k}{n}\right)}{\left[\Gamma\left(\frac{k+1}{n}\right)\right]^2 \Gamma\left(\frac{n-k}{n}\right)\Gamma\left(\frac{n-k+2}{n}\right)} \qquad [m+n \text{ even}] \end{aligned}$$ BI (96)(2)
