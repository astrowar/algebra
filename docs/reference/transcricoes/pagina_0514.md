# Powers and trigonometric functions
**465** ... **3.828**

15. $$\begin{aligned}
\int_0^\infty \frac{\sin^3 ax \cos bx}{x^3} \, dx &= \frac{\pi}{8} \left( 3a^2 - b^2 \right) && [b < a] \\
&= \frac{\pi b^2}{4} && [a = b] \\
&= \frac{\pi}{16} (3a - b)^2 && [a < b < 3a] \\
&= 0 && [3a < b] \\
&&& [a > 0, \quad b > 0] \quad \text{BI(157)(19), ET I 19(10)}
\end{aligned}$$

16. $$\begin{aligned}
\int_0^\infty \frac{\sin^3 ax \sin bx}{x^4} \, dx &= \frac{b\pi}{24} \left( 9a^2 - b^2 \right) && [0 < b \le a] \\
&= \frac{\pi}{48} \left[ 24a^3 - (3a - b)^3 \right] && [0 < a \le b \le 3a] \\
&= \frac{\pi a^3}{2} && [0 < 3a \le b]
\end{aligned}$$
ET I 79(16)

17. $$\begin{aligned}
\int_0^\infty \frac{\sin^3 ax \sin^2 bx}{x} \, dx &= \frac{\pi}{8} && [2b > 3a] \\
&= \frac{5\pi}{32} && [2b = 3a] \\
&= \frac{3\pi}{16} && [3a > 2b > a] \\
&= \frac{3\pi}{32} && [2b = a] \\
&= 0 && [a > 2b] \\
&&& [a > 0, \quad b > 0] \quad \text{BI (151)(14)}
\end{aligned}$$

18.$^8$ $$\begin{aligned}
\int_0^\infty \frac{\sin^2 ax \cos^3 bx}{x} \, dx &= \frac{1}{16} \ln \left| \frac{(2a+b)^3 (b-2a)^3 (2a+3b)(3b-2a)}{9b^8} \right| \\
&&& [2a \ne b, \quad 2a \ne 3b] \quad \text{BI (151)(13)}
\end{aligned}$$

19.$^{11}$ $$\begin{aligned}
\int_0^\infty \frac{\sin^2 ax \sin^2 bx \sin^2 cx}{x} \, dx \\
&= \frac{\pi}{32} \Bigg( 4 \operatorname{sign}(c) - 2 \operatorname{sign}(2b+c) + 2 \operatorname{sign}(2b-c) + \operatorname{sign}(2a-2b+c) - \operatorname{sign}(2a-2b-c) \\
&\qquad + 2 \operatorname{sign}(2a-c) + \operatorname{sign}(2a+2b+c) - \operatorname{sign}(2a+2b-c) - 2 \operatorname{sign}(2a+c) \Bigg) \\
&&& [\operatorname{Im} a = 0, \quad \operatorname{Im} b = 0, \quad \operatorname{Im} c = 0] \quad \text{MC}
\end{aligned}$$

20. $$\begin{aligned}
\int_0^\infty \frac{\sin^2 ax \sin^2 bx \sin 2cx \, dx}{x^2} \\
&= \frac{a-b-c}{16} \ln 4(a-b-c)^2 - \frac{a+b+c}{16} \ln 4(a+b+c)^2 + \frac{a+b-c}{16} \ln 4(a+b-c)^2 \\
&\qquad - \frac{a-b+c}{16} \ln 4(a-b+c)^2 + \frac{a+c}{8} \ln 4(a+c)^2 - \frac{a-c}{8} \ln 4(a-c)^2 \\
&\qquad + \frac{b+c}{8} \ln 4(b+c)^2 - \frac{b-c}{8} \ln 4(b-c)^2 - \frac{1}{2}c \ln 2c \\
&&& [a > 0, \quad b > 0, \quad c > 0] \quad \text{BI (157)(10)}
\end{aligned}$$
