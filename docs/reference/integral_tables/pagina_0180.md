# Rational functions of hyperbolic functions
**131** ... **2.459**

**2.457**

1. $$\int \frac{(A + B \cosh x)\, dx}{\cosh x\, (a + b \cosh x)} = \frac{1}{a} \left[ A \arctan \sinh x - (Ab - Ba) \int \frac{dx}{a + b \cosh x} \right]$$

(see **2.443** 3)

**2.458**

1. $$\begin{aligned} \int \frac{dx}{a + b \sinh^2 x} &= \frac{1}{\sqrt{a(b-a)}} \arctan \left( \sqrt{\frac{b}{a} - 1} \tanh x \right) & \left[ \frac{b}{a} > 1 \right] \\ &= \frac{1}{\sqrt{a(a-b)}} \operatorname{arctanh} \left( \sqrt{1 - \frac{b}{a}} \tanh x \right) & \left[ 0 < \frac{b}{a} < 1 \ \text{or} \ \frac{b}{a} < 0 \ \text{and} \ \sinh^2 x < -\frac{a}{b} \right] \\ &= \frac{1}{\sqrt{a(a-b)}} \operatorname{arccoth} \left( \sqrt{1 - \frac{b}{a}} \tanh x \right) & \left[ \frac{b}{a} < 0 \ \text{and} \ \sinh^2 x > -\frac{a}{b} \right] \end{aligned}$$

MZ 195

2. $$\begin{aligned} \int \frac{dx}{a + b \cosh^2 x} &= \frac{1}{\sqrt{-a(a+b)}} \arctan \left( \sqrt{-\left(1 + \frac{b}{a}\right)} \coth x \right) & \left[ \frac{b}{a} < -1 \right] \\ &= \frac{1}{\sqrt{a(a+b)}} \operatorname{arctanh} \left( \sqrt{1 + \frac{b}{a}} \coth x \right) & \left[ -1 < \frac{b}{a} < 0 \ \text{and} \ \cosh^2 x > -\frac{a}{b} \right] \\ &= \frac{1}{\sqrt{a(a+b)}} \operatorname{arccoth} \left( \sqrt{1 + \frac{b}{a}} \coth x \right) & \left[ \frac{b}{a} > 0 \ \text{or} \ -1 < \frac{b}{a} < 0 \ \text{and} \ \cosh^2 x < -\frac{a}{b} \right] \end{aligned}$$

MZ 202

For $a^2 = b^2 = 1$:

3. $$\int \frac{dx}{1 + \sinh^2 x} = \tanh x$$

4. $$\begin{aligned} \int \frac{dx}{1 - \sinh^2 x} &= \frac{1}{\sqrt{2}} \operatorname{arctanh} \left( \sqrt{2} \tanh x \right) & \left[ \sinh^2 x < 1 \right] \\ &= \frac{1}{\sqrt{2}} \operatorname{arccoth} \left( \sqrt{2} \tanh x \right) & \left[ \sinh^2 x > 1 \right] \end{aligned}$$

5. $$\int \frac{dx}{1 + \cosh^2 x} = \frac{1}{\sqrt{2}} \operatorname{arccoth} \left( \sqrt{2} \coth x \right)$$

6. $$\int \frac{dx}{1 - \cosh^2 x} = \coth x$$

**2.459**

1. $$\int \frac{dx}{(a + b \sinh^2 x)^2} = \frac{1}{2a(b-a)} \left[ \frac{b \sinh x \cosh x}{a + b \sinh^2 x} + (b - 2a) \int \frac{dx}{a + b \sinh^2 x} \right]$$

(see **2.458** 1)

MZ 196
