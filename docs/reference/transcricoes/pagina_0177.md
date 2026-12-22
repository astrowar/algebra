# Hyperbolic Functions
**128** ... **2.451**

For $n = 1$:

2. $$\int \frac{dx}{a \cosh x + b \sinh x} = \frac{1}{\sqrt{a^2 - b^2}} \arctan \left| \sinh \left( x + \operatorname{arctanh} \frac{b}{a} \right) \right| \quad [a > |b|]$$
$$= \frac{1}{\sqrt{b^2 - a^2}} \ln \left| \tanh \frac{x + \operatorname{arctanh} \frac{a}{b}}{2} \right| \quad [b > |a|]$$

For $a = b = 1$:

3. $$\int \frac{ax}{\cosh x + \sinh x} = -e^{-x} = \sinh x - \cosh x$$

For $a = -b = 1$:

4. $$\int \frac{dx}{\cosh x - \sinh x} = e^x = \sinh x + \cosh x$$
MZ 214

**2.451**

1. $$\int \frac{A + B \cosh x + C \sinh x}{(a + b \cosh x + c \sinh x)^n} \, dx$$
$$= \frac{Bc - Cb + (Ac - Ca) \cosh x + (Ab - Ba) \sinh x}{(1 - n)(a^2 - b^2 + c^2)(a + b \cosh x + c \sinh x)^{n-1}} + \frac{1}{(n - 1)(a^2 - b^2 + c^2)}$$
$$\times \int \frac{(n - 1)(Aa - Bb + Cc) - (n - 2)(Ab - Ba) \cosh x - (n - 2)(Ac - Ca) \sinh x}{(a + b \cosh x + c \sinh x)^{n-1}} \, dx$$
$$[a^2 + c^2 \neq b^2]$$
$$= \frac{Bc - Cb - Ca \cosh x - Ba \sinh x}{(n - 1)a (a + b \cosh x + c \sinh x)^n} + \left[ \frac{A}{a} + \frac{n(Bb - Cc)}{(n - 1)a^2} \right] (c \cosh x + b \sinh x) \frac{(n - 1)!}{(2n - 1)!!}$$
$$\times \sum_{k=0}^{n-1} \frac{(2n - 2k - 3)!!}{(n - k - 1)! a^k} \frac{1}{(a + b \cosh x + c \sinh x)^{n-k}}$$
$$[a^2 + c^2 = b^2]$$

2. $$\int \frac{A + B \cosh x + C \sinh x}{a + b \cosh x + c \sinh x} \, dx = \frac{Cb - Bc}{b^2 - c^2} \ln (a + b \cosh x + c \sinh x)$$
$$+ \frac{Bb - Cc}{b^2 - c^2} x + \left( A - a \frac{Bb - Cc}{b^2 - c^2} \right) \int \frac{dx}{a + b \cosh x + c \sinh x}$$
$$[b^2 \neq c^2] \quad (\text{see } \mathbf{2.451}\ 4)$$

3. $$\int \frac{A + B \cosh x + C \sinh x}{a + b \cosh x \pm b \sinh x} \, dx = \frac{C \mp B}{2a} (\cosh x \mp \sinh x) + \left[ \frac{A}{a} - \frac{(B \mp C)b}{2a^2} \right] x$$
$$+ \left[ \frac{C \pm B}{2b} \pm \frac{A}{a} - \frac{(C \mp B)b}{2a^2} \right] \ln (a + b \cosh x \pm b \sinh x)$$
$$[ab \neq 0]$$
