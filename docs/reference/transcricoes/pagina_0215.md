# Trigonometric Functions
**166** ... **2.538**

3. $$\begin{aligned} \int \cos^p x \sin 2nx \, dx &= (-1)^n \left\{ \frac{\cos^{p+2} x}{p+2} \right. \\ &\quad + \sum_{k=1}^{n-1} (-1)^k \frac{(4n^2 - 2^2)(4n^2 - 4^2) \ldots [4n^2 - (2k)^2]}{(2k+1)!(2k+p+2)} \cos^{2k+p+2} x \left. \right\} \end{aligned}$$

TI (297)

$$\begin{aligned} &= \frac{\Gamma(p+1)}{\Gamma\left(\frac{p}{2} + n + 1\right)} \left\{ -\sum_{k=0}^{n-1} \frac{\Gamma\left(\frac{p}{2} + n - k\right)}{2^{k+1} \Gamma(p-k+1)} \cos^{p-k} x \cos(2n-k)x \right. \\ &\quad + \left. \frac{\Gamma\left(\frac{p}{2} + 1\right)}{2^n \Gamma(p-n+1)} \int \cos^{p-n} x \sin nx \, dx \right\} \end{aligned}$$

$[p \text{ is not equal to } -2, -4, \ldots, -2n]$

GU (332)(7b)a

**2.538**

1. $$\int \cos^p x \cos ax \, dx = \frac{1}{p+a} \left\{ \cos^p x \sin ax + p \int \cos^{p-1} x \cos(a-1)x \, dx \right\}$$

GU (332)(8a)

2. $$\begin{aligned} \int \cos^p x \cos(2n+1)x \, dx &= (-1)^n (2n+1) \left\{ \int \cos^{p+1} x \, dx \right. \\ &\quad + \sum_{k=1}^{n} (-1)^k \frac{[(2n+1)^2 - 1^2][(2n+1)^2 - 3^2] \ldots [(2n+1)^2 - (2k-1)^2]}{(2k+1)!} \\ &\quad \left. \times \int \cos^{2k+p+1} x \, dx \right\} \end{aligned}$$

TI (293)

$$\begin{aligned} &= \frac{\Gamma(p+1)}{\Gamma\left(\frac{p+3}{2} + n\right)} \left\{ \sum_{k=0}^{n-1} \frac{\Gamma\left(\frac{p+1}{2} + n - k\right)}{2^{k+1} \Gamma(p-k+1)} \cos^{p-k} x \sin(2n-k+1)x \right. \\ &\quad + \left. \frac{\Gamma\left(\frac{p+3}{2}\right)}{2^n \Gamma(p-n+1)} \int \cos^{p-n} x \cos(n+1)x \, dx \right\} \end{aligned}$$

GU (332)(8b)a
