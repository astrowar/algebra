# Rational functions of sine and cosine
**173** ... **2.557**

For $n = 1$:

2. $$\int \frac{A + B \cos x}{a + b \cos x}\, dx = \frac{B}{b}x + \frac{Ab - aB}{b}\int \frac{dx}{a + b \cos x} \quad \text{(see \textbf{2.553} 3)} \quad \text{TI (341)}$$

3. $$\begin{aligned}
\int \frac{dx}{(a + b \cos x)^n} &= -\frac{1}{(n-1)(a^2 - b^2)}\left\{ \frac{b \sin x}{(a + b \cos x)^{n-1}} \right. \\
&\quad \left. - \int \frac{(n-1)a - (n-2)b \cos x}{(a + b \cos x)^{n-1}}\, dx \right\} \quad \text{(see \textbf{2.554} 1)} \quad \text{TI (354)}
\end{aligned}$$

In integrating the functions in formulas **2.551** 3 and **2.553** 3, we may not take the integration over points at which the integrand becomes infinite, that is, over the points $x = \arcsin\left(-\frac{a}{b}\right)$ in formula **2.551** 3 or over the points $x = \arccos\left(-\frac{a}{b}\right)$ in formula **2.553** 3.

**2.555** Formulas **2.551** 3 and **2.553** 3 are not applicable for $a^2 = b^2$. Instead, we may use the following formulas in these cases:

1. $$\begin{aligned}
\int \frac{A + B \sin x}{(1 \pm \sin x)^n}\, dx &= -\frac{1}{2^{n-1}}\left\{ 2B \sum_{k=0}^{n-2} \binom{n-2}{k} \frac{\tan^{2k+1}\left(\frac{\pi}{4} \mp \frac{x}{2}\right)}{2k+1} \right. \\
&\quad \left. \pm (A \mp B) \sum_{k=0}^{n-1} \binom{n-1}{k} \frac{\tan^{2k+1}\left(\frac{\pi}{4} \mp \frac{x}{2}\right)}{2k+1} \right\} \quad \text{TI (361)a}
\end{aligned}$$

2. $$\begin{aligned}
\int \frac{A + B \cos x}{(1 \pm \cos x)^n}\, dx &= \frac{1}{2^{n-1}}\left\{ 2B \sum_{k=0}^{n-2} \binom{n-2}{k} \frac{\tan^{2k+1}\left[\frac{\pi}{4} \mp \left(\frac{\pi}{4} - \frac{x}{2}\right)\right]}{2k+1} \right. \\
&\quad \left. \pm (A \mp B) \sum_{k=0}^{n-1} \binom{n-1}{k} \frac{\tan^{2k+1}\left[\frac{\pi}{4} \mp \left(\frac{\pi}{4} - \frac{x}{2}\right)\right]}{2k+1} \right\} \quad \text{TI (356)}
\end{aligned}$$

For $n = 1$:

3.$^{11}$ $$\int \frac{A + B \sin x}{1 \pm \sin x}\, dx = \pm Bx + (B \mp A)\tan\left(\frac{\pi}{4} \mp \frac{x}{2}\right) \quad \text{TI (250)}$$

4. $$\int \frac{A + B \cos x}{1 \pm \cos x}\, dx = \pm Bx \pm (A \mp B)\tan\left[\frac{\pi}{4} \mp \left(\frac{\pi}{4} - \frac{x}{2}\right)\right] \quad \text{TI (248)}$$

**2.556**

1. $$\int \frac{(1 - a^2)\, dx}{1 - 2a \cos x + a^2} = 2 \arctan\left(\frac{1+a}{1-a}\tan\frac{x}{2}\right) \quad [0 < a < 1,\quad |x| < \pi] \quad \text{FI II 93}$$

2. $$\int \frac{(1 - a \cos x)\, dx}{1 - 2a \cos x + a^2} = \frac{x}{2} + \arctan\left(\frac{1+a}{1-a}\tan\frac{x}{2}\right) \quad [0 < a < 1,\quad |x| < \pi] \quad \text{FI II 93}$$

**2.557**

1. $$\int \frac{dx}{(a \cos x + b \sin x)^n} = \frac{1}{\sqrt{(a^2 + b^2)^n}}\int \frac{dx}{\sin^n\left(x + \arctan\frac{a}{b}\right)} \quad \text{(see \textbf{2.515})} \quad \text{MZ 173a}$$
