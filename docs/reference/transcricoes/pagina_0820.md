# Associated Legendre functions and powers
**771** ... **7.128**

**7.125**
$$\int_{-1}^{1}\left(1-x^{2}\right)^{\frac{1}{2}m}P_{k}^{m}(x)P_{l}^{m}(x)P_{n}^{m}(x)\,dx=(-1)^{m}\pi^{-3/2}\frac{(k+m)!(l+m)!(n+m)!(s-m)!}{(k-m)!(l-m)!(n-m)!(s-k)!}$$
$$\times\frac{\Gamma\left(m+\frac{1}{2}\right)\Gamma\left(t-k+\frac{1}{2}\right)\Gamma\left(t-l+\frac{1}{2}\right)\Gamma\left(t-n+\frac{1}{2}\right)}{(s-l)!(s-n)!\Gamma\left(s+\frac{3}{2}\right)}$$
$$\left[2s=k+l+n+m\text{ and }2t=k+l-n-m\text{ are both even}\right.$$
$$\left.l\geq m,\quad m\leq k-l-m\leq n\leq k+l+m\right]$$
ET II 280(32)

**7.126**

1. $$\int_{0}^{1}P_{\nu}(x)x^{\sigma}\,dx={\frac{{\sqrt{\pi}}2^{-\sigma-1}\Gamma\left(1+\sigma\right)}{\Gamma\left(1+{\frac{1}{2}}\sigma-{\frac{1}{2}}\nu\right)\Gamma\left({\frac{1}{2}}\sigma+{\frac{1}{2}}\nu+{\frac{3}{2}}\right)}}\qquad{\bigl [}\operatorname{Re}\sigma >-1{\bigr ]}$$
EH I 171(23)

2. $$\int_{0}^{1}x^{\sigma}P_{\nu}^{m}(x)\,dx={\frac{(-1)^{m}\pi^{1/2}2^{-2m-1}\Gamma\left({\frac{1+\sigma }{2}}\right)\Gamma(1+m+\nu)}{\Gamma \left({\frac{1}{2}}+{\frac{1}{2}}m\right)\Gamma \left({\frac{3}{2}}+{\frac{\sigma }{2}}+{\frac{m}{2}}\right)\Gamma(1-m+\nu)}}$$
$$\times\,_{3}F_{2}\left({\frac{m+\nu +1}{2}},{\frac{m-\nu }{2}},{\frac{m}{2}}+1;m+1,{\frac{3+\sigma +m}{2}};1\right)$$
$$\left[\operatorname{Re}\sigma >-1;\quad m=0,1,2,\ldots\right]$$
ET II 313(2)

3. $$\int_{0}^{1}x^{\sigma}P_{\nu}^{\mu}(x)\,dx={\frac{\pi^{1/2}2^{2\mu -1}\Gamma \left({\frac{1+\sigma }{2}}\right)}{\Gamma \left({\frac{1-\mu }{2}}\right)\Gamma \left({\frac{3+\sigma -\mu }{2}}\right)}}\,_{3}F_{2}\left({\frac{\nu -\mu +1}{2}},-{\frac{\mu +\nu }{2}},1-{\frac{\mu }{2}};1-\mu ,{\frac{3+\sigma -\mu }{2}};1\right)$$
$$\left[\operatorname{Re}\sigma >-1,\quad \operatorname{Re}\mu <2\right]$$
ET II 313(3)

4. $$\int_{1}^{\infty}x^{\mu -1}Q_{\nu}(ax)\,dx=e^{\mu \pi i}\Gamma (\mu)a^{-\mu}\left(a^{2}-1\right)^{{\frac {1}{2}}\mu}Q_{\nu}^{-\mu}(a)$$
$$\left[\left|\arg(a-1)\right|<\pi ,\quad \operatorname{Re}\mu >0,\quad \operatorname{Re}(\nu -\mu )>-1\right]$$
ET II 325(26)

**7.127**
$$\int_{-1}^{1}(1+x)^{\sigma}P_{\nu}(x)\,dx={\frac {2^{\sigma +1}\left[\Gamma(\sigma +1)\right]^{2}}{\Gamma(\sigma +\nu +2)\Gamma(1+\sigma -\nu)}}\qquad{\bigl [}\operatorname{Re}\sigma >-1{\bigr ]}$$
ET II 316(15)

**7.128**

1. $$\int_{-1}^{1}(1-x)^{-{\frac {1}{2}}\mu}(1+x)^{{\frac {1}{2}}\mu -{\frac {1}{2}}}(z+x)^{\mu -{\frac {3}{2}}}P_{\nu}^{\mu}(x)\,dx$$
$$=-{\frac {\Gamma \left(\mu -{\frac {1}{2}}\right)(z-1)^{\mu -{\frac {1}{2}}}(z+1)^{-1/2}}{\pi^{1/2}e^{2\mu \pi i}\Gamma (\mu +\nu )\Gamma(\mu -\nu -1)}}$$
$$\times\left\{Q_{\nu}^{\mu}\left[\left({\frac {1+z}{2}}\right)^{1/2}\right]Q_{-\nu -1}^{\mu -1}\left[\left({\frac {1+z}{2}}\right)^{1/2}\right]+Q_{\nu}^{\mu -1}\left[\left({\frac {1+z}{2}}\right)^{1/2}\right]Q_{-\nu -1}^{\mu}\left[\left({\frac {1+z}{2}}\right)^{1/2}\right]\right\}$$
$$\left[-{\frac {1}{2}}<\operatorname{Re}\mu <1,\right.$$
$$\left.z{\text{ is in the complex plane with a cut along the interval }}(-1,1){\text{ of the real axis}}\right]$$
ET II 317(20)

2. $$\int_{-1}^{1}(1-x)^{-{\frac {1}{2}}\mu}(1+x)^{{\frac {1}{2}}\mu -{\frac {1}{2}}}(z+x)^{\mu -{\frac {1}{2}}}P_{\nu}^{\mu}(x)\,dx$$
$$={\frac {2e^{-2\mu \pi i}\Gamma \left({\frac {1}{2}}+\mu \right)}{\pi^{1/2}\Gamma(\mu -\nu )\Gamma(\mu +\nu +1)}}(z-1)^{\mu}Q_{\nu}^{\mu}\left[\left({\frac {1+z}{2}}\right)^{1/2}\right]Q_{-\nu -1}^{\mu}\left[\left({\frac {1+z}{2}}\right)^{1/2}\right]$$
$$\left[-{\frac {1}{2}}<\operatorname{Re}\mu <1,\right.$$
$$\left.z{\text{ is in the complex plane with a cut along the interval }}(-1,1){\text{ of the real axis}}\right]$$
ET II 316(18)
