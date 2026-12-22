# Bessel Functions and Functions Associated with Them
**928** ... **8.479**

**8.479**

1.$^{11}$ $$\frac{1}{\sqrt{x^2-\nu^2}} > \frac{\pi}{2}\left[J_\nu^2(x) + Y_\nu^2(x)\right] \geq \frac{1}{x} \qquad \left[x \geq \nu \geq \frac{1}{2}\right]$$ MO 35

2. $$|J_n(nz)| \leq 1$$

$$\left[\left|\frac{z \exp \sqrt{1-z^2}}{1+\sqrt{1-z^2}}\right| < 1,\ \text{n a natural number}\right]$$ MO 35

**Relations between Bessel functions of the first, second, and third kinds**

**8.481** $$\begin{aligned} J_\nu(z) &= \frac{Y_{-\nu}(z) - Y_\nu(z)\cos\nu\pi}{\sin\nu\pi} = H_\nu^{(1)}(z) - i\,Y_\nu(z) \\ &= H_\nu^{(2)}(z) + i\,Y_\nu(z) = \frac{1}{2}\left(H_\nu^{(1)}(z) + H_\nu^{(2)}(z)\right) \end{aligned}$$

(cf. **8.403** 1, **8.405**) WA 89(1), JA

**8.482** $$\begin{aligned} Y_\nu(z) &= \frac{J_\nu(z)\cos\nu\pi - J_{-\nu}(z)}{\sin\nu\pi} = i\,J_\nu(z) - i\,H_\nu^{(1)}(z) \\ &= i\,H_\nu^{(2)}(z) - i\,J_\nu(z) = \frac{i}{2}\left(H_\nu^{(2)}(z) - H_\nu^{(1)}(z)\right) \end{aligned}$$

(cf. **8.403** 1, **8.405**) WA 89(3), JA

**8.483**

1. $$H_\nu^{(1)}(z) = \frac{J_{-\nu}(z) - e^{-\nu\pi i}J_\nu(z)}{i\sin\nu\pi} = \frac{Y_{-\nu}(z) - e^{-\nu\pi i}Y_\nu(z)}{\sin\nu\pi} = J_\nu(z) + i\,Y_\nu(z)$$ WA 89(5)

2. $$H_\nu^{(2)}(z) = \frac{e^{\nu\pi i}J_\nu(z) - J_{-\nu}(z)}{i\sin\nu\pi} = \frac{Y_{-\nu}(z) - e^{\nu\pi i}Y_\nu(z)}{\sin\nu\pi} = J_\nu(z) - i\,Y_\nu(z)$$

(cf. **8.405**) WA 89(6)

**8.484**

1. $$H_{-\nu}^{(1)}(z) = e^{\nu\pi i}H_\nu^{(1)}(z)$$ WA 89(7)

2. $$H_{-\nu}^{(2)}(z) = e^{-\nu\pi i}H_\nu^{(2)}(z)$$ WA 89(7)

**8.485**$^{7}$ $$K_\nu(z) = \frac{\pi}{2}\,\frac{I_{-\nu}(z) - I_\nu(z)}{\sin\nu\pi} \qquad [\nu \text{ not an integer}] \qquad (\text{see also } \mathbf{8.407})$$

WA 92(6)

**8.486** Recursion formulas for the functions $I_\nu(z)$ and $K_\nu(z)$ and their consequences:

1. $$z\,I_{\nu-1}(z) - z\,I_{\nu+1}(z) = 2\nu\,I_\nu(z)$$ WA 93(1)

2. $$I_{\nu-1}(z) + I_{\nu+1}(z) = 2\frac{d}{dz}\,I_\nu(z)$$ WA 93(2)

3. $$z\frac{d}{dz}\,I_\nu(z) + \nu\,I_\nu(z) = z\,I_{\nu-1}(z)$$ WA 93(3)

4. $$z\frac{d}{dz}\,I_\nu(z) - \nu\,I_\nu(z) = z\,I_{\nu+1}(z)$$ WA 93(4)

5. $$\left(\frac{d}{z\,dz}\right)^m \{z^\nu I_\nu(z)\} = z^{\nu-m} I_{\nu-m}(z)$$ WA 93(5)
