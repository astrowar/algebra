# $G$ and $E$ and the elementary functions
**851** ... **7.811**

2. $$\int_0^1 x^{\rho-1}(1-x)^{\sigma-1} \, G_{pq}^{mn}\left(\alpha x \left| \begin{matrix} a_1, \ldots, a_p \\ b_1, \ldots, b_q \end{matrix} \right.\right) \, dx = \Gamma(\sigma) \, G_{p+1,q+1}^{m,n+1}\left(\alpha \left| \begin{matrix} 1-\rho, a_1, \ldots, a_p \\ b_1, \ldots, b_q, 1-\rho-\sigma \end{matrix} \right.\right)$$

where
- $(p+q) < 2(m+n)$
- $|\arg a| < (m+n-\frac{1}{2}p-\frac{1}{2}q)\pi$
- $\operatorname{Re}(\rho+b_j) > 0, \; j=1, \ldots, m$
- $\operatorname{Re} \sigma > 0$
- either

$$\begin{aligned} p+q &\le 2(m+n), \quad |\arg \alpha| \le (m+n-\frac{1}{2}\rho-\frac{1}{2}q)\pi, \\ \operatorname{Re}(\rho+b_j) &> 0; \quad j=1, \ldots, m; \quad \operatorname{Re} \sigma > 0, \\ \operatorname{Re}\left[\sum_{j=1}^p a_j - \sum_{j=1}^q b_j + (p-q)\left(\rho-\frac{1}{2}\right)\right] &> -\frac{1}{2}, \end{aligned}$$

or

$$p < q \quad (\text{or } p \le q \text{ for } |\alpha| < 1), \quad \operatorname{Re}(\rho+b_j) > 0; \quad j=1, \ldots, m; \quad \operatorname{Re} \sigma > 0$$

ET II 417(1)

3. $$\int_1^\infty x^{-\rho}(x-1)^{\sigma-1} \, G_{pq}^{mn}\left(\alpha x \left| \begin{matrix} a_1, \ldots, a_p \\ b_1, \ldots, b_q \end{matrix} \right.\right) \, dx = \Gamma(\sigma) \, G_{p+1,q+1}^{m+1,n}\left(\alpha \left| \begin{matrix} a_1, \ldots, a_p, \rho \\ \rho-\sigma, b_1, \ldots, b_q \end{matrix} \right.\right)$$

where
- $p+q < 2(m+n)$
- $|\arg \alpha| < (m+n-\frac{1}{2}p-\frac{1}{2}q)\pi$
- $\operatorname{Re}(\rho-\sigma-a_j) > -1; \quad j=1, \ldots, n$
- $\operatorname{Re} \sigma > 0$
- either

$$\begin{aligned} p+q &\le 2(m+n), \quad |\arg \alpha| \le (m+n-\frac{1}{2}p-\frac{1}{2}q)\pi, \\ \operatorname{Re}(\rho-\sigma-a_j) &> -1; \quad j=1, \ldots, n; \quad \operatorname{Re} \sigma > 0, \\ \operatorname{Re}\left[\sum_{j=1}^p a_j - \sum_{j=1}^q b_j + (q-p)\left(\rho-\sigma+\frac{1}{2}\right)\right] &> -\frac{1}{2}, \end{aligned}$$

or

$$q < p \quad (\text{or } q \le p \text{ for } |\alpha| > 1), \quad \operatorname{Re}(\rho-\sigma-a_j) > -1; \quad j=1, \ldots, n; \quad \operatorname{Re} \sigma > 0$$

ET II 417(2)

4. $$\int_0^\infty x^{\rho-1} \, G_{pq}^{mn}\left(\alpha x \left| \begin{matrix} a_1, \ldots, a_p \\ b_1, \ldots, b_q \end{matrix} \right.\right) \, dx = \frac{\prod_{j=1}^m \Gamma(b_j+\rho) \prod_{j=1}^n \Gamma(1-a_j-\rho)}{\prod_{j=m+1}^q \Gamma(1-b_j-\rho) \prod_{j=n+1}^p \Gamma(a_j+\rho)} \alpha^{-\rho}$$

$$p+q < 2(m+n), \quad |\arg \alpha| < (m+n-\frac{1}{2}p-\frac{1}{2}q)\pi, \quad -\min_{1 \le j \le m} \operatorname{Re} b_j < \operatorname{Re} \rho < 1 - \max_{1 \le j \le n} \operatorname{Re} a_j$$

ET II 418(3)a, ET I 337(14)
