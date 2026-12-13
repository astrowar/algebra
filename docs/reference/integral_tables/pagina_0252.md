# Elliptic and pseudo-elliptic integrals
**203** ... **2.597**

(3) $F(x,k)$ with $\frac{1}{p} F\left(\alpha, \frac{1}{p}\right)$;

(4) $E(x,k)$ with $p E\left(\alpha, \frac{1}{p}\right) - \frac{p^2-1}{p} F\left(\alpha, \frac{1}{p}\right)$.

For example (see **2.584** 15):

**2.596**

1.\textsuperscript{10} $$\begin{aligned}
\int \frac{\cos^4 x \, dx}{\sqrt{1-p^2 \sin^2 x}} &= \frac{\sin x \cos x \sqrt{1-p^2 \sin^2 x}}{3p^2} + \frac{4p^2-2}{3p^4} \left[ p E\left(\alpha, \frac{1}{p}\right) \right. \\
&\quad \left. - \frac{p^2-1}{p} F\left(\alpha, \frac{1}{p}\right) \right] + \frac{2-5p^2+3p^4}{3p^4} \cdot \frac{1}{p} F\left(\alpha, \frac{1}{p}\right) \\
&= \frac{\sin x \cos x \sqrt{1-p^2 \sin^2 x}}{3p^2} - \frac{p^2-1}{3p^3} F\left(\alpha, \frac{1}{p}\right) + \frac{4p^2-2}{3p^3} E\left(\alpha, \frac{1}{p}\right) \quad [p^2 > 1]
\end{aligned}$$

For example (see **2.583** 36):

2. $$\begin{aligned}
\int \frac{\sqrt{1-p^2 \sin^2 x}}{\cos^2 x} \, dx &= \tan x \sqrt{1-p^2 \sin^2 x} + \frac{1}{p} F\left(\alpha, \frac{1}{p}\right) - \left[ p E\left(\alpha, \frac{1}{p}\right) - \frac{p^2-1}{p} F\left(\alpha, \frac{1}{p}\right) \right] \\
&= p \left[ F\left(\alpha, \frac{1}{p}\right) - E\left(\alpha, \frac{1}{p}\right) \right] + \tan x \sqrt{1-p^2 \sin^2 x} \\
&\qquad [p^2 > 1]
\end{aligned}$$

For example (see **2.584** 37):

3. $$\begin{aligned}
\int \frac{dx}{\sqrt{(1-p^2 \sin^2 x)^3}} &= \frac{-1}{p^2-1} \left[ p E\left(\alpha, \frac{1}{p}\right) - \frac{p^2-1}{p} F\left(\alpha, \frac{1}{p}\right) \right] - \frac{p^2}{1-p^2} \frac{\sin x \cos x}{\sqrt{1-p^2 \sin^2 x}} \\
&= \frac{p^2}{p^2-1} \frac{\sin x \cos x}{\sqrt{1-p^2 \sin^2 x}} + \frac{1}{p} F\left(\alpha, \frac{1}{p}\right) - \frac{p}{p^2-1} E\left(\alpha, \frac{1}{p}\right) \\
&\qquad [p^2 > 1]
\end{aligned}$$

**2.597** Integrals of the form $\int R\left(\sin x, \cos x, \sqrt{1+p^2 \sin^2 x}\right) \, dx$

**Notation:** $\alpha = \arcsin\left( \frac{\sqrt{1+p^2} \sin x}{\sqrt{1+p^2 \sin^2 x}} \right)$

Basic formulas

1. $$\int \frac{dx}{\sqrt{1+p^2 \sin^2 x}} = \frac{1}{\sqrt{1+p^2}} F\left(\alpha, \frac{p}{\sqrt{1+p^2}}\right)$$ BY (282.00)

2. $$\int \sqrt{1+p^2 \sin^2 x} \, dx = \sqrt{1+p^2} \, E\left(\alpha, \frac{p}{\sqrt{1+p^2}}\right) - p^2 \frac{\sin x \cos x}{\sqrt{1+p^2 \sin^2 x}}$$ BY (282.03)
