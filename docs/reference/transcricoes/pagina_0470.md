# Trigonometric functions: complicated arguments
**421** ... **3.716**

12.$^{8}$
$$\begin{aligned}
\int_0^{\pi/2} \sin \left(z \cos x\right) \cos ax\, dx &= \cos \frac{a\pi}{2} s_{0,a}(z) = \frac{\pi}{4} \operatorname{cosec} \frac{a\pi}{2} \left[\mathbf{J}_a(z) - \mathbf{J}_{-a}(z)\right] \\
&= -\frac{\pi}{4} \sec \frac{a\pi}{4} \left[\mathbf{E}_a(z) + \mathbf{E}_{-a}(z)\right] \\
&= \cos \frac{a\pi}{2} \sum_{k=1}^{\infty} \frac{(-1)^{k-1} z^{2k-1}}{(1^2 - a^2)(3^2 - a^2) \dots [(2k-1)^2 - a^2]} \\
&\quad [a > 0]
\end{aligned}$$
WA 339

13. $$\int_0^{\pi} \sin \left(z \cos x\right) \cos nx\, dx = \frac{1}{2} \int_{-\pi}^{\pi} \sin \left(z \cos x\right) \cos nx\, dx = \pi \sin \frac{n\pi}{2} J_n(z)$$
GW (334)(55b)

14. $$\int_0^{\pi/2} \sin \left(z \cos x\right) \cos [(2n+1)x]\, dx = (-1)^n \frac{\pi}{2} J_{2n+1}(z)$$
WA 30(8)

15.$^{11}$ $$\int_0^{\pi/2} \sin \left(a \cos x\right) \tan x\, dx = \operatorname{si}(a) + \frac{\pi}{2}$$
$$[a > 0]$$
BI (43)(17)

16. $$\int_0^{\pi/2} \sin \left(z \cos x\right) \sin^{2\nu} x\, dx = \frac{\sqrt{\pi}}{2} \left(\frac{2}{z}\right)^{\nu} \Gamma\left(\nu + \frac{1}{2}\right) \mathbf{H}_{\nu}(z)$$
$$\left[\operatorname{Re} \nu > -\frac{1}{2}\right]$$
WA 358(1)

17.$^{7}$
$$\begin{aligned}
\int_0^{\pi/2} \cos \left(z \cos x\right) \cos ax\, dx &= -a \sin \frac{a\pi}{2} s_{-1,a}(z) \\
&= \frac{\pi}{4} \sec \frac{a\pi}{2} \left[\mathbf{J}_a(z) + \mathbf{J}_{-a}(z)\right] = \frac{\pi}{4} \operatorname{cosec} \frac{a\pi}{2} \left[\mathbf{E}_a(z) - \mathbf{E}_{-a}(z)\right] \\
&= -a \sin \frac{a\pi}{2} \left\{ -\frac{1}{a^2} + \sum_{k=1}^{\infty} \frac{(-1)^{k-1} z^{2k}}{a^2 (2^2 - a^2)(4^2 - a^2) \dots [(2k)^2 - a^2]} \right\} \\
&\quad [a > 0]
\end{aligned}$$
WA 339

18. $$\int_0^{\pi} \cos \left(z \cos x\right) \cos nx\, dx = \frac{1}{2} \int_{-\pi}^{\pi} \cos \left(z \cos x\right) \cos nx\, dx = \pi \cos \frac{n\pi}{2} J_n(z)$$
GW (334)(56b)

19. $$\int_0^{\pi/2} \cos \left(z \cos x\right) \cos 2nx\, dx = (-1)^n \cdot \frac{\pi}{2} J_{2n}(z)$$
WA 30(9)

20. $$\int_0^{\pi/2} \cos \left(z \cos x\right) \sin^{2\nu} x\, dx = \frac{\sqrt{\pi}}{2} \left(\frac{2}{z}\right)^{\nu} \Gamma\left(\nu + \frac{1}{2}\right) J_{\nu}(z)$$
$$\left[\operatorname{Re} \nu > -\frac{1}{2}\right]$$
WA 35, WH

21. $$\int_0^{\pi} \cos \left(z \cos x\right) \sin^{2\mu} x\, dx = \sqrt{\pi} \left(\frac{2}{z}\right)^{\mu} \Gamma\left(\mu + \frac{1}{2}\right) J_{\mu}(z)$$
$$\left[\operatorname{Re} \mu > -\frac{1}{2}\right]$$
WH

**3.716**

1. $$\int_0^{\pi/2} \sin \left(a \tan x\right)\, dx = \frac{1}{2} \left[e^{-a} \overline{\operatorname{Ei}}(a) - e^a \operatorname{Ei}(-a)\right]$$
$$[a > 0] \quad (\text{cf. } \mathbf{3.723}\ 1)$$
BI (43)(1)

2. $$\int_0^{\pi/2} \cos \left(a \tan x\right)\, dx = \frac{\pi}{2} e^{-a}$$
$$[a \ge 0]$$
BI (43)(2)
