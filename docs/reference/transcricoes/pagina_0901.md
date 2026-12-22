# Meijer's and MacRobert's Functions (G and E)
**852** ... **7.812**

5. $$\int_0^\infty x^{\rho-1}(x+\beta)^{-\sigma}\, G_{pq}^{mn}\left(\alpha x\ \middle|\ \begin{matrix} a_1,\ldots,a_p\\ b_1,\ldots,b_q \end{matrix}\right)dx\ =\ \frac{\beta^{\rho-\sigma}}{\Gamma(\sigma)}\, G_{p+1,q+1}^{m+1,n+1}\left(\alpha\beta\ \middle|\ \begin{matrix} 1-\rho,a_1,\ldots,a_p\\ \sigma-\rho,b_1,\ldots,b_q \end{matrix}\right)$$

where

- $p+q<2(m+n)$
- $|\arg\alpha|<\left(m+n-\frac{1}{2}p-\frac{1}{2}q\right)\pi$
- $|\arg\beta|<\pi$
- $\operatorname{Re}(\rho+b_j)>0,\quad j=1,\ldots,m$
- $\operatorname{Re}(\rho-\sigma+a_j)<1,\quad j=1,\ldots,n$
- either

$$\begin{aligned} p\le q,\quad &p+q\le 2(m+n),\quad |\arg\alpha|\le \left(m+n-\tfrac{1}{2}p-\tfrac{1}{2}q\right)\pi,\quad |\arg\beta|<\pi\\ \operatorname{Re}(\rho+b_j)>0,\quad &j=1,\ldots,m,\quad \operatorname{Re}(\rho-\sigma+a_j)<1,\quad j=1,\ldots,n,\\ &\operatorname{Re}\left[\sum_{j=1}^{p}a_j-\sum_{j=1}^{q}b_j-(q-p)\left(\rho-\sigma-\frac{1}{2}\right)\right]>1, \end{aligned}$$

or

$$\begin{aligned} p\ge q,\quad &p+q\le 2(m+n),\quad |\arg\alpha|\le \left(m+n-\frac{1}{2}p-\frac{1}{2}q\right)\pi,\quad |\arg\beta|<\pi,\\ \operatorname{Re}(\rho+b_j)>0,\quad &j=1,\ldots,m,\quad \operatorname{Re}(\rho-\sigma+a_j)<1,\quad j=1,\ldots,n,\\ &\operatorname{Re}\left[\sum_{j=1}^{p}a_j-\sum_{j=1}^{q}b_j+(p-q)\left(\rho-\frac{1}{2}\right)\right]>1 \end{aligned}$$

ET II 418(4)

**7.812**

1. $$\begin{aligned} \int_0^1 x^{\beta-1}(1-x)^{\gamma-\beta-1}\, E\left(a_1,\ldots,a_p:\rho_1,\ldots,\rho_q;\frac{z}{x^m}\right)dx\\ =\Gamma(\gamma-\beta)\, m^{\beta-\gamma}\, E\left(a_1,\ldots,a_{p+m}:\rho_1,\ldots,\rho_{q+m}:z\right)\\ a_{p+k}=\frac{\beta+k-1}{m},\quad \rho_{q+k}=\frac{\gamma+k-1}{m},\quad k=1,\ldots,m\\ \left[\operatorname{Re}\gamma>\operatorname{Re}\beta>0,\quad m=1,2,\ldots\right]\quad\text{ET II 414(2)} \end{aligned}$$

2. $$\begin{aligned} \int_0^\infty x^{\rho-1}(1+x)^{-\sigma}\, E\left[a_1,\ldots,a_p:\rho_1,\ldots,\rho_q:(1+x)z\right]dx\\ =\Gamma(\rho)\, E\left(a_1,\ldots,a_p,\sigma-\rho;\rho_1,\ldots,\rho_q,\sigma;z\right)\\ \left[\operatorname{Re}\sigma>\operatorname{Re}\rho>0\right]\quad\text{ET II 415(3)} \end{aligned}$$
