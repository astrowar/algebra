# Elliptic and pseudo-elliptic integrals
**199** ... **2.589**

5. $$\int \frac{\cos x \, dx}{\left(1 - b^2 - \sin^2 x\right) \Delta} = \frac{1}{2\sqrt{\left(1 - b^2\right) \left(k'^2 + k^2 b^2\right)}} \ln \frac{\sqrt{1 - b^2} \Delta + k\sqrt{k'^2 + k^2 b^2} \sin x}{\sqrt{1 - b^2} \Delta - k\sqrt{k'^2 + k^2 b^2} \sin x}$$

**2.588**

1. $$\begin{aligned} \int \frac{dx}{(b + \cos x)^n \Delta} = \frac{1}{(n-1)(1-b^2)(k'^2 + b^2 k^2)} &\left[ \frac{-k'^2 \sin x \Delta}{(b + \cos x)^{-1}} \right. \\ &- (2n-3)(1 - 2k^2 + 2b^2 k^2) b \int \frac{dx}{(b + \cos x)^{n-1} \Delta} \\ &\left. - (n-2)(2k^2 - 1 - 6b^2 k^2) \int \frac{dx}{(b + \cos x)^{n-2} \Delta} \right. \\ &\left. - (4n-10) b k^2 \int \frac{dx}{(b + \cos x)^{n-3} \Delta} + (n-3) k^2 \int \frac{dx}{(b + \cos x)^{n-4} \Delta} \right] \\ &\left[ n \neq 1, \quad b \neq \pm 1, \quad b \neq \pm \frac{ik'}{k} \right] \end{aligned}$$

This integral can be reduced to the following integrals:

2. $$\begin{aligned} \int \frac{dx}{(b + \cos x)^2 \Delta} = \frac{1}{(1-b^2)(k'^2 + b^2 k^2)} &\left[ \frac{-k'^2 \sin x \Delta}{b + \cos x} - (1 - 2k^2 + 2b^2 k^2) b \int \frac{dx}{(b + \cos x) \Delta} \right. \\ &\left. + 2b k^2 \int \frac{b + \cos x}{\Delta} dx - k^2 \int \frac{(b + \cos x)^2}{\Delta} dx \right] \end{aligned}$$
(see **2.587** 2, 3, 4)

3. $$\begin{aligned} \int \frac{dx}{(b + \cos x)^3 \Delta} = \frac{1}{2(1-b^2)(k'^2 + b^2 k^2)} &\left[ \frac{-k'^2 \sin x \Delta}{(b + \cos x)^2} \right. \\ &- 3b(1 - 2k^2 + 2k^2 b^2) \int \frac{dx}{(b + \cos x)^2 \Delta} \\ &\left. - (2k^2 - 1 - 6b^2 k^2) \int \frac{dx}{(b + \cos x) \Delta} - 2b k^2 F(x, k) \right] \end{aligned}$$
(see **2.588** 2 and **2.587** 4)

**2.589**

1. $$\begin{aligned} \int \frac{(c + \tan x)^{p+3}}{\Delta} \, dx = \frac{1}{(p+2)k'^2} &\left[ \frac{(c + \tan x)^p \Delta}{\cos^2 x} + 2(2n+3)ck'^2 \int \frac{(c + \tan x)^{p+2}}{\Delta} \, dx \right. \\ &- (p+1)(1 + k'^2 + 6c^2 k'^2) \int \frac{(c + \tan x)^{p+1}}{\Delta} \, dx \\ &\left. + (2p+1)c(1 + k'^2 + 2c^2 k'^2) \int \frac{(c + \tan x)^p}{\Delta} \, dx \right. \\ &\left. - p(1+c^2)(1 + k'^2 c^2) \int \frac{(c + \tan x)^{p-1}}{\Delta} \, dx \right] \\ &[p \neq -2] \end{aligned}$$

For $p = n$ a natural number, this integral can be reduced to the following three integrals:
