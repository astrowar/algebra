# Trigonometric functions: powers and rational functions
**401** ... **3.642**

4. $$\int_0^{\pi/2} \cot^p x \cos^{q-2} x \cos qx \, dx = \sin \frac{p\pi}{2} \operatorname{B}(p+q-1, 1-p)$$

$$[p+q>1>p]$$ GW (332)(15a)

**3.638**

1. $$\int_0^{\pi/4} \frac{\sin^{2\mu} x \, dx}{\cos^{\mu+\frac{1}{2}} 2x \cos x} = \frac{\pi}{2} \sec \mu\pi$$

$$[|\operatorname{Re} \mu| < \tfrac{1}{2}]$$ (cf. **3.192** 2)

BI (38)(8)

2. $$\int_0^{\pi/4} \frac{\sin^{\mu-\frac{1}{2}} 2x \, dx}{\cos^\mu 2x \cos x} = \frac{2}{2\mu-1} \cdot \frac{\Gamma\left(\mu+\frac{1}{2}\right) \Gamma(1-\mu)}{\sqrt{\pi}} \sin\left(\frac{2\mu-1}{4} \pi\right)$$

$$[-\tfrac{1}{2} < \operatorname{Re} \mu < 1]$$ BI (38)(17)

3. $$\int_0^{\pi/2} \frac{\cos^{p-1} x \sin px}{\sin x} \, dx = \frac{\pi}{2}$$

$$[p>0]$$ GW(332)(17), BI(45)(5)

**3.64–3.65 Powers and rational functions of trigonometric functions**

**3.641**

1. $$\int_0^{\pi/2} \frac{\sin^{p-1} x \cos^{-p} x}{a \cos x + b \sin x} \, dx = \int_0^{\pi/2} \frac{\sin^{-p} x \cos^{p-1} x}{a \sin x + b \cos x} \, dx = \frac{\pi \operatorname{cosec} p\pi}{a^{1-p} b^p}$$

$$[ab>0, \quad 0<p<1]$$ GW (331)(62)

2. $$\int_0^{\pi/2} \frac{\sin^{1-p} x \cos^p x}{(\sin x + \cos x)^3} \, dx = \int_0^{\pi/2} \frac{\sin^p x \cos^{1-p} x}{(\sin x + \cos x)^3} \, dx = \frac{(1-p)p}{2} \pi \operatorname{cosec} p\pi$$

$$[-1<p<2]$$ BI(48)(5)

**3.642**

1. $$\int_0^{\pi/2} \frac{\sin^{2\mu-1} x \cos^{2\nu-1} x \, dx}{\left(a^2 \sin^2 x + b^2 \cos^2 x\right)^{\mu+\nu}} = \frac{1}{2 a^{2\mu} b^{2\nu}} \operatorname{B}(\mu, \nu)$$

$$[\operatorname{Re} \mu>0, \quad \operatorname{Re} \nu>0]$$ BI (48)(28)

2. $$\int_0^{\pi/2} \frac{\sin^{n-1} x \cos^{n-1} x \, dx}{\left(a^2 \cos^2 x + b^2 \sin^2 x\right)^n} = \frac{\operatorname{B}\left(\frac{n}{2}, \frac{n}{2}\right)}{2(ab)^n}$$

$$[ab>0]$$ GW (331)(59a)

3. $$\begin{aligned} \int_0^{\pi/2} \frac{\sin^{2n} x \, dx}{\left(a^2 \cos^2 x + b^2 \sin^2 x\right)^{n+1}} &= \frac{1}{2} \int_0^{\pi} \frac{\sin^{2n} x \, dx}{\left(a^2 \cos^2 x + b^2 \sin^2 x\right)^{n+1}} \\ &= \int_0^{\pi/2} \frac{\cos^{2n} x \, dx}{\left(a^2 \sin^2 x + b^2 \cos^2 x\right)^{n+1}} = \frac{1}{2} \int_0^{\pi} \frac{\cos^{2n} x \, dx}{\left(a^2 \sin^2 x + b^2 \cos^2 x\right)^{n+1}} = \frac{(2n-1)!! \, \pi}{2^{n+1} n! a b^{2n+1}} \end{aligned}$$

$$[ab>0]$$ GW (331)(58)

4. $$\int_0^{\pi/2} \frac{\cos^{p+2n} x \cos px \, dx}{\left(a^2 \cos^2 x + b^2 \sin^2 x\right)^{n+1}} = \pi \sum_{k=0}^{n} \binom{2n-k}{n} \binom{p+k-1}{k} \frac{b^{p-1}}{(2a)^{2n-k+1} (a+b)^{p+k}}$$

$$[a>0, \quad b>0, \quad p>-2n-1]$$ GW (332)(30)
