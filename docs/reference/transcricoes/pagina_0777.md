# Bessel Functions
**728** ... **6.693**

2.$^{8}$
$$\begin{aligned}
\int_{0}^{\infty} J_{\nu}(\alpha x) \cos \beta x \frac{dx}{x} &= \frac{1}{\nu} \cos \left(\nu \arcsin \frac{\beta}{\alpha}\right) & [\beta \le \alpha] \\
&= \frac{\alpha^{\nu} \cos \frac{\nu\pi}{2}}{\nu \left(\beta + \sqrt{\beta^2 - \alpha^2}\right)^{\nu}} & [\beta \ge \alpha] \quad [\operatorname{Re} \nu > 0]
\end{aligned}$$

WA 443(3)

3.
$$\begin{aligned}
\int_{0}^{\infty} Y_{\nu}(ax) \sin(bx) \frac{dx}{x} &= -\frac{1}{\nu} \tan \left(\frac{\nu\pi}{2}\right) \sin \left[\nu \arcsin \left(\frac{b}{a}\right)\right] & [0 < b < a, \quad |\operatorname{Re} \nu| < 1] \\
&= \frac{1}{2\nu} \sec \left(\frac{\nu\pi}{2}\right) \left\{a^{-\nu} \cos(\nu\pi) \left[b - (b^2 - a^2)^{\frac{1}{2}}\right]^{\nu} - a^{\nu} \left[b - (b^2 - a^2)^{\frac{1}{2}}\right]^{-\nu}\right\} & [0 < a < b, \quad |\operatorname{Re} \nu| < 1]
\end{aligned}$$

ET I 103(35)

4.
$$\begin{aligned}
\int_{0}^{\infty} J_{\nu}(ax) \sin(bx) \frac{dx}{x^2} &= \frac{\sqrt{a^2 - b^2} \sin \left[\nu \arcsin \left(\frac{b}{a}\right)\right]}{\nu^2 - 1} - \frac{b \cos \left[\nu \arcsin \left(\frac{b}{a}\right)\right]}{\nu(\nu^2 - 1)} & [0 < b < a, \quad \operatorname{Re} \nu > 0] \\
&= \frac{-a^{\nu} \cos \left(\frac{\nu\pi}{2}\right) \left[b + \nu\sqrt{b^2 - a^2}\right]}{\nu(\nu^2 - 1) \left[b + \sqrt{b^2 - a^2}\right]^{\nu}} & [0 < a < b, \quad \operatorname{Re} \nu > 0]
\end{aligned}$$

ET I 99(6)

5.
$$\begin{aligned}
\int_{0}^{\infty} J_{\nu}(ax) \cos(bx) \frac{dx}{x^2} &= \frac{a \cos \left[(\nu - 1) \arcsin \left(\frac{b}{a}\right)\right]}{2\nu(\nu - 1)} + \frac{a \cos \left[(\nu + 1) \arcsin \left(\frac{b}{a}\right)\right]}{2\nu(\nu + 1)} & [0 < b < a, \quad \operatorname{Re} \nu > 1] \\
&= \frac{a^{\nu} \sin \left(\frac{\nu\pi}{2}\right)}{2\nu(\nu - 1) \left[b + \sqrt{b^2 - a^2}\right]^{\nu-1}} - \frac{a^{\nu+2} \sin \left(\frac{\nu\pi}{2}\right)}{2\nu(\nu + 1) \left[b + \sqrt{b^2 - a^2}\right]^{\nu+1}} & [0 < a < b, \quad \operatorname{Re} \nu > 1]
\end{aligned}$$

ET I 44(6)

6.
$$\begin{aligned}
\int_{0}^{\infty} J_{0}(\alpha x) \sin x \frac{dx}{x} &= \frac{\pi}{2} & [0 < \alpha < 1] \\
&= \operatorname{arccosec}_{\alpha} & [\alpha > 1]
\end{aligned}$$

WH

7.
$$\begin{aligned}
\int_{0}^{\infty} J_{0}(x) \sin \beta x \frac{dx}{x} &= \frac{\pi}{2} & [\beta > 1] \\
&= \arcsin \beta & [\beta^2 < 1] \\
&= -\frac{\pi}{2} & [\beta < -1]
\end{aligned}$$

8. $$\int_{0}^{\infty} [J_{0}(x) - \cos \alpha x] \frac{dx}{x} = \ln 2\alpha$$ NT 66(13)

9. $$\int_{0}^{z} J_{\nu}(x) \sin(z - x) \frac{dx}{x} = \frac{2}{\nu} \sum_{k=0}^{\infty} (-1)^k J_{\nu+2k+1}(z)$$ $[\operatorname{Re} \nu > 0]$ WA 416(4)
