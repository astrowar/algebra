# The theta function
**633** ... **6.161**

**6.145** $$\int_0^1 \left(\boldsymbol{K}(k') - \ln \frac{4}{k}\right) \frac{dk}{k} = \frac{1}{12} \left[24 (\ln 2)^2 - \pi^2\right]$$ BY (615.13)

**6.146** $$n^2 \int_0^1 k^n \boldsymbol{K}(k) \, dk = (n-1)^2 \int_0^1 k^{n-2} \boldsymbol{K}(k) \, dk + 1$$ BY (615.12)

**6.147** $$n \int_0^1 k^n \boldsymbol{K}(k') \, dk = (n-1) \int_0^1 k^{n-2} \boldsymbol{E}(k) \, dk$$ $$[n > 1]$$ (see **6.152**) BY (615.11)

**6.148**
1. $$\int_0^1 \boldsymbol{E}(k) \, dk = \frac{1}{2} + \boldsymbol{G}$$ BY (615.02)
2. $$\int_0^1 \boldsymbol{E}(k') \, dk = \frac{\pi^2}{8}$$ BY (615.04)
3.* $$\int_0^1 \frac{\boldsymbol{E}(k)}{1+k} \, dk = 1$$

**6.149**
1. $$\int_0^1 \left(\boldsymbol{E}(k) - \frac{\pi}{2}\right) \frac{dk}{k} = \pi \ln 2 - 2\boldsymbol{G} + 1 - \frac{\pi}{2}$$ BY (615.06)
2. $$\int_0^1 (\boldsymbol{E}(k') - 1) \frac{dk}{k} = 2 \ln 2 - 1$$ BY (615.07)
3.* $$\int_0^1 \frac{\boldsymbol{E}(k)}{1+k} \, dk = 1$$
4.* $$\int_0^1 \frac{dx}{x^3} \left(\sqrt{a-x^2} \, \boldsymbol{K}(x) - \frac{\boldsymbol{E}(x)}{\sqrt{1-x^2}} + \frac{\pi}{4} x^2\right) = -\frac{\pi}{4} \ln \left(\frac{4}{\sqrt{e}}\right)$$

**6.151** $$\int_0^1 \boldsymbol{E}(k) \frac{dk}{k'} = \frac{1}{8} \left[4 \boldsymbol{K}^2 \left(\frac{\sqrt{2}}{2}\right) + \frac{\pi^2}{\boldsymbol{K}^2 \left(\frac{\sqrt{2}}{2}\right)}\right]$$ BY (615.10)

**6.152** $$(n+2) \int_0^1 k^n \boldsymbol{E}(k') \, dk = (n+1) \int_0^1 k^n \boldsymbol{K}(k') \, dk$$ $$[n > 1]$$ (see **6.147**) BY (615.14)

**6.153**$^6$ $$\int_0^a \frac{\boldsymbol{K}(k) k \, dk}{k'^2 \sqrt{a^2-k^2}} = \frac{\pi}{4} \frac{1}{\sqrt{1-a^2}} \ln \left(\frac{1+a}{1-a}\right)$$ $$[0 < a < 1]$$ LO I 252

**6.154** $$\int_0^{\pi/2} \frac{\boldsymbol{E}(p \sin x)}{1-p^2 \sin^2 x} \sin x \, dx = \frac{\pi}{2\sqrt{1-p^2}}$$ $$[p^2 > 1]$$ FI II 489

## 6.16 The theta function

**6.161**
1. $$\int_0^\infty x^{s-1} \vartheta_2 \left(0 \mid ix^2\right) \, dx = 2^s \left(1 - 2^{-s}\right) \pi^{-\frac{s}{2}} \Gamma \left(\frac{1}{2}s\right) \zeta(s)$$ $$[\operatorname{Re} s > 2]$$ ET I 339(20)
2. $$\int_0^\infty x^{s-1} \left[\vartheta_3 \left(0 \mid ix^2\right) - 1\right] \, dx = \pi^{-\frac{s}{2}} \Gamma \left(\frac{1}{2}s\right) \zeta(s)$$ $$[\operatorname{Re} s > 2]$$ ET I 339(21)
