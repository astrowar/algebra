# Rational functions of sine and cosine
**177** ... **2.563**

**2.562**

1. $$\begin{aligned}
\int \frac{dx}{a+b \sin^2 x} &= \frac{\operatorname{sign} a}{\sqrt{a(a+b)}} \arctan \left( \sqrt{\frac{a+b}{a}} \tan x \right) & \left[ \frac{b}{a} > -1 \right] \\
&= \frac{\operatorname{sign} a}{\sqrt{-a(a+b)}} \operatorname{arctanh} \left( \sqrt{-\frac{a+b}{a}} \tan x \right) & \left[ \frac{b}{a} < -1, \quad \sin^2 x < -\frac{a}{b} \right] \\
&= \frac{\operatorname{sign} a}{\sqrt{-a(a+b)}} \operatorname{arccoth} \left( \sqrt{-\frac{a+b}{a}} \tan x \right) & \left[ \frac{b}{a} < -1, \quad \sin^2 x > -\frac{a}{b} \right]
\end{aligned}$$

MZ 155

2. $$\begin{aligned}
\int \frac{dx}{a+b \cos^2 x} &= \frac{-\operatorname{sign} a}{\sqrt{a(a+b)}} \arctan \left( \sqrt{\frac{a+b}{a}} \cot x \right) & \left[ \frac{b}{a} > -1 \right] \\
&= \frac{-\operatorname{sign} a}{\sqrt{-a(a+b)}} \operatorname{arctanh} \left( \sqrt{-\frac{a+b}{a}} \cot x \right) & \left[ \frac{b}{a} < -1, \quad \cos^2 x < -\frac{a}{b} \right] \\
&= \frac{-\operatorname{sign} a}{\sqrt{-a(a+b)}} \operatorname{arccoth} \left( \sqrt{-\frac{a+b}{a}} \cot x \right) & \left[ \frac{b}{a} < -1, \quad \cos^2 x > -\frac{a}{b} \right]
\end{aligned}$$

MZ 162

3. $$\int \frac{dx}{1+\sin^2 x} = \frac{1}{\sqrt{2}} \arctan \left( \sqrt{2} \tan x \right)$$

4. $$\int \frac{dx}{1-\sin^2 x} = \tan x$$

5. $$\int \frac{dx}{1+\cos^2 x} = -\frac{1}{\sqrt{2}} \arctan \left( \sqrt{2} \cot x \right)$$

6. $$\int \frac{dx}{1-\cos^2 x} = -\cot x$$

**2.563**

1. $$\int \frac{dx}{(a+b \sin^2 x)^2} = \frac{1}{2a(a+b)} \left[ (2a+b) \int \frac{dx}{a+b \sin^2 x} + \frac{b \sin x \cos x}{a+b \sin^2 x} \right]$$
(see **2.562** 1)

MZ 155

2. $$\int \frac{dx}{(a+b \cos^2 x)^2} = \frac{1}{2a(a+b)} \left[ (2a+b) \int \frac{dx}{a+b \cos^2 x} - \frac{b \sin x \cos x}{a+b \cos^2 x} \right]$$
(see **2.562** 2)

MZ 163
