# Forms containing the binomial $1 \pm x^n$
**75** ... **2.145**

where

$$\begin{aligned} P_k &= \frac{1}{2} \ln \left( x^2 - 2x \cos \left( \frac{2k+1}{n} \pi \right) + 1 \right) \\ Q_k &= \arctan \frac{x \sin \left( \frac{2k+1}{n} \pi \right)}{1 - x \cos \left( \frac{2k+1}{n} \pi \right)} = \arctan \frac{x - \cos \left( \frac{2k+1}{n} \pi \right)}{\sin \left( \frac{2k+1}{n} \pi \right)} \end{aligned}$$

**2.143**

1. $$\int \frac{dx}{1-x} = -\ln(1-x)$$

2. $$\int \frac{dx}{1-x^2} = \frac{1}{2} \ln \frac{1+x}{1-x} = \operatorname{arctanh} x \qquad [-1 < x < 1] \qquad (\text{see also } \mathbf{2.141}\ 1)$$

3. $$\int \frac{dx}{x^2-1} = \frac{1}{2} \ln \frac{x-1}{x+1} = -\operatorname{arccoth} x \qquad [x > 1, \quad x < -1]$$

4. $$\int \frac{dx}{1-x^3} = \frac{1}{3} \ln \frac{\sqrt{1+x+x^2}}{1-x} + \frac{1}{\sqrt{3}} \arctan \frac{x\sqrt{3}}{2+x} \qquad (\text{see also } \mathbf{2.126}\ 1)$$

5. $$\int \frac{dx}{1-x^4} = \frac{1}{4} \ln \frac{1+x}{1-x} + \frac{1}{2} \arctan x = \frac{1}{2} (\operatorname{arctanh} x + \arctan x)$$

(see also **2.132** 1)

**2.144**

1. $$\int \frac{dx}{1-x^n} = \frac{1}{n} \ln \frac{1+x}{1-x} - \frac{2}{n} \sum_{k=1}^{\frac{n}{2}-1} P_k \cos \frac{2k}{n} \pi + \frac{2}{n} \sum_{k=1}^{\frac{n}{2}-1} Q_k \sin \frac{2k}{n} \pi$$

for $n$ a positive even number TI (47)

where $P_k = \frac{1}{2} \ln \left( x^2 + 2x \cos \frac{2k+1}{n} \pi + 1 \right)$, $\quad Q_k = \arctan \frac{x + \cos \frac{2k+1}{n} \pi}{\sin \frac{2k+1}{n} \pi}$

2. $$\int \frac{dx}{1-x^n} = -\frac{1}{n} \ln(1-x) + \frac{2}{n} \sum_{k=0}^{\frac{n-3}{2}} P_k \cos \frac{2k+1}{n} \pi + \frac{2}{n} \sum_{k=0}^{\frac{n-3}{2}} Q_k \sin \frac{2k+1}{n} \pi$$

for $n$ a positive odd number TI (49)

where $P_k = \frac{1}{2} \ln \left( x^2 - 2x \cos \frac{2k}{n} \pi + 1 \right)$, $\quad Q_k = \arctan \frac{x - \cos \frac{2k}{n} \pi}{\sin \frac{2k}{n} \pi}$

**2.145**

1. $$\int \frac{x \, dx}{1+x} = x - \ln(1+x)$$

2. $$\int \frac{x \, dx}{1+x^2} = \frac{1}{2} \ln \left( 1+x^2 \right)$$

3. $$\int \frac{x \, dx}{1+x^3} = -\frac{1}{6} \ln \frac{(1+x)^2}{1-x+x^2} + \frac{1}{\sqrt{3}} \arctan \frac{2x-1}{\sqrt{3}} \qquad (\text{see also } \mathbf{2.126}\ 2)$$
