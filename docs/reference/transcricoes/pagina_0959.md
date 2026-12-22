# Bessel Functions and Functions Associated with Them
**910** ... **8.391**

3. $$\sum_{k=0}^{\infty} \mathrm{B}(x, y+k) = \mathrm{B}(x-1, y)$$ WH

4. $$\mathrm{B}(x, x) = 2^{1-2x} \mathrm{B}\left(\frac{1}{2}, x\right)$$ (see also **8.380** 9 and **8.382** 3)

FI II 784

5. $$\mathrm{B}(x, x) \mathrm{B}\left(x+\frac{1}{2}, x+\frac{1}{2}\right) = \frac{\pi}{2^{4x-1} x}$$ WH

6. $$\frac{1}{\mathrm{B}(n, m)} = m \binom{n+m-1}{n-1} = n \binom{n+m-1}{m-1}$$ [m and n are natural numbers]

For a connection with the psi function, see **4.253** 1.

**8.39 The incomplete beta function $\mathrm{B}_x(p, q)$**

**8.391**$^7$ $$\mathrm{B}_x(p, q) = \int_0^x t^{p-1} (1-t)^{q-1} \, dt = \frac{x^p}{p} \, {}_2F_1(p, 1-q; p+1; x)$$ ET I 373

**8.392** $$I_x(p, q) = \frac{\mathrm{B}_x(p, q)}{\mathrm{B}(p, q)}$$ ET II 429

**8.4–8.5 Bessel Functions and Functions Associated with Them**

**8.40 Definitions**

**8.401** Bessel functions $Z_\nu(z)$ are solutions of the differential equation

$$\frac{d^2 Z_\nu}{dz^2} + \frac{1}{z} \frac{d Z_\nu}{dz} + \left(1 - \frac{\nu^2}{z^2}\right) Z_\nu = 0$$ KU 37(1)

Special types of Bessel functions are what are called Bessel functions of the first kind $J_\nu(z)$, Bessel functions of the second kind $Y_\nu(z)$ (also called Neumann functions and often written $N_\nu(z)$), and Bessel functions of the third kind $H_\nu^{(1)}(z)$ and $H_\nu^{(2)}(z)$ (also called Hankel's functions).

**8.402** $$J_\nu(z) = \frac{z^\nu}{2^\nu} \sum_{k=0}^{\infty} (-1)^k \frac{z^{2k}}{2^{2k} k! \, \Gamma(\nu + k + 1)}$$ $[|\arg z| < \pi]$ KU 55(1)

**8.403**

1. $$Y_\nu(z) = \frac{1}{\sin \nu\pi} \left[\cos \nu\pi \, J_\nu(z) - J_{-\nu}(z)\right]$$ [for non-integer $\nu$, $|\arg z| < \pi$]

KU 41(3)
