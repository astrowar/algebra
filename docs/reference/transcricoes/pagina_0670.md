# Elliptic integrals
**621** ... **5.124**

**5.12 Elliptic integrals**

**5.121** $$\int_0^x \frac{F(x,k)\,dx}{\sqrt{1-k^2\sin^2 x}} = \frac{[F(x,k)]^2}{2} \qquad \left[0 < x \le \frac{\pi}{2}\right]$$ BY (630.01)

**5.122**$^{11}$ $$\int_0^x E(x,k)\sqrt{1-k^2\sin^2 x}\,dx = \frac{[E(x,k)]^2}{2}$$ BY (630.32)

**5.123**

1. $$\int_0^x F(x,k)\sin x\,dx = -\cos x\,F(x,k) + \frac{1}{k}\arcsin(k\sin x)$$ BY (630.11)

2. $$\int_0^x F(x,k)\cos x\,dx = \sin x\,F(x,k) + \frac{1}{k}\operatorname{arccosh}\sqrt{\frac{1-k^2\sin^2 x}{k'^2}} - \frac{1}{k}\operatorname{arccosh}\left(\frac{1}{k'}\right)$$ BY (630.21)

**5.124**

1. $$\int_0^x E(x,k)\sin x\,dx = -\cos x\,E(x,k) + \frac{1}{2k}\left[k\sin x\sqrt{1-k^2\sin^2 x} + \arcsin(k\sin x)\right]$$ BY (630.12)

2. $$\begin{aligned}\int_0^x E(x,k)\cos x\,dx &= \sin x\,E(x,k) + \frac{1}{2k}\left[k\cos x\sqrt{1-k^2\sin^2 x}\right.\\&\quad\left.-\,k'^2\operatorname{arccosh}\sqrt{\frac{1-k^2\sin^2 x}{k'^2}} - k + k'^2\operatorname{arccosh}\left(\frac{1}{k'}\right)\right]\end{aligned}$$ BY (630.22)

3.$^{*}$ $$\int_0^a \frac{x\,\boldsymbol{E}(x)\,dx}{(k'^2+k^2x^2)^2\sqrt{a^2-x^2}} = \frac{\pi}{4}\left(\frac{a\sqrt{1-a^2}}{(k'^2+k^2a^2)^2} + \frac{a^2\,E(\lambda,k)}{k'^2\,(k'^2+k^2a^2)^{3/2}} + \frac{(1-a^2)\,F(\lambda,k)}{(k'^2+k^2a^2)^{3/2}}\right)$$
$$\lambda = \arcsin\left(\frac{a}{\sqrt{k'^2+k^2a^2}}\right)\quad k' = \sqrt{1-k^2} \qquad [0 < a < 1,\quad 0 < k < 1]$$

4.$^{*}$ $$\int_0^a \frac{x\,\boldsymbol{E}(x)\,dx}{(k^2-x^2)^2\sqrt{a^2-x^2}} = \frac{\pi}{4}\left(\frac{a\sqrt{1-a^2}}{k^2\,(k^2-a^2)} + \frac{F(\phi,k)}{k^2\sqrt{k^2-a^2}} + \frac{a^2\,E(\phi,k)}{k^2\,(k^2-a^2)^{3/2}}\right)$$
$$\phi = \arcsin\left(\frac{a}{k}\right)\quad [0 < a < k < 1]$$

5.$^{*}$ $$\int_0^{\pi/2} \frac{E(x,k')\sin x\cos x\,dx}{(1-k'^2\cosh^2 v\sin^2 x)\sqrt{1-k'^2\sin^2 x}}$$
$$= \frac{1}{k'^2\sinh v\cosh v}\left\{\boldsymbol{E}(k')\operatorname{arctanh}\left(\frac{\tanh v}{k}\right) - \frac{\pi\tanh v}{2} - \frac{\pi}{2}\left[F(\phi,k)-E(\phi,k)\right]\right\}$$
$$\phi = \arcsin\left(\frac{\tanh v}{k}\right)\quad k' = \sqrt{1-k^2} \qquad [0 < \tanh v < k < 1]$$
