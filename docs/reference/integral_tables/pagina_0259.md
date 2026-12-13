# Trigonometric Functions
**210** ... **2.617**

6. $$\begin{aligned}
&\int \frac{\cos^4 x \, dx}{\sqrt{(1 - p^2 \sin^2 x)^5 (1 - q^2 \sin^2 x)}} \\
&\quad = \frac{(1 - p^2)^{\frac{3}{2}}}{3 (q^2 - p^2)^2} \left[ \frac{(2 + p^2 - 3q^2)(1 - q^2)}{(1 - p^2)^2} F\left( \alpha, \sqrt{\frac{q^2 - p^2}{1 - p^2}} \right) \right. \\
&\quad \left. + \ 2 \frac{2q^2 - p^2 - 1}{1 - p^2} E\left( \alpha, \sqrt{\frac{q^2 - p^2}{1 - p^2}} \right) \right] + \frac{(1 - p^2) \sin x \cos x \sqrt{1 - q^2 \sin^2 x}}{3 (q^2 - p^2) \sqrt{(1 - p^2 \sin^2 x)^3}} \\
&\quad \left[ 0 < p^2 < q^2 < 1, \quad 0 < x \le \frac{\pi}{2} \right] \quad \text{BY (284.05)}
\end{aligned}$$

7. $$\begin{aligned}
&\int \frac{dx}{1 - p^2 \sin^2 x} \sqrt{\frac{1 - q^2 \sin^2 x}{1 - p^2 \sin^2 x}} = \frac{1}{\sqrt{1 - p^2}} E\left( \alpha, \sqrt{\frac{q^2 - p^2}{1 - p^2}} \right) \\
&\quad \left[ 0 < p^2 < q^2 < 1, \quad 0 < x \le \frac{\pi}{2} \right] \\
&\quad \text{BY (284.01)}
\end{aligned}$$

8. $$\begin{aligned}
&\int \sqrt{\frac{1 - p^2 \sin^2 x}{(1 - q^2 \sin^2 x)^3}} \, dx = \frac{\sqrt{1 - p^2}}{1 - q^2} E\left( \alpha, \sqrt{\frac{q^2 - p^2}{1 - p^2}} \right) - \frac{q^2 - p^2}{1 - q^2} \frac{\sin x \cos x}{\sqrt{(1 - p^2 \sin^2 x)(1 - q^2 \sin^2 x)}} \\
&\quad \left[ 0 < p^2 < q^2 < 1, \quad 0 < x \le \frac{\pi}{2} \right]. \\
&\quad \text{BY (284.04)}
\end{aligned}$$

9. $$\begin{aligned}
&\int \frac{dx}{1 + (p^2 r^2 - p^2 - r^2) \sin^2 x} \sqrt{\frac{1 - p^2 \sin^2 x}{1 - q^2 \sin^2 x}} = \frac{1}{\sqrt{1 - p^2}} \Pi\left( \alpha, r^2, \sqrt{\frac{q^2 - p^2}{1 - p^2}} \right) \\
&\quad \left[ 0 < p^2 < q^2 < 1, \quad 0 < x \le \frac{\pi}{2} \right]. \\
&\quad \text{BY (284.02)}
\end{aligned}$$

**2.617** Notation: $\alpha = \arcsin \sqrt{\dfrac{\sqrt{b^2 + c^2} - b \sin x - c \cos x}{2 \sqrt{b^2 + c^2}}}, \quad r = \sqrt{\dfrac{2 \sqrt{b^2 + c^2}}{a + \sqrt{b^2 + c^2}}}.$

1. $$\begin{aligned}
&\int \frac{dx}{\sqrt{a + b \sin x + c \cos x}} \\
&\quad = -\frac{2}{\sqrt{a + \sqrt{b^2 + c^2}}} F(\alpha, r) \\
&\quad \left[ 0 < \sqrt{b^2 + c^2} < a, \quad \arcsin \frac{b}{\sqrt{b^2 + c^2}} - \pi \le x < \arcsin \frac{b}{\sqrt{b^2 + c^2}} \right] \quad \text{BY (294.00)} \\
&\quad = -\frac{\sqrt{2}}{\sqrt[4]{b^2 + c^2}} F(\alpha, r) \\
&\quad \left[ 0 < |a| < \sqrt{b^2 + c^2}, \quad \arcsin \frac{b}{\sqrt{b^2 + c^2}} - \arccos\left( -\frac{a}{\sqrt{b^2 + c^2}} \right) \le x < \arcsin \frac{b}{\sqrt{b^2 + c^2}} \right] \quad \text{BY (293.00)}
\end{aligned}$$
