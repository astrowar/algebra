# Bessel Functions and Functions Associated with Them
**942** ... **8.544**

**8.544** If $x_\nu$ and $x_\nu'$ are, respectively, the smallest positive zeros of the functions $J_\nu(z)$ and $J_\nu'(z)$ for $\nu > 0$, then $x_\nu > \nu$ and $x_\nu' > \nu$. Suppose also that $y_\nu$ is the smallest positive zero of the function $Y_\nu(z)$. Then, $x_\nu < y_\nu < x_\nu'$. WA 534, 536

Suppose that $z_{\nu,m}$ (for $m = 1, 2, 3, \ldots$) are the zeros of the function $z^{-\nu} J_\nu(z)$, numbered in order of the absolute value of their real parts. Here, we assume that $\nu \neq -1, -2, -3, \ldots$. Then, for arbitrary $z$

$$J_\nu(z) = \frac{\left(\frac{z}{2}\right)^\nu}{\Gamma(\nu + 1)} \prod_{m=1}^{\infty} \left(1 - \frac{z^2}{z_{\nu,m}^2}\right).$$ WA 550

**8.545**$^{8}$ The number of zeros of the function $z^{-\nu} J_\nu(z)$ that occur between the imaginary axis and the line on which

$$\operatorname{Re} z = \left(m + \tfrac{1}{2} \operatorname{Re} \nu + \tfrac{1}{4}\right) \pi,$$ WA 497

is exactly $m$.

**8.546** For $\nu \geq 0$, the number of zeros of the function $K_\nu(z)$ that occur in the region $\operatorname{Re} z < 0$, $|\arg z| < \pi$ is equal to the even number closest to $\nu - \frac{1}{2}$. WA 562

**8.547** Large zeros of the functions $J_\nu(z) \cos \alpha - Y_\nu(z) \sin \alpha$, where $\nu$ and $\alpha$ are real numbers, are given by the asymptotic expansion

$$\begin{aligned} x_{\nu,m} \sim \left(m + \frac{1}{2}\nu - \frac{1}{4}\right) \pi - \alpha - \frac{4\nu^2 - 1}{8 \left[\left(m + \frac{1}{2}\nu - \frac{1}{4}\right) \pi - \alpha\right]} \\ - \frac{(4\nu^2 - 1)(28\nu^2 - 31)}{384 \left[\left(m + \frac{1}{2}\nu - \frac{1}{4}\right) \pi - \alpha\right]^3} - \cdots \end{aligned}$$ KU 109(24), WA 558

**8.548** In particular, large zeros of the function $J_0(z)$ are given by the expansion

$$x_{0,m} \sim \frac{\pi}{4}(4m - 1) + \frac{1}{2\pi(4m - 1)} - \frac{31}{6\pi^3(4m - 1)^3} + \frac{3779}{15\pi^5(4m - 1)^5} - \cdots$$ KU 109(25), WA 556

This series is suitable for calculating all (except the smallest $x_{01}$) zeros of the function $J_0(z)$ correctly to at least five digits.

**8.549** To calculate the roots $x_{\nu,m}$ of the function $J_\nu(z)$ of smallest absolute value, we may use the identity

$$\sum_{m=1}^{\infty} \frac{1}{x_{\nu,m}^{16}} = \frac{429\nu^5 + 7640\nu^4 + 53752\nu^3 + 185430\nu^2 + 311387\nu + 202738}{2^{16}(\nu + 1)^8(\nu + 2)^4(\nu + 3)^2(\nu + 4)^2(\nu + 5)(\nu + 6)(\nu + 7)(\nu + 8)}.$$ KU 112(27)a, WA 554

## 8.55 Struve functions

**8.550** Definitions:

1. $$\mathbf{H}_\nu(z) = \sum_{m=0}^{\infty} (-1)^m \frac{\left(\frac{z}{2}\right)^{2m+\nu+1}}{\Gamma\left(m + \frac{3}{2}\right) \Gamma\left(\nu + m + \frac{3}{2}\right)}$$ WA 358(2)

2. $$\mathbf{L}_\nu(z) = -i e^{-i\nu \frac{\pi}{2}} \mathbf{H}_\nu\left(z e^{i \frac{\pi}{2}}\right) = \sum_{m=0}^{\infty} \frac{\left(\frac{z}{2}\right)^{2m+\nu+1}}{\Gamma\left(m + \frac{3}{2}\right) \Gamma\left(\nu + m + \frac{3}{2}\right)}$$ WA 360(11)

**8.551** Integral representations:

1. $$\mathbf{H}_\nu(z) = \frac{2 \left(\frac{z}{2}\right)^\nu}{\sqrt{\pi} \, \Gamma\left(\nu + \frac{1}{2}\right)} \int_0^1 (1 - t^2)^{\nu - \frac{1}{2}} \sin zt \, dt = \frac{2 \left(\frac{z}{2}\right)^\nu}{\sqrt{\pi} \, \Gamma\left(\nu + \frac{1}{2}\right)} \int_0^{\pi/2} \sin(z \cos \varphi) (\sin \varphi)^{2\nu} \, d\varphi$$
$$\left[\operatorname{Re} \nu > -\frac{1}{2}\right]$$ WA 358(1)
