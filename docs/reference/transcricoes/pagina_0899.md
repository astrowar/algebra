# Meijer's and MacRobert's Functions ($G$ and $E$)
**850** ... **7.774**

2. $$\begin{aligned} \int_{c-i\infty}^{c+i\infty} &\left[ D_\nu(x)\, D_{-\nu-1}(iy) + D_\nu(-x)\, D_{-\nu-1}(iy) \right] \frac{t^{-\nu-1}\, d\nu}{\sin(-\nu\pi)} \\ &= \frac{2\pi i}{\left( \frac{\pi}{2} \right)^{1/2}} \left( 1+t^2 \right)^{-\frac{1}{2}} \exp\left[ \frac{1}{4}\, \frac{1-t^2}{1+t^2}\, (x^2+y^2) + i\, \frac{txy}{1+t^2} \right] \\ &\qquad \left[ -1 < c < 0, \quad |\arg t| < \frac{1}{2}\pi \right] \qquad \text{EH II 126(11)} \end{aligned}$$

7.774 $$\begin{aligned} \int_{c-i\infty}^{c+i\infty} &D_\nu\left[ k^{\frac{1}{2}} (1+i)\xi \right] D_{-\nu-1}\left[ k^{\frac{1}{2}} (1+i)\eta \right] \Gamma\left( -\frac{1}{2}\nu \right) \Gamma\left( \frac{1}{2} + \frac{1}{2}\nu \right) d\nu = 2^{1/2}\pi^2\, H_0^{(2)}\left[ \frac{1}{2} k \left( \xi^2+\eta^2 \right) \right] \\ &\qquad \left[ -1 < c < 0, \quad \operatorname{Re} ik \ge 0 \right] \qquad \text{EH II 125(9)} \end{aligned}$$

## 7.8 Meijer's and MacRobert's Functions ($G$ and $E$)

### 7.81 Combinations of the functions $G$ and $E$ and the elementary functions

**7.811**

1. $$\begin{aligned} \int_0^\infty &G_{p,q}^{m,n}\left( \eta x \left| \begin{matrix} a_1, \ldots, a_p \\ b_1, \ldots, b_q \end{matrix} \right. \right) G_{\sigma,\tau}^{\mu,\nu}\left( \omega x \left| \begin{matrix} c_1, \ldots, c_\sigma \\ d, \ldots, d_\tau \end{matrix} \right. \right) dx \\ &= \frac{1}{\eta}\, G_{q+\sigma,\, p+\tau}^{n+\mu,\, m+\nu}\left( \frac{\omega}{\eta} \left| \begin{matrix} -b_1, \ldots, -b_m, c_1, \ldots, c_\sigma, -b_{m+1}, \ldots, -b_q \\ -a_1, \ldots, -a_n, d_1, \ldots, d_\tau, -a_{n+1}, \ldots, -a_p \end{matrix} \right. \right) \end{aligned}$$

subject to the following constraints

- $m, n, p, q, \mu, \nu, \sigma, \tau$ are integers;
- $1 \le n \le p < q < p + \tau - \sigma$
- $\frac{1}{2}p + \frac{1}{2}q - n < m \le q, \quad 0 \le \nu \le \sigma, \quad \frac{1}{2}\sigma + \frac{1}{2}\tau - \nu < \mu \le \tau$
- $\operatorname{Re}(b_j + d_k) > -1 \qquad (j = 1, \ldots, m;\, k = 1, \ldots, \mu)$
- $\operatorname{Re}(a_j + c_k) < 1 \qquad (j = 1, \ldots, n;\, k = 1, \ldots, \tau)$
- $\omega \ne 0, \quad \eta \ne 0, \quad |\arg \eta| < \left( m + n - \frac{1}{2}p - \frac{1}{2}q \right) \pi, \quad |\arg \omega| < \left( \mu + \nu - \frac{1}{2}\sigma - \frac{1}{2}\tau \right) \pi$
- The following must not be integers:
$$\begin{aligned} b_j - b_k \quad &(j = 1, \ldots, m;\, k = 1, \ldots, m;\, j \ne k), \\ a_j - a_k \quad &(j = 1, \ldots, n;\, k = 1, \ldots, n;\, j \ne k), \\ d_j - d_k \quad &(j = 1, \ldots, \mu;\, k = 1, \ldots, \mu;\, j \ne k), \\ a_j + d_k \quad &(j = 1, \ldots, n;\, k = 1, \ldots, n); \end{aligned}$$
- The following must not be positive integers:
$$\begin{aligned} a_j - b_k \quad &(j = 1, \ldots, n;\, k = 1, \ldots, m) \\ c_j - d_k \quad &(j = 1, \ldots, \nu;\, k = 1, \ldots, \mu) \end{aligned}$$

Formula **7.811** 1 also holds for four sets of restrictions. See C. S. Meijer, Neue Integraldarstellungen für Whittakersche Funktionen, Nederl. Akad. Wetensch. Proc. **44** (1941), 82–92.
ET II 422(14)

Hereafter, $G_{p,q}^{m,n}$ will be written as $G_{pq}^{mn}$, and commas will only be inserted in entries like $G_{p+1,q+1}^{m,n+1}$, where their omission could cause ambiguity.
