# Trigonometric Functions
**228** ... **2.662**

integrals of the form $\int e^{ax} \cos^n x \, dx$ or $\int e^{ax} \sin^m x \, dx$, respectively.

**2.662**

1. $$\begin{aligned} \int e^{ax} \sin^n bx \, dx &= \frac{1}{a^2 + n^2 b^2} \left[ (a \sin bx - n b \cos bx)\, e^{ax} \sin^{n-1} bx \right. \\ &\quad \left. + n(n-1) b^2 \int e^{ax} \sin^{n-2} bx \, dx \right] \end{aligned}$$

2. $$\begin{aligned} \int e^{ax} \cos^n bx \, dx &= \frac{1}{a^2 + n^2 b^2} \left[ (a \cos bx + n b \sin bx)\, e^{ax} \cos^{n-1} bx \right. \\ &\quad \left. + n(n-1) b^2 \int e^{ax} \cos^{n-2} bx \, dx \right] \end{aligned}$$

3. $$\begin{aligned} \int e^{ax} \sin^{2m} bx \, dx &= \sum_{k=0}^{m-1} \frac{(2m)! \, b^{2k} e^{ax} \sin^{2m-2k-1} bx}{(2m-2k)! \left[a^2 + (2m)^2 b^2\right] \left[a^2 + (2m-2)^2 b^2\right] \cdots \left[a^2 + (2m-2k)^2 b^2\right]} \\ &\quad \times \left[a \sin bx - (2m-2k) b \cos bx\right] + \frac{(2m)! \, b^{2m} e^{ax}}{\left[a^2 + (2m)^2 b^2\right] \left[a^2 + (2m-2)^2 b^2\right] \cdots \left[a^2 + 4b^2\right] a} \\ &= \binom{2m}{m} \frac{e^{ax}}{2^{2m} a} + \frac{e^{ax}}{2^{2m-1}} \sum_{k=1}^{m} (-1)^k \binom{2m}{m-k} \frac{1}{a^2 + 4b^2 k^2} \left(a \cos 2bkx + 2bk \sin 2bkx\right) \end{aligned}$$

4. $$\begin{aligned} \int e^{ax} \sin^{2m+1} bx \, dx &= \sum_{k=0}^{m} \frac{(2m+1)! \, b^{2k} e^{ax} \sin^{2m-2k} bx \left[a \sin bx - (2m-2k+1) b \cos bx\right]}{(2m-2k+1)! \left[a^2 + (2m+1)^2 b^2\right] \left[a^2 + (2m-1)^2 b^2\right] \cdots \left[a^2 + (2m-2k+1)^2 b^2\right]} \\ &= \frac{e^{ax}}{2^{2m}} \sum_{k=0}^{m} \frac{(-1)^k}{a^2 + (2k+1)^2 b^2} \binom{2m+1}{m-k} \left[a \sin(2k+1) bx - (2k+1) b \cos(2k+1) bx\right] \end{aligned}$$

5.$^{8}$ $$\begin{aligned} \int e^{ax} \cos^{2m} bx \, dx &= \sum_{k=0}^{m-1} \frac{(2m)! \, b^{2k} e^{ax} \cos^{2m-2k-1} bx \left[a \cos bx + (2m-2k) b \sin bx\right]}{(2m-2k)! \left[a^2 + (2m)^2 b^2\right] \left[a^2 + (2m-2)^2 b^2\right] \cdots \left[a^2 + (2m-2k)^2 b^2\right]} \\ &\quad + \frac{(2m)! \, b^{2m} e^{ax}}{\left[a^2 + (2m)^2 b^2\right] \left[a^2 + (2m-2)^2 b^2\right] \cdots \left[a^2 + 4b^2\right] a} \\ &= \binom{2m}{m} \frac{e^{ax}}{2^{2m} a} + \frac{e^{ax}}{2^{2m-1}} \sum_{k=1}^{m} \binom{2m}{m-k} \frac{1}{a^2 + 4b^2 k^2} \left[a \cos 2kbx + 2kb \sin 2kbx\right] \end{aligned}$$

6. $$\begin{aligned} \int e^{ax} \cos^{2m+1} bx \, dx &= \sum_{k=0}^{m} \frac{(2m+1)! \, b^{2k} e^{ax} \cos^{2m-2k} bx}{(2m-2k+1)! \left[a^2 + (2m-1)^2 b^2\right] \cdots \left[a^2 + (2m-2k+1)^2 b^2\right]} \\ &= \frac{e^{ax}}{2^{2m}} \sum_{k=0}^{m} \binom{2m+1}{m-k} \frac{1}{a^2 + (2k+1)^2 b^2} \left[a \cos(2k+1) bx + (2k+1) b \sin(2k+1) bx\right] \end{aligned}$$

**2.663**

1. $$\int e^{ax} \sin bx \, dx = \frac{e^{ax} (a \sin bx - b \cos bx)}{a^2 + b^2}$$
