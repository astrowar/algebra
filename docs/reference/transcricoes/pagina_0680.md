# 6–7 Definite Integrals of Special Functions
**631** ... **6.11**

## 6.1 Elliptic Integrals and Functions

Notation: $k' = \sqrt{1 - k^2}$ (cf. 8.1).

### 6.11 Forms containing $F(x,k)$

**6.111** $$\int_0^{\pi/2} F(x,k) \cot x \, dx = \frac{\pi}{4} \mathbf{K}(k') + \frac{1}{2} \ln k \, \mathbf{K}(k)$$ BI (350)(1)

**6.112**

1. $$\int_0^{\pi/2} F(x,k) \frac{\sin x \cos x}{1 + k \sin^2 x} \, dx = \frac{1}{4k} \mathbf{K}(k) \ln \frac{(1+k)\sqrt{k}}{2} + \frac{\pi}{16k} \mathbf{K}(k')$$ BI (350)(6)

2. $$\int_0^{\pi/2} F(x,k) \frac{\sin x \cos x}{1 - k \sin^2 x} \, dx = \frac{1}{4k} \mathbf{K}(k) \ln \frac{2}{(1-k)\sqrt{k}} - \frac{\pi}{16k} \mathbf{K}(k')$$ BI (350)(7)

3. $$\int_0^{\pi/2} F(x,k) \frac{\sin x \cos x}{1 - k^2 \sin^2 x} \, dx = -\frac{1}{2k^2} \ln k' \, \mathbf{K}(k)$$ BI (350)(2)a, BY(802.12)a

**6.113**

1. $$\int_0^{\pi/2} F(x,k') \frac{\sin x \cos x \, dx}{\cos^2 x + k \sin^2 x} = \frac{1}{4(1-k)} \ln \frac{2}{(1+k)\sqrt{k}} \, \mathbf{K}(k')$$ BI (350)(5)

2. $$\begin{aligned} \int_0^{\pi/2} F(x,k) \frac{\sin x \cos x}{1 - k^2 \sin^2 t \sin^2 x} \cdot \frac{dx}{\sqrt{1 - k^2 \sin^2 x}} \\ = -\frac{1}{k^2 \sin t \cos t} \left[ \mathbf{K}(k) \arctan(k' \tan t) - \frac{\pi}{2} F(t,k) \right] \end{aligned}$$ BI (350)(12)

**6.114** $$\int_u^v F(x,k) \frac{dx}{\sqrt{(\sin^2 x - \sin^2 u)(\sin^2 v - \sin^2 x)}} = \frac{1}{2 \cos u \sin v} \mathbf{K}(k) \mathbf{K}\left(\sqrt{1 - \tan^2 u \cot^2 v}\right)$$
$$[k^2 = 1 - \cot^2 u \cdot \cot^2 v]$$ BI (351)(9)

**6.115** $$\int_0^1 F(\arcsin x, k) \frac{x \, dx}{1 + k x^2} = \frac{1}{4k} \mathbf{K}(k) \ln \frac{(1+k)\sqrt{k}}{2} + \frac{\pi}{16k} \mathbf{K}(k')$$
(cf. **6.112** 2) BI (466)(1)

631
