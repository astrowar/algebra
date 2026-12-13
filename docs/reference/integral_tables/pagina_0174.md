# Rational functions of hyperbolic functions
**125** ... **2.442**

24. $$\int \frac{\sinh 3x}{\cosh^3 x}\, dx = \frac{1}{2 \cosh^2 x} + 4 \ln \cosh x$$

25. $$\int \frac{\cosh 3x}{\sinh^n x}\, dx = \frac{4}{(3-n)\sinh^{n-3} x} + \frac{1}{(1-n)\sinh^{n-1} x}$$

For $n = 1$ and $n = 3$:

26. $$\int \frac{\cosh 3x}{\sinh x}\, dx = 2 \sinh^2 x + \ln \sinh x$$

27. $$\int \frac{\cosh 3x}{\sinh^3 x}\, dx = -\frac{1}{2 \sinh^2 x} + 4 \ln \sinh x$$

28. $$\int \frac{\cosh 3x}{\cosh x}\, dx = \sinh 2x - x$$

29. $$\int \frac{\cosh 3x}{\cosh^2 x}\, dx = 4 \sinh x - 3 \arcsin(\tanh x)$$

30. $$\int \frac{\cosh 3x}{\cosh^3 x}\, dx = 4x - 3 \tanh x$$

**2.44–2.45 Rational functions of hyperbolic functions**

**2.441**

1. $$\begin{aligned} \int \frac{A + B \sinh x}{(a + b \sinh x)^n}\, dx = \frac{aB - bA}{(n-1)\,(a^2 + b^2)} \cdot \frac{\cosh x}{(a + b \sinh x)^{n-1}} \\ + \frac{1}{(n-1)\,(a^2 + b^2)} \int \frac{(n-1)(aA + bB) + (n-2)(aB - bA)\sinh x}{(a + b \sinh x)^{n-1}}\, dx \end{aligned}$$

For $n = 1$:

2. $$\int \frac{A + B \sinh x}{a + b \sinh x}\, dx = \frac{B}{b} x - \frac{aB - bA}{b} \int \frac{dx}{a + b \sinh x} \quad (\text{see } \mathbf{2.441}\ 3)$$

3. $$\begin{aligned} \int \frac{dx}{a + b \sinh x} = \frac{1}{\sqrt{a^2 + b^2}} \ln \frac{a \tanh \frac{x}{2} - b + \sqrt{a^2 + b^2}}{a \tanh \frac{x}{2} - b - \sqrt{a^2 + b^2}} \\ = \frac{2}{\sqrt{a^2 + b^2}} \operatorname{arctanh} \frac{a \tanh \frac{x}{2} - b}{\sqrt{a^2 + b^2}} \end{aligned}$$

**2.442**

1. $$\int \frac{A + B \cosh x}{(a + b \sinh x)^n}\, dx = -\frac{B}{(n-1)\, b\, (a + b \sinh x)^{n-1}} + A \int \frac{dx}{(a + b \sinh x)^n}$$

For $n = 1$:

2. $$\int \frac{A + B \cosh x}{a + b \sinh x}\, dx = \frac{B}{b} \ln(a + b \sinh x) + A \int \frac{dx}{a + b \sinh x}$$

(see $\mathbf{2.441}$ 3)
