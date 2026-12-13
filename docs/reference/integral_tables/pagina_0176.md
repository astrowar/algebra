# Rational functions of hyperbolic functions
**127** ... **2.449**

**2.446**

1. $$\begin{aligned}
\int \frac{A + B \cosh x}{(\varepsilon + \cosh x)^n}\, dx
&= \frac{B \sinh x}{(1-n)(\varepsilon + \cosh x)^n} + \left(\varepsilon A + \frac{n}{n-1}B\right)\frac{(n-1)!}{(2n-1)!!}\sinh x \sum_{k=0}^{n-1} \frac{(2n-2k-3)!!}{(n-k-1)!} \\
&\quad\times \frac{\varepsilon^h}{(\varepsilon + \cosh x)^{n-k}}
\end{aligned}$$
$$[\varepsilon = \pm 1, \quad n > 1]$$

For $n = 1$:

2. $$\int \frac{A + B \cosh x}{\varepsilon + \cosh x}\, dx = Bx + (\varepsilon A - B)\frac{\cosh x - \varepsilon}{\sinh x} \qquad [\varepsilon = \pm 1]$$

**2.447**

1. $$\begin{aligned}
\int \frac{\sinh x \, dx}{a \cosh x + b \sinh x} &= \frac{a \ln \cosh \left(x + \operatorname{arctanh} \frac{b}{a}\right) bx}{a^2 - b^2} \\
&= \frac{bx - a \ln \sinh \left(x + \operatorname{arctanh} \frac{a}{b}\right)}{b^2 - a^2}
\end{aligned}$$
$$[a > |b|]$$
$$[b > |a|]$$

MZ 215

For $a = b = 1$:

2. $$\int \frac{\sinh x \, dx}{\cosh x + \sinh x} = \frac{x}{2} + \frac{1}{4}e^{-2x}$$

For $a = -b = 1$:

3. $$\int \frac{\sinh x \, dx}{\cosh x - \sinh x} = -\frac{x}{2} + \frac{1}{4}e^{2x}$$

MZ 215

**2.448**

1. $$\begin{aligned}
\int \frac{\cosh x \, dx}{a \cosh x + b \sinh x} &= \frac{ax - b \ln \cosh \left(x + \operatorname{arctanh} \frac{b}{a}\right)}{a^2 - b^2} \\
&= \frac{-ax + b \ln \sinh \left(x + \operatorname{arctanh} \frac{a}{b}\right)}{b^2 - a^2}
\end{aligned}$$
$$[a > |b|]$$
$$[b > |a|]$$

For $a = b = 1$:

2. $$\int \frac{\cosh x \, dx}{\cosh x + \sinh x} = \frac{x}{2} - \frac{1}{4}e^{-2x}$$

For $a = -b = 1$:

3. $$\int \frac{\cosh x \, dx}{\cosh x - \sinh x} = \frac{x}{2} + \frac{1}{4}e^{2x}$$

MZ 214, 215

**2.449**

1.$^6$ $$\begin{aligned}
\int \frac{dx}{(a \cosh x + b \sinh x)^n} &= \frac{1}{\sqrt{(a^2 - b^2)^n}} \int \frac{dx}{\sinh^n \left(x + \operatorname{arctanh} \frac{b}{a}\right)} \\
&= \frac{1}{\sqrt{(b^2 - a^2)^n}} \int \frac{dx}{\cosh^n \left(x + \operatorname{arctanh} \frac{a}{b}\right)}
\end{aligned}$$
$$[a > |b|]$$
$$[b > |a|]$$
