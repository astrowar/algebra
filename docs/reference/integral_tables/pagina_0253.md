# Trigonometric Functions
**204** ... **2.598**

3. $$\frac{\sqrt{1+p^2 \sin^2 x}\, dx}{1+(p^2-r^2p^2-r^2)\sin^2 x} = \frac{1}{\sqrt{1+p^2}}\, \Pi\left(\alpha, r^2, \frac{p}{\sqrt{1+p^2}}\right)$$ BY (282.02)

4. $$\int \frac{\sin x\, dx}{\sqrt{1+p^2 \sin^2 x}} = -\frac{1}{p} \arcsin\left(\frac{p \cos x}{\sqrt{1+p^2}}\right)$$

5. $$\int \frac{\cos x\, dx}{\sqrt{1+p^2 \sin^2 x}} = \frac{1}{p} \ln\left(p \sin x + \sqrt{1+p^2 \sin^2 x}\right)$$

6. $$\int \frac{dx}{\sin x \sqrt{1+p^2 \sin^2 x}} = \frac{1}{2} \ln \frac{\sqrt{1+p^2 \sin^2 x} - \cos x}{\sqrt{1+p^2 \sin^2 x} + \cos x}$$

7. $$\int \frac{dx}{\cos x \sqrt{1+p^2 \sin^2 x}} = \frac{1}{2\sqrt{1+p^2}} \ln \frac{\sqrt{1+p^2 \sin^2 x} + \sqrt{1+p^2}\, \sin x}{\sqrt{1+p^2 \sin^2 x} - \sqrt{1+p^2}\, \sin x}$$

8. $$\int \frac{\tan x\, dx}{\sqrt{1+p^2 \sin^2 x}} = \frac{1}{2\sqrt{1+p^2}} \ln \frac{\sqrt{1+p^2 \sin^2 x} + \sqrt{1+p^2}}{\sqrt{1+p^2 \sin^2 x} - \sqrt{1+p^2}}$$

9. $$\int \frac{\cot x\, dx}{\sqrt{1+p^2 \sin^2 x}} = \frac{1}{2} \ln \frac{1 - \sqrt{1+p^2 \sin^2 x}}{1 + \sqrt{1+p^2 \sin^2 x}}$$

**2.598** To calculate integrals of the form $\int R\left(\sin x, \cos x, \sqrt{1+p^2 \sin^2 x}\right)\, dx$, we may use formulas **2.583** and **2.584**, making the following modifications in them. We replace

(1) $k^2$ with $-p^2$;

(2) $k'^2$ with $1+p^2$;

(3) $F(x,k)$ with $\frac{1}{\sqrt{1+p^2}}\, F\left(\alpha, \frac{p}{\sqrt{1+p^2}}\right)$;

(4) $E(x,k)$ with $\sqrt{1+p^2}\, E\left(\alpha, \frac{p}{\sqrt{1+p^2}}\right) - p^2 \frac{\sin x \cos x}{\sqrt{1+p^2 \sin^2 x}}$;

(5) $\frac{1}{k} \ln(k \cos x + \Delta)$ with $\frac{1}{p} \arcsin \frac{p \cos x}{\sqrt{1+p^2}}$;

(6) $\frac{1}{k} \arcsin(k \sin x)$ with $\frac{1}{p} \ln\left(p \sin x + \sqrt{1+p^2 \sin^2 x}\right)$.

For example (see **2.584** 90):

1. $$\begin{aligned} \int \frac{\tan^2 x\, dx}{\sqrt{1+p^2 \sin^2 x}} &= \frac{1}{(1+p^2)} \Bigg[ \tan x \sqrt{1+p^2 \sin^2 x} \\ &\quad - \sqrt{1+p^2}\, E\left(\alpha, \frac{p}{\sqrt{1+p^2}}\right) + p^2 \frac{\sin x \cos x}{\sqrt{1+p^2 \sin^2 x}} \Bigg] \\ &= -\frac{1}{\sqrt{1+p^2}}\, E\left(\alpha, \frac{p}{\sqrt{1+p^2}}\right) + \frac{\tan x}{\sqrt{1+p^2 \sin^2 x}} \end{aligned}$$

For example (see **2.584** 37):
