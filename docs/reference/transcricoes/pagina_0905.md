# Meijer's and MacRobert's Functions ($G$ and $E$)
**856** ... **7.824**

**7.824**

1. $$\begin{aligned} \int_0^\infty x^{1/2}\, \mathbf{H}_\nu(xy)\, G_{pq}^{mn}\left(\lambda x^2 \;\middle|\; \begin{matrix} a_1, \ldots, a_p \\ b_1, \ldots, b_q \end{matrix}\right) dx \\ = (2\lambda y)^{-1/2}\, G_{q+1,p+3}^{n+1,m+1}\left(\frac{y^2}{4\lambda} \;\middle|\; \begin{matrix} l, \frac{1}{2} - b_1, \ldots, \frac{1}{2} - b_q \\ l, \frac{1}{2} - a_1, \ldots, \frac{1}{2} - a_p, h, k \end{matrix}\right) \end{aligned}$$
$$h = \frac{1}{4} + \frac{\nu}{2}, \quad k = \frac{1}{4} - \frac{\nu}{2}, \quad l = \frac{3}{4} + \frac{\nu}{2}$$
$$\left[p + q < 2(m+n), \quad |\arg \lambda| < \left(m + n - \tfrac{1}{2}p - \tfrac{1}{2}q\right)\pi, \quad y > 0,\right.$$
$$\left.\operatorname{Re} a_j < \min\left(1, \tfrac{3}{4} - \tfrac{1}{2}\nu\right), \quad j = 1, \ldots, n, \quad \operatorname{Re}(2b_j + \nu) > -\frac{5}{2}, \quad j = 1, \ldots, m\right]$$

ET II 172(47)

2. $$\begin{aligned} \int_0^\infty x^{-\rho}\, \mathbf{H}_\nu\left(2\sqrt{x}\right) G_{pq}^{mn}\left(\alpha x \;\middle|\; \begin{matrix} a_1, \ldots, a_p \\ b_1, \ldots, b_q \end{matrix}\right) dx \\ = G_{p+3,q+1}^{m+1,n+1}\left(\alpha \;\middle|\; \begin{matrix} \rho - \frac{1}{2} - \frac{1}{2}\nu, a_1, \ldots, a_p, \rho + \frac{1}{2}\nu, \rho - \frac{1}{2}\nu \\ \rho - \frac{1}{2} - \frac{1}{2}\nu, b_1, \ldots, b_q \end{matrix}\right) \end{aligned}$$
$$\left[p + q < 2(m+n), \quad |\arg \alpha| < \left(m + n - \tfrac{1}{2}p - \tfrac{1}{2}q\right)\pi,\right.$$
$$\left.\max\left(-\frac{3}{4}, \operatorname{Re}\frac{\nu - 1}{2}\right) + \max_{1 \le j \le n} \operatorname{Re} a_j < \operatorname{Re} \rho < \min_{1 \le j \le m} \operatorname{Re} b_j + \tfrac{1}{2}\operatorname{Re} \nu + \frac{3}{2}\right]$$

ET II 421(12)

**7.83 Combinations of the functions $G$ and $E$ and other special functions**

**7.831** $$\begin{aligned} \int_1^\infty x^{-\rho}(x-1)^{\sigma-1}\, F(k + \sigma - \rho, \lambda + \sigma - \rho; \sigma; 1-x)\, G_{pq}^{mn}\left(\alpha x \;\middle|\; \begin{matrix} a_1, \ldots, a_p \\ b_1, \ldots, b_q \end{matrix}\right) dx \\ = \Gamma(\sigma)\, G_{p+2,q+2}^{m+2,n}\left(\alpha \;\middle|\; \begin{matrix} a_1, \ldots, a_p, k + \lambda + \sigma - \rho, \rho \\ k, \lambda, b_1, \ldots, b_q \end{matrix}\right) \end{aligned}$$

where

ET II 421(13)

- $\operatorname{Re}\left[\sum_{j=1}^{p} a_j - \sum_{j=1}^{q} b_j + (q-p)\left(k + \frac{1}{2}\right)\right] > -\frac{1}{2}$
- $\operatorname{Re}\left[\sum_{j=1}^{p} a_j - \sum_{j=1}^{q} b_j + (q-p)\left(\lambda + \frac{1}{2}\right)\right] > -\frac{1}{2}$
- either

$$\begin{aligned} p + q < 2(m+n), \quad |\arg \alpha| < \left(m + n - \tfrac{1}{2}p - \tfrac{1}{2}q\right)\pi, \\ \operatorname{Re} \sigma > 0, \quad \operatorname{Re} k \ge \operatorname{Re} \lambda > \operatorname{Re} a_j - 1, \quad j = 1, \ldots, n, \end{aligned}$$
