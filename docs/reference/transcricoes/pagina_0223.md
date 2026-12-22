# Trigonometric Functions
**174** ... **2.558**

2.$^{6}$ $$\int \frac{\sin x \, dx}{a \sin x + b \cos x} = \frac{ax - b \ln \sin\left(x + \arctan \frac{b}{a}\right)}{a^2 + b^2}$$

3. $$\int \frac{\cos x \, dx}{a \cos x + b \sin x} = \frac{ax + b \ln \sin\left(x + \arctan \frac{a}{b}\right)}{a^2 + b^2}$$ MZ 174a

4. $$\int \frac{dx}{a \cos x + b \sin x} = \frac{\ln \tan\left[\frac{1}{2}\left(x + \arctan \frac{a}{b}\right)\right]}{\sqrt{a^2 + b^2}}$$

5. $$\int \frac{dx}{(a \cos x + b \sin x)^2} = -\frac{\cot\left(x + \arctan \frac{a}{b}\right)}{a^2 + b^2} = +\frac{1}{a^2 + b^2} \cdot \frac{a \sin x - b \cos x}{a \cos x + b \sin x}$$ MZ 174a

**2.558**

1. $$\begin{aligned}
&\int \frac{A + B \cos x + C \sin x}{(a + b \cos x + c \sin x)^n} \, dx \\
&\quad = \frac{(Bc - Cb) + (Ac - Ca)\cos x - (Ab - Ba)\sin x}{(n-1)(a^2 - b^2 - c^2)(a + b \cos x + c \sin x)^{n-1}} + \frac{1}{(n-1)(a^2 - b^2 - c^2)} \\
&\qquad \times \int \frac{(n-1)(Aa - Bb - Cc) - (n-2)\left[(Ab - Ba)\cos x - (Ac - Ca)\sin x\right]}{(a + b \cos x + c \sin x)^{n-1}} \, dx \\
&\qquad [n \neq 1, \quad a^2 \neq b^2 + c^2] \\
&\quad = \frac{Cb - Bc + Ca \cos x - Ba \sin x}{(n-1)a(a + b \cos x + c \sin x)^n} + \left(\frac{A}{a} + \frac{n(Bb + Cc)}{(n-1)a^2}\right)(-c \cos x + b \sin x) \\
&\qquad \times \frac{(n-1)!}{(2n-1)!!} \sum_{k=0}^{n-1} \frac{(2n - 2k - 3)!!}{(n - k - 1)! a^k} \cdot \frac{1}{(a + b \cos x + c \sin x)^{n-k}} \\
&\qquad [n \neq 1, \quad a^2 = b^2 + c^2]
\end{aligned}$$

For $n = 1$:

2.$^{11}$ $$\begin{aligned}
&\int \frac{A + B \cos x + C \sin x}{a + b \cos x + c \sin x} \, dx = \frac{Bc - Cb}{b^2 + c^2} \ln{(a + b \cos x + c \sin x)} + \frac{Bb + Cc}{b^2 + c^2}x \\
&\qquad + \left(A - \frac{Bb + Cc}{b^2 + c^2}a\right) \int \frac{dx}{a + b \cos x + c \sin x}
\end{aligned}$$
(see **2.558** 4)

GU (331)(18)

3. $$\int \frac{dx}{(a + b \cos x + c \sin x)^n} = \int \frac{d(x - \alpha)}{[a + r \cos(x - \alpha)]^n},$$
where $b = r \cos \alpha$, $c = r \sin \alpha$ (see **2.554** 3)

4. $$\begin{aligned}
&\int \frac{dx}{a + b \cos x + c \sin x} \\
&\quad = \frac{2}{\sqrt{a^2 - b^2 - c^2}} \arctan \frac{(a - b)\tan \frac{x}{2} + c}{\sqrt{a^2 - b^2 - c^2}} \quad [a^2 > b^2 + c^2] \quad \text{TI (253), FI II 94} \\
&\quad = \frac{1}{\sqrt{b^2 + c^2 - a^2}} \ln \frac{(a - b)\tan \frac{x}{2} + c - \sqrt{b^2 + c^2 - a^2}}{(a - b)\tan \frac{x}{2} + c + \sqrt{b^2 + c^2 - a^2}} \quad [a^2 < b^2 + c^2] \quad \text{TI (253)a} \\
&\quad = \frac{1}{c} \ln \left(a + c \cdot \tan \frac{x}{2}\right) \quad [a = b] \\
&\quad = \frac{-2}{c + (a - b)\tan \frac{x}{2}} \quad [a^2 = b^2 + c^2] \quad \text{TI (253)a}
\end{aligned}$$
