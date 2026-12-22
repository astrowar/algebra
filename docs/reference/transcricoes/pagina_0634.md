# Logarithms and trigonometric functions
**585** ... **4.387**

3. $$\int_0^{\pi/2} \ln \sin x \, \frac{dx}{\sqrt{1 - k^2 \sin^2 x}} = -\frac{1}{2} \boldsymbol{K}(k) \ln k - \frac{\pi}{4} \boldsymbol{K}(k')$$ BI (322)(3)

4. $$\int_0^{\pi/2} \frac{\ln \cos x \, dx}{\sqrt{1 - k^2 \sin^2 x}} = \frac{1}{2} \boldsymbol{K}(k) \ln \frac{k'}{k} - \frac{\pi}{4} \boldsymbol{K}(k')$$ BI (322)(9)

**4.387**

1. $$\begin{aligned} \int_0^{\pi/2} \ln \sin x \, \sin^\mu x \cos^\nu x \, dx &= \int_0^{\pi/2} \ln \cos x \, \cos^\mu x \sin^\nu x \, dx \\ &= \frac{1}{4} \mathrm{B}\left( \frac{\mu+1}{2}, \frac{\nu+1}{2} \right) \left[ \psi\left( \frac{\mu+1}{2} \right) - \psi\left( \frac{\mu+\nu+2}{2} \right) \right] \\ &\qquad [\operatorname{Re} \mu > -1, \quad \operatorname{Re} \nu > -1] \end{aligned}$$ GW (338)(6c)

2. $$\begin{aligned} \int_0^{\pi/2} \ln \sin x \, \sin^{\mu-1} x \, dx &= \frac{\sqrt{\pi} \, \Gamma\left( \frac{\mu}{2} \right)}{4 \Gamma\left( \frac{\mu+1}{2} \right)} \left[ \psi\left( \frac{\mu}{2} \right) - \psi\left( \frac{\mu+1}{2} \right) \right] \\ &\qquad [\operatorname{Re} \mu > 0] \end{aligned}$$ GW (338)(6a)

3. $$\begin{aligned} \int_0^{\pi/2} \ln \sin x \, \cos^{\nu-1} x \, dx &= \frac{\sqrt{\pi} \, \Gamma\left( \frac{\nu}{2} \right)}{4 \Gamma\left( \frac{\nu+1}{2} \right)} \left[ \psi\left( \frac{\nu}{2} \right) - \psi\left( \frac{\nu+1}{2} \right) \right] \\ &\qquad [\operatorname{Re} \nu > 0] \end{aligned}$$ GW (338)(6b)

4. $$\int_0^{\pi/2} \ln \sin x \, \sin^{2n} x \, dx = \frac{(2n-1)!!}{(2n)!!} \frac{\pi}{2} \left\{ \sum_{k=1}^{2n} \frac{(-1)^{k+1}}{k} - \ln 2 \right\}$$ FI II 811

5. $$\int_0^{\pi/2} \ln \sin x \, \sin^{2n+1} x \, dx = \frac{(2n)!!}{(2n+1)!!} \left\{ \sum_{k=1}^{2n+1} \frac{(-1)^k}{k} + \ln 2 \right\}$$ BI (305)(13)

6. $$\begin{aligned} \int_0^{\pi/2} \ln \sin x \, \cos^{2n} x \, dx &= -\frac{(2n-1)!!}{(2n)!!} \frac{\pi}{4} \left[ \sum_{k=1}^{n} \frac{1}{k} + \ln 4 \right] \\ &= -\frac{(2n-1)!!}{(2n)!!} \frac{\pi}{4} \left[ \boldsymbol{C} + \psi(n+1) + \ln 4 \right] \end{aligned}$$ BI (305)(14)

7. $$\begin{aligned} \int_0^{\pi/2} \ln \sin x \, \cos^{2n+1} x \, dx &= -\frac{(2n)!!}{(2n+1)!!} \sum_{k=0}^{n} \frac{1}{2k+1} \\ &= -\frac{(2n)!!}{2(2n+1)!!} \left[ \psi\left( n + \frac{3}{2} \right) - \psi\left( \frac{1}{2} \right) \right] \end{aligned}$$ GW (338)(7b)

8. $$\int_0^{\pi/2} \ln \cos x \, \sin^{2n} x \, dx = -\frac{(2n-1)!!}{2^{n+1} \cdot n!} \frac{\pi}{2} \{ \boldsymbol{C} + 2 \ln 2 + \psi(n+1) \}$$ BI (306)(8)
