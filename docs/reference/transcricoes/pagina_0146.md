# Forms containing $\sqrt{a+bx+cx^2}$ and $x^n$
**97** ... **2.267**

**2.266**$^8$
$$\begin{aligned}
\int \frac{dx}{x\sqrt{R}} &= -\frac{1}{\sqrt{a}} \ln \frac{2a+bx+2\sqrt{aR}}{x} & [a > 0] & \quad \text{TI (137)} \\
&= \frac{1}{\sqrt{-a}} \arcsin \frac{2a+bx}{x\sqrt{b^2-4ac}} & [a < 0,\quad \Delta < 0] & \quad \text{TI (138)} \\
&= \frac{1}{\sqrt{-a}} \arctan \frac{2a+bx}{2\sqrt{-a}\sqrt{R}} & [a < 0] & \quad \text{LA 178 (6)a} \\
&= -\frac{1}{\sqrt{a}} \operatorname{arcsinh} \frac{2a+bx}{x\sqrt{\Delta}} & [a > 0,\quad \Delta > 0] & \quad \text{DW} \\
&= -\frac{1}{\sqrt{a}} \operatorname{arctanh} \frac{2a+bx}{2\sqrt{a}\sqrt{R}} & [a > 0] \\
&= \frac{1}{\sqrt{a}} \ln \frac{x}{2a+bx} & [a > 0,\quad \Delta = 0] \\
&= -\frac{2\sqrt{bx+cx^2}}{bx} & [a = 0,\quad b \neq 0] & \quad \text{LA 170 (16)} \\
&= \frac{1}{\sqrt{a}} \operatorname{arccosh} \left( \frac{2a+bx}{x\sqrt{-\Delta}} \right) & [a > 0,\ \Delta < 0]
\end{aligned}$$

**2.267**

1. $$\int \frac{\sqrt{R}\,dx}{x} = \sqrt{R} + a \int \frac{dx}{x\sqrt{R}} + \frac{b}{2} \int \frac{dx}{\sqrt{R}}$$
(see **2.261** and **2.266**)

2. $$\int \frac{\sqrt{R}\,dx}{x^2} = -\frac{\sqrt{R}}{x} + \frac{b}{2} \int \frac{dx}{x\sqrt{R}} + c \int \frac{dx}{\sqrt{R}}$$
(see **2.261** and **2.266**)

For $a = 0$

$$\int \frac{\sqrt{bx+cx^2}}{x^2}\,dx = -\frac{2\sqrt{bx+cx^2}}{x} + c \int \frac{dx}{\sqrt{bx+cx^2}}$$
(see **2.261**)

3. $$\int \frac{\sqrt{R}\,dx}{x^3} = -\left( \frac{1}{2x^2} + \frac{b}{4ax} \right) \sqrt{R} - \left( \frac{b^2}{8a} - \frac{c}{2} \right) \int \frac{dx}{x\sqrt{R}}$$
(see **2.266**)

For $a = 0$

$$\int \frac{\sqrt{bx+cx^2}}{x^3}\,dx = -\frac{2\sqrt{(bx+cx^2)^3}}{3bx^3}$$

4. $$\int \frac{\sqrt{R^3}}{x}\,dx = \frac{\sqrt{R^3}}{3} + \frac{2bcx + b^2 + 8ac}{8c}\sqrt{R} + a^2 \int \frac{dx}{x\sqrt{R}} + \frac{b\left(12ac - b^2\right)}{16c} \int \frac{dx}{\sqrt{R}}$$
(see **2.261** and **2.266**)

5. $$\int \frac{\sqrt{R^3}}{x^2}\,dx = -\frac{\sqrt{R^5}}{ax} + \frac{cx+b}{a}\sqrt{R^3} + \frac{3}{4}(2cx+3b)\sqrt{R} + \frac{3}{2}ab \int \frac{dx}{x\sqrt{R}} + \frac{3\left(4ac+b^2\right)}{8} \int \frac{dx}{\sqrt{R}}$$
(see **2.261** and **2.266**)

For $a = 0$

$$\int \frac{\sqrt{(bx+cx^2)^3}}{x^2} = \frac{\sqrt{(bx+cx^2)^3}}{2x} + \frac{3b}{4}\sqrt{bx+cx^2} + \frac{3b^2}{8} \int \frac{dx}{\sqrt{bx+cx^2}}$$
(see **2.261**)
