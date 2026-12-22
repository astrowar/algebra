# Trigonometric Functions
**202** ... **2.594**

4. $$Q_{-1} = \int \frac{dx}{(b + \cos^2 x)\,\Delta} = \frac{1}{b+1}\,\Pi\left(x, -\frac{1}{b+1}, k\right)$$

For $b = 0$

5. $$\int \frac{dx}{\cos^2 x\,\Delta}$$ (see **2.584 72**) H (123)

**2.594**

1. $$R_n = \int \frac{(c + \tan^2 x)^n\, dx}{\Delta}$$

The recursion formula

$$
\begin{aligned}
R_{n+2} = \frac{1}{(2n+3)k'^2}\Bigg\{ & \frac{(c + \tan^2 x)^n \tan x\,\Delta}{\cos^2 x} - (2n+2)\left(1 + k'^2 - 3ck'^2\right) R_{n+1} \\
& + (2n-1)\left[1 - 2c\left(1 + k'^2\right) + 3c^2 k'^2\right] R_n + 2nc(1-c)\left(1 - k'^2 c\right) R_{n-1} \Bigg\}
\end{aligned}
$$

reduces this integral (for $n$ an integer) to the integrals:

2. $$R_1$$ (see **2.584 1** and **2.584 90**)

3. $$R_0$$ (see **2.584 1**)

4. $$R_{-1} = \int \frac{dx}{(c + \tan^2 x)\,\Delta} = \frac{1}{c-1}\,F(x,k) + \frac{1}{c(1-c)}\,\Pi\left(x, \frac{1-c}{c}, k\right)$$

For $c = 0$, see **2.582 5**.

**2.595** Integrals of the type $\int R\left(\sin x, \cos x, \sqrt{1 - p^2 \sin^2 x}\right)\, dx$ for $p^2 > 1$.

**Notation:** $\alpha = \arcsin(p \sin x)$.

Basic formulas

1. $$\int \frac{dx}{\sqrt{1 - p^2 \sin^2 x}} = \frac{1}{p}\,F\left(\alpha, \frac{1}{p}\right)$$ $[p^2 > 1]$ BY (283.00)

2. $$\int \sqrt{1 - p^2 \sin^2 x}\; dx = p\,E\left(\alpha, \frac{1}{p}\right) - \frac{p^2 - 1}{p}\,F\left(\alpha, \frac{1}{p}\right)$$ $[p^2 > 1]$ BY (283.03)

3. $$\int \frac{dx}{(1 - r^2 \sin^2 x)\,\sqrt{1 - p^2 \sin^2 x}} = \frac{1}{p}\,\Pi\left(\alpha, \frac{r^2}{p^2}, \frac{1}{p}\right)$$ $[p^2 > 1]$ BY (283.02)

To evaluate integrals of the form $\int R\left(\sin x, \cos x, \sqrt{1 - p^2 \sin^2 x}\right)\, dx$ for $p^2 > 1$, we may use formulas **2.583** and **2.584**, making the following modifications in them. We replace

(1) $k$ with $p$;

(2) $k'^2$ with $1 - p^2$;
