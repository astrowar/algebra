# Asymptotic expansions of Bessel functions
**923** ... **8.457**

**8.454** Suppose that $x > 0$ and $\nu > 0$, we set

$$w = \sqrt{\frac{x^2}{\nu^2} - 1};$$

Then,

1. $$H_\nu^{(1)}(x) = \frac{w}{\sqrt{3}} \exp\left\{ \left[ \frac{\pi}{6} + \nu \left( w - \frac{w^3}{3} - \arctan w \right) \right] i \right\} H_{\frac{1}{3}}^{(1)} \left( \frac{\nu}{3} w^3 \right) + O\left( \frac{1}{|\nu|} \right)$$

2. $$H_\nu^{(2)}(x) = \frac{w}{\sqrt{3}} \exp\left\{ \left[ -\frac{\pi}{6} - \nu \left( w - \frac{w^3}{3} - \arctan w \right) \right] i \right\} H_{\frac{1}{3}}^{(2)} \left( \frac{\nu}{3} w^3 \right) + O\left( \frac{1}{|\nu|} \right)$$ MO 34

The absolute value of the error $O\left( \frac{1}{|\nu|} \right)$ is then less than $24\sqrt{2}\left| \frac{1}{\nu} \right|$.

**8.455** For $x$ real and $\nu$ a natural number ($\nu = n$), if $n \gg 1$, the following approximations are valid:

1.$^7$ $$J_n(x) \approx \frac{1}{\pi} \sqrt{\frac{2(n-x)}{3x}} \, K_{\frac{1}{3}} \left\{ \frac{[2(n-x)]^{\frac{3}{2}}}{3\sqrt{x}} \right\}$$

$[n > x]$ (see also **8.433**)
WA 276(1)

$$\approx \frac{1}{2} e^{\frac{2}{3}\pi i} \sqrt{\frac{2(n-x)}{3x}} \, H_{\frac{1}{3}}^{(1)} \left\{ \frac{i}{3} \frac{[2(n-x)]^{\frac{3}{2}}}{\sqrt{x}} \right\}$$

$[n > x]$
MO 34

$$\approx \frac{1}{\sqrt{3}} \sqrt{\frac{2(x-n)}{3x}} \left\{ J_{\frac{1}{3}} \left[ \frac{\{2(x-n)\}^{\frac{3}{2}}}{3\sqrt{x}} \right] + J_{-\frac{1}{3}} \left[ \frac{\{2(x-n)\}^{\frac{3}{2}}}{3\sqrt{x}} \right] \right\}$$

(see also **8.441 3**, **8.441 4**)
WA 276(2)

2. $$Y_n(x) \approx \sqrt{\frac{2(x-n)}{3x}} \left\{ J_{-\frac{1}{3}} \left[ \frac{\{2(x-n)\}^{\frac{3}{2}}}{3\sqrt{x}} \right] - J_{\frac{1}{3}} \left[ \frac{\{2(x-n)\}^{\frac{3}{2}}}{3\sqrt{x}} \right] \right\}$$

$[x > n]$ WA 276(3)

An estimate of the error in formulas **8.455** has not yet been achieved.

**8.456**$^{11}$ $$J_\nu^2(z) + Y_\nu^2(z) \approx \frac{2}{\pi z} \sum_{k=0}^{\infty} \frac{(2k-1)!!}{2^k z^{2k}} \frac{\Gamma\left( \nu + k + \frac{1}{2} \right)}{k! \, \Gamma\left( \nu - k + \frac{1}{2} \right)}$$ [$|\arg z| < \pi$] (see also **8.479 1**)

WA 250(5)

**8.457** $$J_\nu^2(x) + J_{\nu+1}^2(x) \approx \frac{2}{\pi x}$$ $[x \gg |\nu|]$ WA 223
