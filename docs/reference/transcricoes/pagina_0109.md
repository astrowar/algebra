# The Inverse Trigonometric and Hyperbolic Functions
**60** ... **1.628**

**1.628**

1. $$\begin{aligned}
\arcsin \frac{2x}{1+x^2} &= -\pi - 2\arctan x \\
&= 2\arctan x \\
&= \pi - 2\arctan x
\end{aligned}$$
$$[x \le -1]$$
$$[-1 \le x \le 1]$$
$$[x \ge 1]$$

NV 65

2. $$\begin{aligned}
\arccos \frac{1-x^2}{1+x^2} &= 2\arctan x \\
&= -2\arctan x
\end{aligned}$$
$$[x \ge 0]$$
$$[x \le 0]$$

NV 66

**1.629** $$\frac{2x-1}{2} - \frac{1}{\pi} \arctan \left(\tan \frac{2x-1}{2}\pi\right) = E(x)$$

GI (886)

**1.631** Relations between the inverse hyperbolic functions.

1. $$\operatorname{arcsinh} x = \operatorname{arccosh} \sqrt{x^2+1} = \operatorname{arctanh} \frac{x}{\sqrt{x^2+1}}$$

JA

2. $$\operatorname{arccosh} x = \operatorname{arcsinh} \sqrt{x^2-1} = \operatorname{arctanh} \frac{\sqrt{x^2-1}}{x}$$

JA

3. $$\operatorname{arctanh} x = \operatorname{arcsinh} \frac{x}{\sqrt{1-x^2}} = \operatorname{arccosh} \frac{1}{\sqrt{1-x^2}} = \operatorname{arccoth} \frac{1}{x}$$

JA

4. $$\operatorname{arcsinh} x \pm \operatorname{arcsinh} y = \operatorname{arcsinh} \left(x\sqrt{1+y^2} \pm y\sqrt{1+x^2}\right)$$

JA

5. $$\operatorname{arccosh} x \pm \operatorname{arccosh} y = \operatorname{arccosh} \left(xy \pm \sqrt{(x^2-1)(y^2-1)}\right)$$

JA

6. $$\operatorname{arctanh} x \pm \operatorname{arctanh} y = \operatorname{arctanh} \frac{x \pm y}{1 \pm xy}$$

JA

**1.64 Series representations**

**1.641**

1. $$\begin{aligned}
\arcsin x &= \frac{\pi}{2} - \arccos x = x + \frac{1}{2\cdot 3}x^3 + \frac{1\cdot 3}{2\cdot 4\cdot 5}x^5 + \frac{1\cdot 3\cdot 5}{2\cdot 4\cdot 6\cdot 7}x^7 + \cdots \\
&= \sum_{k=0}^{\infty} \frac{(2k)!}{2^{2k} (k!)^2 (2k+1)} x^{2k+1} = x\, F\left(\frac{1}{2}, \frac{1}{2}; \frac{3}{2}; x^2\right)
\end{aligned}$$
$$[x^2 \le 1]$$

FI II 479

2. $$\begin{aligned}
\operatorname{arcsinh} x &= x - \frac{1}{2\cdot 3}x^3 + \frac{1\cdot 3}{2\cdot 4\cdot 5}x^5 - \cdots; \\
&= \sum_{k=0}^{\infty} (-1)^k \frac{(2k)!}{2^{2k} (k!)^2 (2k+1)} x^{2k+1} \\
&= x\, F\left(\frac{1}{2}, \frac{1}{2}; \frac{3}{2}; -x^2\right)
\end{aligned}$$
$$[x^2 \le 1]$$

FI II 480
