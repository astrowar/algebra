# Bessel Functions and Functions Associated with Them
**920** ... **8.451**

## 8.45 Asymptotic expansions of Bessel functions

**8.451** For large values of $|z|$ *

1. $$
\begin{aligned}
J_{\pm\nu}(z) = \sqrt{\frac{2}{\pi z}} \Bigg\{ & \cos\left(z \mp \frac{\pi}{2}\nu - \frac{\pi}{4}\right) \left[ \sum_{k=0}^{n-1} \frac{(-1)^k}{(2z)^{2k}} \frac{\Gamma\left(\nu + 2k + \frac{1}{2}\right)}{(2k)!\,\Gamma\left(\nu - 2k + \frac{1}{2}\right)} + R_1 \right] \\
& - \sin\left(z \mp \frac{\pi}{2}\nu - \frac{\pi}{4}\right) \left[ \sum_{k=0}^{n-1} \frac{(-1)^k}{(2z)^{2k+1}} \frac{\Gamma\left(\nu + 2k + \frac{3}{2}\right)}{(2k+1)!\,\Gamma\left(\nu - 2k - \frac{1}{2}\right)} + R_2 \right] \Bigg\}
\end{aligned}
$$
$\left[|\arg z| < \pi\right]$ (see **8.339** 4) WA 222(1, 3)

2.$^{11}$ $$
\begin{aligned}
Y_{\pm\nu}(z) = \sqrt{\frac{2}{\pi z}} \Bigg\{ & \sin\left(z \mp \frac{\pi}{2}\nu - \frac{\pi}{4}\right) \left[ \sum_{k=0}^{n-1} \frac{(-1)^k}{(2z)^{2k}} \frac{\Gamma\left(\nu + 2k + \frac{1}{2}\right)}{(2k)!\,\Gamma\left(\nu - 2k + \frac{1}{2}\right)} + R_1 \right] \\
& + \cos\left(z \mp \frac{\pi}{2}\nu - \frac{\pi}{4}\right) \left[ \sum_{k=0}^{n-1} \frac{(-1)^k}{(2z)^{2k+1}} \frac{\Gamma\left(\nu + 2k + \frac{3}{2}\right)}{(2k+1)!\,\Gamma\left(\nu - 2k - \frac{1}{2}\right)} + R_2 \right] \Bigg\}
\end{aligned}
$$
$\left[|\arg z| < \pi\right]$ (see **8.339** 4) WA 222(2, 4, 5)

3.$^{11}$ $$
H_{\nu}^{(1)}(z) = \sqrt{\frac{2}{\pi z}} e^{i\left(z - \frac{\pi}{2}\nu - \frac{\pi}{4}\right)} \left[ \sum_{k=0}^{n-1} \frac{(-1)^k}{(2iz)^k} \frac{\Gamma\left(\nu + k + \frac{1}{2}\right)}{k!\,\Gamma\left(\nu - k + \frac{1}{2}\right)} + \theta_1 \frac{(-1)^n}{(2iz)^n} \frac{\Gamma\left(\nu + n + \frac{1}{2}\right)}{n!\,\Gamma\left(\nu - n + \frac{1}{2}\right)} \right]
$$
$\left[\operatorname{Re}\nu > -\frac{1}{2}, \quad |\arg z| < \pi\right]$ (see **8.339** 4) WA 221(5)

4.$^{11}$ $$
H_{\nu}^{(2)}(z) = \sqrt{\frac{2}{\pi z}} e^{-i\left(z - \frac{\pi}{2}\nu - \frac{\pi}{4}\right)} \left[ \sum_{k=0}^{n-1} \frac{1}{(2iz)^k} \frac{\Gamma\left(\nu + k + \frac{1}{2}\right)}{k!\,\Gamma\left(\nu - k + \frac{1}{2}\right)} + \theta_2 \frac{1}{(2iz)^n} \frac{\Gamma\left(\nu + n + \frac{1}{2}\right)}{n!\,\Gamma\left(\nu - n + \frac{1}{2}\right)} \right]
$$
$\left[\operatorname{Re}\nu > -\frac{1}{2}, \quad |\arg z| < \pi\right]$ (see **8.339** 4) WA 221(6)

For indices of the form $\nu = \frac{2n-1}{2}$ (where $n$ is a natural number), the series **8.451** terminate. In this case, the closed formulas **8.46** are valid for all values.

5. $$
\begin{aligned}
I_{\nu}(z) \sim \; & \frac{e^z}{\sqrt{2\pi z}} \sum_{k=0}^{\infty} \frac{(-1)^k}{(2z)^k} \frac{\Gamma\left(\nu + k + \frac{1}{2}\right)}{k!\,\Gamma\left(\nu - k + \frac{1}{2}\right)} \\
& + \frac{\exp\left[-z \pm \left(\nu + \frac{1}{2}\right)\pi i\right]}{\sqrt{2\pi z}} \sum_{k=0}^{\infty} \frac{1}{(2z)^k} \frac{\Gamma\left(\nu + k + \frac{1}{2}\right)}{k!\,\Gamma\left(\nu - k + \frac{1}{2}\right)}
\end{aligned}
$$
$\left[\text{The } + \text{ sign is taken for } -\frac{1}{2}\pi < \arg z < \frac{3}{2}\pi, \text{ the } - \text{ sign for } -\frac{3}{2}\pi < \arg z < \frac{1}{2}\pi\right]^*$ (see **8.339** 4)]
WA 226(2,3)

6.$^{11}$ $$
K_{\nu}(z) = \sqrt{\frac{\pi}{2z}} e^{-z} \left[ \sum_{k=0}^{n-1} \frac{1}{(2z)^k} \frac{\Gamma\left(\nu + k + \frac{1}{2}\right)}{k!\,\Gamma\left(\nu - k + \frac{1}{2}\right)} + \theta_3 \frac{\Gamma\left(\nu + n + \frac{1}{2}\right)}{(2z)^n n!\,\Gamma\left(\nu - n + \frac{1}{2}\right)} \right]
$$
(see **8.339** 4) WA 231, 245(9)

An estimate of the remainders of the asymptotic series in formulas **8.451**:

---

*An estimate of the remainders in formulas **8.451** is given in **8.451** 7 and **8.451** 8.

*The contradiction that this condition contains at first glance is explained by the so-called Stokes phenomenon (see Watson, G.N., *A Treatise on the Theory of Bessel Functions*, 2nd Edition, Cambridge Univ. Press, 1944, page 201).
