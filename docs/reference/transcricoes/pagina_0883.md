# Confluent Hypergeometric Functions
**834** ... **7.665**

5. $$\int_0^\infty x\, W_{-\frac{1}{2}\nu,\mu}\left(\frac{ia}{x}\right) W_{-\frac{1}{2}\nu,\mu}\left(-\frac{ia}{x}\right) J_\nu(xy)\, dx$$
$$= 4ay^{-1}\left[\Gamma\left(\frac{1}{2}+\mu+\frac{1}{2}\nu\right)\Gamma\left(\frac{1}{2}-\mu+\frac{1}{2}\nu\right)\right]^{-1} K_\mu\left[(2iay)^{\frac{1}{2}}\right] K_\mu\left[(-2iay)^{\frac{1}{2}}\right]$$
$$\left[y>0,\quad \operatorname{Re}a>0,\quad |\operatorname{Re}\mu|<\frac{1}{2},\quad \operatorname{Re}\nu>-1\right] \quad \text{ET II 87(28)}$$

**7.665**

1. $$\int_0^\infty x^{-\frac{1}{2}} J_\nu\left(ax^{\frac{1}{2}}\right) K_{\frac{1}{2}\nu-\mu}\left(\frac{1}{2}x\right) M_{k,\mu}(x)\, dx$$
$$= \frac{\Gamma(2\mu+1)}{a\,\Gamma\left(k+\frac{1}{2}\nu+1\right)}\, W_{\frac{1}{2}(k-\mu),\,\frac{1}{2}k-\frac{1}{4}\nu}\left(\frac{a^2}{2}\right) M_{\frac{1}{2}(k+\mu),\,\frac{1}{2}k+\frac{1}{4}\nu}\left(\frac{a^2}{2}\right)$$
$$\left[a>0,\quad \operatorname{Re}k>-\frac{1}{4},\quad \operatorname{Re}\mu>-\frac{1}{2},\quad \operatorname{Re}\nu>-1\right] \quad \text{ET II 405(18)}$$

2. $$\int_0^\infty x^{\frac{1}{2}c+\frac{1}{2}c'-1}\,\Psi(a,c;x)\; {}_1F_1(a';c';-x)\; J_{c+c'-2}\left[2(xy)^{\frac{1}{2}}\right] dx$$
$$= \frac{\Gamma(c')}{\Gamma(a+a')}\, y^{\frac{1}{2}c+\frac{1}{2}c'-1}\,\Psi(c'-a',\,c+c'-a-a';\,y)\; {}_1F_1(a';a+a';-y)$$
$$\left[\operatorname{Re}c'>0,\quad 1<\operatorname{Re}(c+c')<2\operatorname{Re}(a+a')+\frac{1}{2}\right] \quad \text{EH I 287(23)}$$

**7.666** $$\int_0^\infty x^{\frac{1}{2}c-\frac{1}{2}}\; {}_1F_1\left(a;c;-2x^{\frac{1}{2}}\right)\; \Psi\left(a,c;2x^{\frac{1}{2}}\right)\; J_{c-1}\left[2(xy)^{\frac{1}{2}}\right] dx$$
$$= 2^{-c}\frac{\Gamma(c)}{\Gamma(a)}\, y^{a-\frac{1}{2}c-\frac{1}{2}}\left[1+(1+y)^{\frac{1}{2}}\right]^{c-2a}(1+y)^{-\frac{1}{2}}$$
$$\left[\operatorname{Re}c>2,\quad \operatorname{Re}(c-2a)<\frac{1}{2}\right] \quad \text{EH I 285(13)}$$

**7.67 Combinations of confluent hypergeometric functions, Bessel functions, exponentials, and powers**

**7.671**

1. $$\int_0^\infty x^{k-\frac{3}{2}}\exp\left[-\frac{1}{2}(a+1)x\right] K_\nu\left(\frac{1}{2}ax\right) M_{k,\nu}(x)\, dx$$
$$= \frac{\pi^{\frac{1}{2}}\,\Gamma(k)\,\Gamma(k+2\nu)}{a^{k+\nu}\,\Gamma\left(k+\nu+\frac{1}{2}\right)}\; {}_2F_1(k,\,k+2\nu;\,2\nu+1;\,-a^{-1})$$
$$\left[\operatorname{Re}a>0,\quad \operatorname{Re}k>0,\quad \operatorname{Re}(k+2\nu)>0\right] \quad \text{ET II 405(17)}$$

2. $$\int_0^\infty x^{-k-\frac{3}{2}}\exp\left[-\frac{1}{2}(a-1)x\right] K_\mu\left(\frac{1}{2}ax\right) W_{k,\mu}(x)\, dx$$
$$= \frac{\pi\,\Gamma(-k)\,\Gamma(2\mu-k)\,\Gamma(-2\mu-k)}{\Gamma\left(\frac{1}{2}-k\right)\Gamma\left(\frac{1}{2}+\mu-k\right)\Gamma\left(\frac{1}{2}-\mu-k\right)}\, 2^{2k+1}a^{k-\nu}\; {}_2F_1(-k,\,2\mu-k;\,-2k;\,1-a^{-1})$$
$$\left[\operatorname{Re}a>0,\quad \operatorname{Re}k<2\operatorname{Re}\mu<-\operatorname{Re}k\right] \quad \text{ET II 408(36)}$$
