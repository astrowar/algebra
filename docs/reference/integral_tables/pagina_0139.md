# Algebraic Functions
**90** ... **2.245**

8. $$\int \frac{t^2\,dx}{z^3\sqrt{z}} = -\frac{2\alpha^2}{5b\sqrt{z^5}} - \frac{4\alpha\beta\left(\frac{z}{3}-\frac{a}{5}\right)}{b^2\sqrt{z^5}} - \frac{2\beta^2\left(z^2-\frac{2za}{3}+\frac{a^2}{5}\right)}{b^3\sqrt{z^5}}$$

9. $$\begin{aligned}\int \frac{t^3\,dx}{z^3\sqrt{z}} = &-\frac{2\alpha^3}{5b\sqrt{z^5}} - \frac{6\alpha^2\beta\left(\frac{z}{3}-\frac{a}{5}\right)}{b^2\sqrt{z^5}} - \frac{6\alpha\beta^2\left(z^2-\frac{2za}{3}+\frac{a^2}{5}\right)}{b^3\sqrt{z^5}} \\&+\frac{2\beta^3\left(z^3+3z^2a-za^2+\frac{a^3}{5}\right)}{b^4\sqrt{z^5}}\end{aligned}$$

**2.245**

1. $$\begin{aligned}\int \frac{z^m\,dx}{t^n\sqrt{z}} = &-\frac{2}{(2n-2m-1)\beta}\frac{z^{m-1}}{t^{n-1}}\sqrt{z} - \frac{(2m-1)\Delta}{(2n-2m-1)\beta}\int \frac{z^{m-1}\,dx}{t^n\sqrt{z}} \\= &-\frac{1}{(n-1)\beta}\frac{z^{m-1}}{t^{n-1}}\sqrt{z} + \frac{(2m-1)b}{2(n-1)\beta}\int \frac{z^{m-1}}{t^{n-1}\sqrt{z}}\,dx \\= &-\frac{1}{(n-1)\Delta}\frac{z^m}{t^{n-1}}\sqrt{z} - \frac{(2n-2m-3)b}{2(n-1)\Delta}\int \frac{z^m\,dx}{t^{n-1}\sqrt{z}}\end{aligned}$$

LA 176 (3)

2. $$\begin{aligned}\int \frac{z^m\,dz}{t^n\sqrt{z}} = &-z^m\sqrt{z}\left[\frac{1}{(n-1)\Delta}\frac{1}{t^{n-1}}\right. \\&\left.+ \sum_{k=2}^{n-1}\frac{(2n-2m-3)(2n-2m-5)\ldots(2n-2m-2k+1)b^{k-1}}{2^{k-1}(n-1)(n-2)\ldots(n-k)\Delta^k}\frac{1}{t^{n-k}}\right\} \\&\left.-\frac{(2n-2m-3)(2n-2m-5)\ldots(-2m+3)(-2m+1)b^{n-1}}{2^{n-1}\cdot(n-1)!\Delta^n}\int \frac{z^m\,dx}{t\sqrt{z}}\right]\end{aligned}$$

For $n = 1$

3. $$\int \frac{z^m\,dx}{t\sqrt{z}} = \frac{2}{(2m-1)\beta}\frac{z^m}{\sqrt{z}} + \frac{\Delta}{\beta}\int \frac{z^{m-1}\,dx}{t\sqrt{z}}$$

4. $$\int \frac{z^m\,dx}{t\sqrt{z}} = 2\sum_{k=0}^{m-1}\frac{\Delta^k}{(2m-2k-1)\beta^{k+1}}\frac{z^{m-k}}{\sqrt{z}} + \frac{\Delta^m}{\beta^m}\int \frac{dx}{t\sqrt{z}}$$

**2.246** $$\begin{aligned}\int \frac{dx}{t\sqrt{z}}\frac{1}{\sqrt{\beta\Delta}}\ln\frac{\beta\sqrt{z}-\sqrt{\beta\Delta}}{\beta\sqrt{z}+\sqrt{\beta\Delta}} \qquad [\beta\Delta > 0] \\= \frac{2}{\sqrt{-\beta\Delta}}\arctan\frac{\beta\sqrt{z}}{\sqrt{-\beta\Delta}} \qquad [\beta\Delta < 0] \\= -\frac{2\sqrt{z}}{bt} \qquad [\Delta = 0]\end{aligned}$$

**2.247** $$\int \frac{dx}{tz^m\sqrt{z}} = \frac{2}{z^{m-1}\sqrt{z}} + \sum_{k=1}^{m}\frac{\beta^{k-1}z^k}{\Delta^k(2m-2k+1)} + \frac{\beta^m}{\Delta^m}\int \frac{dx}{t\sqrt{z}}$$

(see **2.246**)

**2.248**

1. $$\int \frac{dx}{tz\sqrt{z}} = \frac{2}{\Delta\sqrt{z}} + \frac{\beta}{\Delta}\int \frac{dx}{t\sqrt{z}}$$

(see **2.246**)
