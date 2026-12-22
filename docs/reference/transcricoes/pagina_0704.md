# Gamma functions and trigonometric functions
**655** ... **6.433**

4. $$\int_0^\infty e^{-\alpha x}\, \frac{x^m}{\Gamma(x+n+1)}\, dx = e^{n\alpha} \mu\left(e^{-\alpha}, m, n\right) \Gamma(m+1)$$ MI 39, EH III 222(17)

**6.424** $$\begin{aligned} \int_{-\infty}^\infty \frac{R(x) \exp[(2\pi n + \theta)xi]\, dx}{\Gamma(\alpha+x)\, \Gamma(\beta-x)} &= \frac{\left[2\cos\left(\frac{\theta}{2}\right)\right]^{\alpha+\beta-2}}{\Gamma(\alpha+\beta-1)} \exp\left[\frac{1}{2}\theta(\beta-\alpha)i\right] \int_0^1 R(t) \exp(2\pi nti)\, dt \\ &\quad [\operatorname{Re}(\alpha+\beta) > 1, \quad -\pi < \theta < \pi, \quad n \text{ is an integer}, \quad R(x+1) = R(x)] \end{aligned}$$ ET II 299(16)

## 6.43 Combinations of the gamma function and trigonometric functions

**6.431**

1. $$\begin{aligned} \int_{-\infty}^\infty \frac{\sin rx\, dx}{\Gamma(p+x)\, \Gamma(q-x)} &= \frac{\left(2\cos\frac{r}{2}\right)^{p+q-2} \sin\frac{r(q-p)}{2}}{\Gamma(p+q-1)} \qquad [|r| < \pi] \\ &= 0 \qquad [|r| > \pi] \\ &\quad [r \text{ is real}; \quad \operatorname{Re}(p+q) > 1] \end{aligned}$$ MO 10a, ET II 298(9, 10)

2. $$\begin{aligned} \int_{-\infty}^\infty \frac{\cos rx\, dx}{\Gamma(p+x)\, \Gamma(q-x)} &= \frac{\left(2\cos\frac{r}{2}\right)^{p+q-2} \cos\frac{r(q-p)}{2}}{\Gamma(p+q-1)} \qquad [|r| < \pi] \\ &= 0 \qquad [|r| > \pi] \\ &\quad [r \text{ is real}; \quad \operatorname{Re}(p+q) > 1] \end{aligned}$$ MO 10a, ET II 299(13, 14)

**6.432** $$\begin{aligned} \int_{-\infty}^\infty \frac{\sin(m\pi x)}{\sin(\pi x)}\, \frac{dx}{\Gamma(\alpha+x)\, \Gamma(\beta-x)} &= 0 \qquad [m \text{ is an even integer}] \\ &= \frac{2^{\alpha+\beta-2}}{\Gamma(\alpha+\beta-1)} \qquad [m \text{ is an odd integer}] \\ &\quad [\operatorname{Re}(\alpha+\beta) > 1] \end{aligned}$$ ET II 298(11, 12)

**6.433**

1. $$\begin{aligned} \int_{-\infty}^\infty \frac{\sin \pi x\, dx}{\Gamma(\alpha+x)\, \Gamma(\beta-x)\, \Gamma(\gamma+x)\, \Gamma(\delta-x)} &= \frac{\sin\left[\frac{\pi}{2}(\beta-\alpha)\right]}{2\,\Gamma\left(\frac{\alpha+\beta}{2}\right) \Gamma\left(\frac{\gamma+\delta}{2}\right) \Gamma(\alpha+\delta-1)} \\ &\quad [\alpha+\delta = \beta+\gamma, \quad \operatorname{Re}(\alpha+\beta+\gamma+\delta) > 2] \end{aligned}$$ ET II 300(22)

2. $$\begin{aligned} \int_{-\infty}^\infty \frac{\cos \pi x\, dx}{\Gamma(\alpha+x)\, \Gamma(\beta-x)\, \Gamma(\gamma+x)\, \Gamma(\delta-x)} &= \frac{\cos\left[\frac{\pi}{2}(\beta-\alpha)\right]}{2\,\Gamma\left(\frac{\alpha+\beta}{2}\right) \Gamma\left(\frac{\gamma+\delta}{2}\right) \Gamma(\alpha+\delta-1)} \\ &\quad [\alpha+\delta = \beta+\gamma, \quad \operatorname{Re}(\alpha+\beta+\gamma+\delta) > 2] \end{aligned}$$ ET II 301(23)
