# Forms containing the binomial $1 \pm x^n$
**77** ... **2.149**

3. $$\int \frac{x^m}{1+x^2}\, dx = \frac{x^{m-1}}{m-1} - \int \frac{x^{m-2}}{1+x^2}\, dx$$

4. $$\begin{aligned} \int \frac{x^m\, dx}{(1-x^2)^n} &= \frac{1}{2n-m-1}\,\frac{x^{m-1}}{(1-x^2)^{n-1}} - \frac{m-1}{2n-m-1} \int \frac{x^{m-2}\, dx}{(1-x^2)^n} \\ &= \frac{1}{2n-2}\,\frac{x^{m-1}}{(1-x^2)^{n-1}} - \frac{m-1}{2n-2} \int \frac{x^{m-2}\, dx}{(1-x^2)^{n-1}} \end{aligned}$$

LA 139 (33)

5. $$\int \frac{x^m\, dx}{1-x^2} = -\frac{x^{m-1}}{m-1} + \int \frac{x^{m-2}\, dx}{1-x^2}$$

**2.148**

1. $$\int \frac{dx}{x^m\left(1+x^2\right)^n} = -\frac{1}{m-1}\,\frac{1}{x^{m-1}\left(1+x^2\right)^{n-1}} - \frac{2n+m-3}{m-1} \int \frac{dx}{x^{m-2}\left(1+x^2\right)^n}$$

LA 139 (29)

For $m=1$

$$\int \frac{dx}{x\left(1+x^2\right)^n} = \frac{1}{2n-2}\,\frac{1}{\left(1+x^2\right)^{n-1}} + \int \frac{dx}{x\left(1+x^2\right)^{n-1}}$$

LA 139 (31)

For $m=1$ and $n=1$

$$\int \frac{dx}{x\left(1+x^2\right)} = \ln \frac{x}{\sqrt{1+x^2}}$$

2. $$\int \frac{dx}{x^m\left(1+x^2\right)} = -\frac{1}{(m-1)x^{m-1}} - \int \frac{dx}{x^{m-2}\left(1+x^2\right)}$$

3. $$\int \frac{dx}{\left(1+x^2\right)^n} = \frac{1}{2n-2}\,\frac{x}{\left(1+x^2\right)^{n-1}} + \frac{2n-3}{2n-2} \int \frac{dx}{\left(1+x^2\right)^{n-1}}$$

FI II 40

4. $$\int \frac{dx}{\left(1+x^2\right)^n} = \frac{x}{2n-1} \sum_{k=1}^{n-1} \frac{(2n-1)(2n-3)(2n-5) \cdots (2n-2k+1)}{2^k (n-1)(n-2) \ldots (n-k) \left(1+x^2\right)^{n-k}} + \frac{(2n-3)!!}{2^{n-1}(n-1)!} \arctan x$$

TI (91)

**2.149**

1. $$\int \frac{dx}{x^m\left(1-x^2\right)^n} = -\frac{1}{(m-1)x^{m-1}\left(1-x^2\right)^{n-1}} + \frac{2n+m-3}{m-1} \int \frac{dx}{x^{m-2}\left(1-x^2\right)^n}$$

LA 139 (34)

For $m=1$

$$\int \frac{dx}{x\left(1-x^2\right)^n} = \frac{1}{2(n-1)\left(1-x^2\right)^{n-1}} + \int \frac{dx}{x\left(1-x^2\right)^{n-1}}$$

LA 139 (36)

For $m=1$ and $n=1$

$$\int \frac{dx}{x\left(1-x^2\right)} = \ln \frac{x}{\sqrt{1-x^2}}$$

2. $$\int \frac{dx}{\left(1-x^2\right)^n} = \frac{1}{2n-2}\,\frac{x}{\left(1-x^2\right)^{n-1}} + \frac{2n-3}{2n-2} \int \frac{dx}{\left(1-x^2\right)^{n-1}}$$

LA 139 (35)

3. $$\int \frac{dx}{\left(1-x^2\right)^n} = \frac{x}{2n-1} \sum_{k=1}^{n-1} \frac{(2n-1)(2n-3)(2n-5) \ldots (2n-2k+1)}{2^k (n-1)(n-2) \ldots (n-k) \left(1-x^2\right)^{n-k}} + \frac{(2n-3)!!}{2^n \cdot (n-1)!} \ln \frac{1+x}{1-x}$$

TI (91)
