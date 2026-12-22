# The logarithm
**237** ... **2.711**

16. $$\begin{aligned}
&\int \cosh^{2m-1}(ax+b) \cos^{2n-1}(cx+d) \, dx \\
&\quad = \frac{1}{2^{2m+2n-4}} \sum_{j=0}^{m-1} \sum_{k=0}^{n-1} \frac{\binom{2m-1}{j} \binom{2n-1}{k}}{(2m-2j-1)^2 a^2 + (2n-2k-1)^2 c^2} \\
&\quad \times \left\{ (2m-2j-1)a \sinh[(2m-2j-1)(ax+b)] \cos[(2n-2k-1)(cx+d)] \right\} \\
&\quad + (2n-2k-1)c \cosh[(2m-2j-1)(ax+b)] \sin[(2n-2k-1)(cx+d)]
\end{aligned}$$

GU (354)(6)

**2.674**

1. $$\begin{aligned}
\int e^{ax} \sinh bx \sin cx \, dx = \frac{e^{(a+b)x}}{2\left[(a+b)^2+c^2\right]} \left[(a+b)\sin cx - c\cos cx\right] \\
- \frac{e^{(a-b)x}}{2\left[(a-b)^2+c^2\right]} \left[(a-b)\sin cx - c\cos cx\right]
\end{aligned}$$

2. $$\begin{aligned}
\int e^{ax} \sinh bx \cos cx \, dx = \frac{e^{(a+b)x}}{2\left[(a+b)^2+c^2\right]} \left[(a+b)\cos cx + c\sin cx\right] \\
- \frac{e^{(a-b)x}}{2\left[(a-b)^2+c^2\right]} \left[(a-b)\cos cx + c\sin cx\right]
\end{aligned}$$

3. $$\begin{aligned}
\int e^{ax} \cosh bx \sin cx \, dx = \frac{e^{(a+b)x}}{2\left[(a+b)^2+c^2\right]} \left[(a+b)\sin cx - c\cos cx\right] \\
+ \frac{e^{(a-b)x}}{2\left[(a-b)^2+c^2\right]} \left[(a-b)\sin cx - c\cos cx\right]
\end{aligned}$$

4. $$\begin{aligned}
\int e^{ax} \cosh bx \cos cx \, dx = \frac{e^{(a+b)x}}{2\left[(a+b)^2+c^2\right]} \left[(a+b)\cos cx + c\sin cx\right] \\
+ \frac{e^{(a-b)x}}{2\left[(a-b)^2+c^2\right]} \left[(a-b)\cos cx + c\sin cx\right]
\end{aligned}$$

MZ 379

## 2.7 Logarithms and Inverse-Hyperbolic Functions
### 2.71 The logarithm
**2.711** $$\begin{aligned}
\int \ln^m x \, dx = x \ln^m x - m \int \ln^{m-1} x \, dx \\
= \frac{x}{m+1} \sum_{k=0}^{m} (-1)^k (m+1)m(m-1)\cdots(m-k+1) \ln^{m-k} x
\end{aligned}$$

$$(m > 0)$$

TI (603)
