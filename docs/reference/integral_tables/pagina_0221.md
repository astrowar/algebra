# Trigonometric Functions
**172** ... **2.553**

3. $$\int \frac{dx}{(a+b\sin x)^n} = \frac{1}{(n-1)(a^2-b^2)} \left[ \frac{b\cos x}{(a+b\sin x)^{n-1}} \right.$$
$$\left. + \int \frac{(n-1)a-(n-2)b\sin x}{(a+b\sin x)^{n-1}}\,dx \right] \quad \text{(see \mathbf{2.551 1})}$$

TI (359)

**2.553**

1. $$\int \frac{A+B\sin x}{(a+b\cos x)^n}\,dx = \frac{B}{(n-1)b(a+b\cos x)^{n-1}} + A\int \frac{dx}{(a+b\cos x)^n}$$
$$\text{(see \mathbf{2.554 3})} \quad \text{TI (355)}$$

For $n=1$:

2. $$\int \frac{A+B\sin x}{a+b\cos x}\,dx = -\frac{B}{b}\ln(a+b\cos x) + A\int \frac{dx}{a+b\cos x}$$
$$\text{(see \mathbf{2.553 3}^*)} \quad \text{TI (343)}$$

3.* $$\begin{aligned} \int \frac{dx}{a+b\cos x} &= \frac{2}{\sqrt{a^2-b^2}} \arctan\left( \frac{(a-b)\tan\left(\frac{x}{2}\right)}{\sqrt{a^2-b^2}} \right) & \left[a^2 > b^2\right] \\ &= \frac{2}{\sqrt{a^2-b^2}} \ln \left| \frac{(b-a)\tan\left(\frac{x}{2}\right) + \sqrt{b^2-b^a}}{(b-a)\tan\left(\frac{x}{2}\right) - \sqrt{b^2-b^a}} \right| & \left[b^2 > a^2\right] \\ &= \frac{2}{\sqrt{b^2-a^2}} \operatorname{arctanh}\left( \frac{(a-b)\tan\left(\frac{x}{2}\right)}{\sqrt{b^2-a^2}} \right) & \left[b^2 > a^2, \quad \left|(b-a)\tan\left(\frac{x}{2}\right)\right| < \sqrt{b^2-a^2}\right] \\ &= \frac{2}{\sqrt{b^2-a^2}} \operatorname{arcoth}\left( \frac{(a-b)\tan\left(\frac{x}{2}\right)}{\sqrt{b^2-a^2}} \right) & \left[b^2 > a^2, \quad \left|(b-a)\tan\left(\frac{x}{2}\right)\right| > \sqrt{b^2-a^2}\right] \end{aligned}$$
$$\text{(compare with \mathbf{2.551 3})}$$

**2.554**

1. $$\int \frac{A+B\cos x}{(a+b\cos x)^n}\,dx = \frac{1}{(n-1)(a^2-b^2)} \left[ \frac{(aB-Ab)\sin x}{(a+b\cos x)^{n-1}} \right.$$
$$\left. + \int \frac{(Aa-bB)(n-1)+(n-2)(aB-bA)\cos x}{(a+b\cos x)^{n-1}}\,dx \right]$$

TI (353)
