# Elliptic Integrals and Functions
**862** ... **8.117**

**Trigonometric series**

**8.117** For $small$ values of $k$ and $\varphi$, we may use the series

1. $$F(\varphi,k) = \frac{2}{\pi}\boldsymbol{K}\varphi - \sin\varphi\cos\varphi\left(a_0 + \frac{2}{3}a_1\sin^2\varphi + \frac{2\cdot4}{3\cdot5}a_2\sin^4\varphi + \ldots\right), \quad \text{where}$$

$$a_0 = \frac{2}{\pi}\boldsymbol{K} - 1; \quad a_n = a_{n-1} - \left[\frac{(2n-1)!!}{2^n n!}\right]^2 k^{2n} \qquad \text{ZH 10(19)}$$

2. $$E(\varphi,k) = \frac{2}{\pi}\boldsymbol{E}\varphi + \sin\varphi\cos\varphi\left(b_0 + \frac{2}{3}b_1\sin^2\varphi + \frac{2\cdot4}{3\cdot5}b_2\sin^4\varphi + \ldots\right), \quad \text{where}$$

$$b_0 = 1 - \frac{2}{\pi}\boldsymbol{E}, \quad b_n = b_{n-1} - \left[\frac{(2n-1)!!}{2^n n!}\right]^2 \frac{k^{2n}}{2n-1} \qquad \text{ZH 27(86)}$$

**8.118** For $k$ close to $1$, we may use the series

1. $$F(\varphi,k) = \frac{2}{\pi}\boldsymbol{K}'\ln\tan\left(\frac{\varphi}{2} + \frac{\pi}{4}\right) - \frac{\tan\varphi}{\cos\varphi}\left(a_0' - \frac{2}{3}a_1'\tan^2\varphi + \frac{2\cdot4}{3\cdot5}a_2'\tan^4\varphi - \ldots\right), \quad \text{where}$$

$$a_0' = \frac{2}{\pi}\boldsymbol{K}' - 1; \quad a_n' = a_{n-1} - \left[\frac{(2n-1)!!}{2^n n!}\right]^2 k'^{2n} \qquad \text{ZH 10(23)}$$

2. $$\begin{aligned}E(\varphi,k) = \frac{2}{\pi}\left(\boldsymbol{K}' - \boldsymbol{E}'\right)\ln\tan\left(\frac{\varphi}{2} + \frac{\pi}{2}\right)\\ + \frac{\tan\varphi}{\cos\varphi}\left(b_1' - \frac{2}{3}b_2'\tan^2\varphi + \frac{2\cdot4}{3\cdot5}b_3'\tan^4\varphi - \ldots\right) + \frac{1}{\sin\varphi}\left[1 - \cos\varphi\sqrt{1 - k^2\sin\varphi}\right],\end{aligned}$$

where

$$b_0' = \frac{2}{\pi}\left(\boldsymbol{K}' - \boldsymbol{E}'\right), \quad b_n' = b_{n-1}' - \left[\frac{(2n-3)!!}{2^{n-1}(n-1)!}\right]^2\left(\frac{2n-1}{2n}\right)k'^{2n} \qquad \text{ZH 27(90)}$$

For the expansion of complete elliptic integrals in Legendre polynomials, see **8.928**.

**8.119** Representation in the form of an infinite product:

1. $$\boldsymbol{K}(k) = \frac{\pi}{2}\prod_{n=1}^{\infty}(1 + k_n), \quad \text{where}$$

$$k_n = \frac{1 - \sqrt{1 - k_{n-1}^2}}{1 + \sqrt{1 - k_{n-1}^2}}; \quad k_0 = k \qquad \text{FI II 166}$$

See also **8.197**.
