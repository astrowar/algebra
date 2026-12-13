# Hyperbolic Functions
**130** ... **2.453**

where

GU (351)(24)

$$f(x) = \begin{aligned}
&= \frac{1}{2\sqrt{b^2 - ac}} \ln \frac{c \tanh x + b - \sqrt{b^2 - ac}}{c \tanh x + b + \sqrt{b^2 - ac}} \qquad [b^2 > ac] \\
&= \frac{1}{\sqrt{ac - b^2}} \arctan \frac{c \tanh x + b}{\sqrt{ac - b^2}} \qquad [b^2 < ac] \\
&= -\frac{1}{c \tanh x + b} \qquad [b^2 = ac]
\end{aligned}$$

**2.453**

1. $$\int \frac{(A + B \sinh x)\, dx}{\sinh x\, (a + b \sinh x)} = \frac{1}{a} \left[ A \ln \left| \tanh \frac{x}{2} \right| + (aB - bA) \int \frac{dx}{a + b \sinh x} \right]$$

(see **2.441 3**)

2. $$\int \frac{(A + B \sinh x)\, dx}{\sinh x\, (a + b \cosh x)} = \frac{A}{a^2 - b^2} \left( a \ln \left| \tanh \frac{x}{2} \right| + b \ln \left| \frac{a + b \cosh x}{\sinh x} \right| \right) + B \int \frac{dx}{a + b \cosh x}$$

(see **2.443 3**)

For $a^2 = b^2 = 1$:

3. $$\int \frac{(A + B \sinh x)\, dx}{\sinh x\, (1 + \cosh x)} = \frac{A}{2} \left( \ln \left| \tanh \frac{x}{2} \right| - \frac{1}{2} \tanh^2 \frac{x}{2} \right) + B \tanh \frac{x}{2}$$

4. $$\int \frac{(A + B \sinh x)\, dx}{\sinh x\, (1 - \cosh x)} = \frac{A}{2} \left( -\ln \left| \coth \frac{x}{2} \right| + \frac{1}{2} \coth^2 \frac{x}{2} \right) + B \coth \frac{x}{2}$$

**2.454**

1. $$\int \frac{(A + B \sinh x)\, dx}{\cosh x\, (a + b \sinh x)} = \frac{1}{a^2 + b^2} \left[ (Aa + Bb) \arctan (\sinh x) + (Ab - Ba) \ln \left| \frac{a + b \sinh x}{\cosh x} \right| \right]$$

2. $$\int \frac{(A + B \sinh x)\, dx}{\sinh x\, (a + b \sinh x)} = \frac{1}{a} \left( A \ln \left| \tanh \frac{x}{2} \right| + B \ln \left| \frac{\sinh x}{a + b \sinh x} \right| - Ab \int \frac{dx}{a + b \sinh x} \right)$$

(see **2.441 3**)

**2.455**

1. $$\int \frac{(A + B \cosh x)\, dx}{\sinh x\, (a + b \cosh x)} = \frac{1}{a^2 - b^2} \left[ (Aa + Bb) \ln \left| \tanh \frac{x}{2} \right| + (Ab - Ba) \ln \left| \frac{a + b \cosh x}{\sinh x} \right| \right]$$

For $a^2 = b^2 = 1$:

2. $$\int \frac{(A + B \cosh x)\, dx}{\sinh x\, (1 + \cosh x)} = \frac{A + B}{2} \ln \left| \tanh \frac{x}{2} \right| - \frac{A - B}{4} \tanh^2 \frac{x}{2}$$

3. $$\int \frac{(A + B \cosh x)\, dx}{\sinh x\, (1 - \cosh x)} = \frac{A + B}{4} \coth^2 \frac{x}{2} - \frac{A - B}{2} \ln \coth \frac{x}{2}$$

**2.456**

$$\int \frac{(A + B \cosh x)\, dx}{\cosh x\, (a + b \sinh x)} = \frac{A}{a^2 + b^2} \left[ a \arctan (\sinh x) + b \ln \left| \frac{a + b \sinh x}{\cosh x} \right| \right] + B \int \frac{dx}{a + b \sinh x}$$

(see **2.441 3**)
