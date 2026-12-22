# Series of Bessel functions
**933** ... **8.511**

2. $$u'' + \left(\frac{1}{z} \mp 2i\right) u' - \left(\frac{\nu^2}{z^2} \pm \frac{i}{z}\right) u = 0 \qquad u = e^{\pm iz}\, Z_\nu(z) \qquad \text{JA}$$

3. $$u'' + \frac{1}{z} u' + s e^{i\alpha} u = 0 \qquad u = Z_0\left(\sqrt{s}\, z e^{\frac{i}{2}\alpha}\right) \qquad \text{JA}$$

4. $$u'' + \left(s e^{i\alpha} + \frac{1}{4z^2}\right) u = 0 \qquad u = \sqrt{z}\, Z_0\left(\sqrt{s}\, z e^{\frac{i}{2}\alpha}\right) \qquad \text{JA}$$

**8.496**

1. $$\frac{d^2}{dz^2}\left(z^4 \frac{d^2 u}{dz^2}\right) - z^2 u = 0 \qquad u = \frac{1}{z}\left\{Z_2\left(2\sqrt{z}\right) + \overline{Z_2\left(2i\sqrt{z}\right)}\right\} \qquad \text{WA 122(7)}$$

2. $$\frac{d^2}{dz^2}\left(z^{\frac{16}{5}} \frac{d^2 u}{dz^2}\right) - z^{\frac{8}{5}} u = 0 \qquad u = z^{-7/10}\left\{Z_{\frac{5}{6}}\left(\frac{5}{3} z^{\frac{3}{5}}\right) + \overline{Z_{\frac{5}{6}}\left(\frac{5}{3} i z^{\frac{3}{5}}\right)}\right\} \qquad \text{WA 122(8)}$$

3. $$\frac{d^2}{dz^2}\left(z^{12} \frac{d^2 u}{dz^2}\right) - z^6 u = 0 \qquad u = z^{-4}\left\{Z_{10}\left(2 z^{-1/2}\right) + \overline{Z_{10}\left(2 i z^{-1/2}\right)}\right\} \qquad \text{WA 122(9)}$$

4. $$\begin{aligned}
\frac{d^4 u}{dz^4} + \frac{2}{z}\frac{d^3 u}{dz^3} - \frac{2\nu^2 + 1}{z^2}\frac{d^2 u}{dz^2} + \frac{2\nu^2 + 1}{z^3}\frac{du}{dz} + \left(\frac{\nu^4 - 4\nu^2}{z^4} - 1\right) u &= 0,\\
u &= A_1 J_\nu(z) + A_2 Y_\nu(z) + A_3 I_\nu(z) + A_4 K_\nu(z), \quad \text{where } A_1,\ A_2,\ A_3,\ A_4 \text{ are constants} \qquad \text{MO 29}
\end{aligned}$$

**8.51–8.52 Series of Bessel functions**

**8.511** Generating functions for Bessel functions:

1. $$\exp \frac{1}{2}\left(t - \frac{1}{t}\right) z = J_0(z) + \sum_{k=1}^{\infty} \left[t^k + (-t)^{-k}\right] J_k(z) = \sum_{k=-\infty}^{\infty} J_k(z) t^k$$
$$[\,|z| < |t|\,] \qquad \text{KU 119(12)}$$

2. $$\exp\left(t - \frac{1}{t}\right) z = \left\{\sum_{k=-\infty}^{\infty} t^k J_k(z)\right\}\left\{\sum_{m=-\infty}^{\infty} t^m J_m(z)\right\} \qquad \text{WA 40}$$

3. $$\exp(\pm i z \sin\varphi) = J_0(z) + 2\sum_{k=1}^{\infty} J_{2k}(z) \cos 2k\varphi \pm 2i \sum_{k=0}^{\infty} J_{2k+1}(z) \sin(2k+1)\varphi \qquad \text{KU 120(13)}$$

4. $$\begin{aligned}
\exp(i z \cos\varphi) &= \sqrt{\frac{\pi}{2z}} \sum_{k=0}^{\infty} (2k+1) i^k J_{k+\frac{1}{2}}(z)\, P_k(\cos\varphi) \qquad \text{WA 401(1)}\\
&= \sum_{k=-\infty}^{\infty} i^k J_k(z) e^{ik\varphi} \qquad \text{MO 27}\\
&= J_0(z) + 2\sum_{k=1}^{\infty} i^k J_k(z) \cos k\varphi \qquad \text{MO 27}
\end{aligned}$$
