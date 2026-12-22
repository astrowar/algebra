# Definitions
**911** ... **8.407**

2. $$\begin{aligned} \pi\, Y_n(z) =\ & 2\, J_n(z) \ln \frac{z}{2} - \sum_{k=0}^{n-1} \frac{(n-k-1)!}{k!} \left(\frac{z}{2}\right)^{2k-n} \\ & - \sum_{k=0}^{\infty} (-1)^k \frac{1}{k!\, (k+n)!} \left(\frac{z}{2}\right)^{n+2k} [\psi(k+1) + \psi(k+n+1)] \end{aligned}$$ KU 43(10)

$$\begin{aligned} =\ & 2\, J_n(z) \left(\ln \frac{z}{2} + C\right) - \sum_{k=0}^{n-1} \frac{(n-k-1)!}{k!} \left(\frac{z}{2}\right)^{2k-n} \\ & - \left(\frac{z}{2}\right)^n \frac{1}{n!} \sum_{k=1}^{n} \frac{1}{k} - \sum_{k=1}^{\infty} \frac{(-1)^k \left(\frac{z}{2}\right)^{n+2k}}{k!\, (k+n)!} \left[\sum_{m=1}^{n+k} \frac{1}{m} + \sum_{m=1}^{k} \frac{1}{m}\right] \end{aligned}$$

$[n+1$ a natural number, $|\arg z| < \pi]$
KU 44, WA 75(3)a

**8.404**

1. $$Y_{-n}(z) = (-1)^n\, Y_n(z)$$ $[n$ is a natural number$]$ KU 41(2)
2. $$J_{-n}(z) = (-1)^n\, J_n(z)$$ $[n$ is a natural number$]$ KU 41(2)

**8.405**$^{7}$

1. $$H_\nu^{(1)}(z) = J_\nu(z) + i\, Y_\nu(z)$$ KU 44(1)
2. $$H_\nu^{(2)}(z) = J_\nu(z) - i\, Y_\nu(z)$$ KU 44(1)

In all relationships that hold for an arbitrary Bessel function $Z_\nu(z)$, that is, for the functions $J_\nu(z)$, $Y_\nu(z)$, and linear combinations of them, for example, $H_\nu^{(1)}(z)$ and $H_\nu^{(2)}(z)$, we shall write simply the letter $Z$ instead of the letters $J$, $Y$, $H^{(1)}$, and $H^{(2)}$.

**Modified Bessel functions of imaginary argument $I_\nu(z)$ and $K_\nu(z)$**

**8.406**

1. $$I_\nu(z) = e^{-\frac{\pi}{2}\nu i}\, J_\nu\left(e^{\frac{\pi}{2} i} z\right)$$ $\left[-\pi < \arg z \le \frac{\pi}{2}\right]$ WA 92
2. $$I_\nu(z) = e^{\frac{3}{2}\pi\nu i}\, J_\nu\left(e^{-\frac{3}{2}\pi i} z\right)$$ $\left[\frac{\pi}{2} < \arg z \le \pi\right]$ WA 92

For integer $\nu$,

3. $$I_n(z) = i^{-n} J_n(i z)$$ KU 46(1)

**8.407**

1.$^{8}$ $$K_\nu(z) = \frac{\pi i}{2} e^{\frac{\pi}{2}\nu i}\, H_\nu^{(1)}\left(z e^{\frac{1}{2}\pi i}\right)$$ $\left[-\pi < \arg z \le \frac{1}{2}\pi\right]$
2.$^{8}$ $$K_\nu(z) = \frac{-\pi i}{2} e^{-\frac{\pi}{2}\nu i}\, H_{-\nu}^{(2)}\left(z e^{-\frac{1}{2}\pi i}\right)$$ $\left[-\frac{1}{2}\pi < \arg z \le \pi\right]$ WA 92(8)

For the differential equation defining these functions, see **8.494**.
