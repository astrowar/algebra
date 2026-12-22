# Elliptic Integrals and Functions
**632** ... **6.121**

This and similar formulas can be obtained from formulas **6.111–6.113** by means of the substitution $x = \arcsin t$.

**6.12 Forms containing $E(x,k)$**

**6.121** $$\int_0^{\pi/2} E(x,k)\,\frac{\sin x \cos x}{1-k^2\sin^2 x}\,dx = \frac{1}{2k^2}\left\{\left(1+k'^2\right)\boldsymbol{K}(k) - (2+\ln k')\,\boldsymbol{E}(k)\right\}$$ BI (350)(4)

**6.122** $$\int_0^{\pi/2} E(x,k)\,\frac{dx}{\sqrt{1-k^2\sin^2 x}} = \frac{1}{2}\left\{\boldsymbol{E}(k)\,\boldsymbol{K}(k) - \ln k'\right\}$$ BI (350)(10), BY (630.02)

**6.123** $$\begin{aligned}\int_0^{\pi/2} E(x,k)\,\frac{\sin x \cos x}{1-k^2\sin^2 t\,\sin^2 x}\cdot\frac{dx}{\sqrt{1-k^2\sin^2 x}}\\ = -\frac{1}{k^2\sin t\cos t}\left[\boldsymbol{E}(k)\arctan\left(k'\tan t\right) - \frac{\pi}{2}\,E(t,k) + \frac{\pi}{2}\cot t\left(1-\sqrt{1-k^2\sin^2 t}\right)\right]\end{aligned}$$ BI (350)(13)

**6.124** $$\begin{aligned}\int_u^v E(x,k)\,\frac{dx}{\sqrt{\left(\sin^2 x - \sin^2 u\right)\left(\sin^2 v - \sin^2 x\right)}} &= \frac{1}{2\cos u\sin v}\,\boldsymbol{E}(k)\,\boldsymbol{K}\left(\sqrt{1-\frac{tg^2 u}{tg^2 v}}\right)\\ &\quad + \frac{k^2\sin v}{2\cos u}\,\boldsymbol{K}\left(\sqrt{1-\frac{\sin^2 2u}{\sin^2 2v}}\right)\\ &\quad \left[k^2 = 1-\cot^2 u\cot^2 v\right]\end{aligned}$$ BI (351)(10)

**6.13 Integration of elliptic integrals with respect to the modulus**

**6.131** $$\int_0^1 F(x,k)\,k\,dk = \frac{1-\cos x}{\sin x} = \tan\frac{x}{2}$$ BY (616.03)

**6.132** $$\int_0^1 E(x,k)\,k\,dk = \frac{\sin^2 x + 1-\cos x}{3\sin x}$$ BY (616.04)

**6.133** $$\int_0^1 \Pi\left(x,r^2,k\right)k\,dk = \tan\frac{x}{2} - r\ln\sqrt{\frac{1+r\sin x}{1-r\sin x}} - r^2\,\Pi\left(x,r^2,0\right)$$ BY (616.05)

**6.14–6.15 Complete elliptic integrals**

**6.141**

1. $$\int_0^1 \boldsymbol{K}(k)\,dk = 2G$$ FI II 755
2. $$\int_0^1 \boldsymbol{K}(k')\,dk = \frac{\pi^2}{4}$$ BY (615.03)

**6.142** $$\int_0^1 \left(\boldsymbol{K}(k) - \frac{\pi}{2}\right)\frac{dk}{k} = \pi\ln 2 - 2G$$ BY (615.05)

**6.143**$^{7}$ $$\int_0^1 \boldsymbol{K}(k)\,\frac{dk}{k'} = \boldsymbol{K}^2\left(\frac{\sqrt{2}}{2}\right) = \frac{1}{16\pi}\,\Gamma^4\left(\frac{1}{4}\right)$$ BY (615.08)

**6.144** $$\int_0^1 \boldsymbol{K}(k)\,\frac{dk}{1+k} = \frac{\pi^2}{8}$$ BY (615.09)
