# Trigonometric Functions
**472** ... **3.841**

4. $$\int_0^{\pi/4} \frac{x^2 \tan^2 x}{\cos^2 x}\, dx = \frac{1}{3}\left(1 - \frac{\pi}{4}\ln 2 - \frac{\pi}{2} + \frac{\pi^2}{16} + \boldsymbol{G}\right)$$ (cf. **3.839** 2) BI (204)(12)

5. $$\int_0^{\pi/2} x \cos^p x \tan x\, dx = \frac{\pi}{2^{p+1}p} \cdot \frac{\Gamma(p+1)}{\left[\Gamma\left(\frac{p}{2}+1\right)\right]^2}$$ $[p > -1]$ BI (205)(3)

6. $$\int_0^{\pi/2} x \sin^p x \cot x\, dx = \frac{\pi}{2p} - \frac{2^{p-1}}{p}\, \mathbf{B}\left(\frac{p+1}{2}, \frac{p+1}{2}\right)$$ $[p > -1]$ BI (206)(11)

7. $$\int_0^{\infty} \sin^{2n} x \tan x\, \frac{dx}{x} = \frac{\pi}{2} \cdot \frac{(2n-1)!!}{(2n)!!}$$ GW (333)(16)

8. $$\int_0^{\infty} \cos^s rx \tan qx\, \frac{dx}{x} = \frac{\pi}{2}$$ $[s > -1]$ BI (151)(26)

9. $$\int_0^{\infty} \frac{\cos[(2n-1)x]}{\cos x} \cdot \left(\frac{\sin x}{x}\right)^{2n} dx = (-1)^{n-1}\frac{2^{2n}-1}{(2n)!} \cdot 2^{2n-1}\pi\, |B_{2n}|$$ BI (180)(15)

10. $$\int_0^{\infty} \tan^r px\, \frac{dx}{q^2+x^2} = \frac{\pi}{2q} \sec \frac{r\pi}{2} \tanh^r pq$$ $[r^2 < 1]$ BI (160)(19)

**3.84 Integrals containing $\sqrt{1-k^2\sin^2 x}$, $\sqrt{1-k^2\cos^2 x}$, and similar expressions**

Notation: $k' = \sqrt{1-k^2}$

**3.841**

1. $$\int_0^{\infty} \sin x \sqrt{1-k^2\sin^2 x}\, \frac{dx}{x} = \boldsymbol{E}(k)$$ BI (154)(8)

2. $$\int_0^{\infty} \sin x \sqrt{1-k^2\cos^2 x}\, \frac{dx}{x} = \boldsymbol{E}(k)$$ BI (154)(20)

3. $$\int_0^{\infty} \tan x \sqrt{1-k^2\sin^2 x}\, \frac{dx}{x} = \boldsymbol{E}(k)$$ BI (154)(9)

4. $$\int_0^{\infty} \tan x \sqrt{1-k^2\cos^2 x}\, \frac{dx}{x} = \boldsymbol{E}(k)$$ BI (154)(21)

**3.842**

1.$^{11}$ $$\begin{aligned}
\int_0^{\infty} \frac{\sin x}{\sqrt{1+\sin^2 x}}\, \frac{dx}{x}
&= \int_0^{\infty} \frac{\tan x}{\sqrt{1+\sin^2 x}} \cdot \frac{dx}{x} \\
&= \int_0^{\infty} \frac{\sin x}{\sqrt{1+\cos^2 x}}\, \frac{dx}{x} = \int_0^{\infty} \frac{\tan x}{\sqrt{1+\cos^2 x}}\, \frac{dx}{x} = \frac{1}{\sqrt{2}}\, \boldsymbol{K}\left(\frac{1}{\sqrt{2}}\right) \approx 1.3110287771
\end{aligned}$$ BI (183)(4, 5, 9, 10)

2. $$\int_u^{\pi/2} \frac{x \cos x\, dx}{\sqrt{\sin^2 x - \sin^2 u}} = \frac{\pi}{2} \ln(1+\cos u)$$ BI (226)(4)
