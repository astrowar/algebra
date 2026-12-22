# Sines and cosines of multiple angles and functions of the argument
**163** ... **2.535**

**2.534**

1. $$\int \frac{\cos px + i \sin px}{\sin nx}\, dx = -2 \int \frac{z^{p+n-1}}{1 - z^{2n}}\, dz \qquad [z = \cos x + i \sin x]$$ Pe (374)

2. $$\int \frac{\cos px + i \sin px}{\cos nx}\, dx = -2i \int \frac{z^{p+n-1}}{1 - z^{2n}}\, dz \qquad [z = \cos x + i \sin x]$$ Pe (373)

**2.535**

1. $$\int \sin^p x \sin ax\, dx = \frac{1}{p+a} \left\{ -\sin^p x \cos ax + p \int \sin^{p-1} x \cos(a-1)x\, dx \right\}$$ GU (332)(5a)

2. $$\int \sin^p x \sin(2n+1)x\, dx$$
$$\begin{aligned} = (2n+1) \left\{ \int \sin^{p+1} x\, dx + \sum_{k=1}^{n} (-1)^k \frac{[(2n+1)^2 - 1^2]\, [(2n+1)^2 - 3^2]\, \dots\, [(2n+1)^2 - (2k-1)^2]}{(2k+1)!} \right. \\ \left. \times \int \sin^{2k+p+1} x\, dx \right\} \end{aligned}$$ TI (299)

$$\begin{aligned} = \frac{\Gamma(p+1)}{\Gamma\left(\frac{p+3}{2} + n\right)} \left\{ \sum_{k=0}^{n-1} \left[ \frac{(-1)^{k-1}\, \Gamma\left(\frac{p+1}{2} + n - 2k\right)}{2^{2k+1}\, \Gamma(p - 2k + 1)} \sin^{p-2k} x \cos(2n - 2k + 1)x \right. \\ \left. + (-1)^k \frac{\Gamma\left(\frac{p-1}{2} + n - 2k\right)}{2^{2k+2}\, \Gamma(p - 2k)} \sin^{p-2k-1} x \sin(2n - 2k)x \right] \\ \left. + \frac{(-1)^n\, \Gamma\left(\frac{p+3}{2} - n\right)}{2^{2n}\, \Gamma(p - 2n + 1)} \int \sin^{p-2n+1} x\, dx \right\} \end{aligned}$$ GU (332)(5c)
