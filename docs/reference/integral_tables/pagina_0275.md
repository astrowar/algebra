# Trigonometric Functions
**226** ... **2.655**

**2.655** Integrals containing $\sin x^2$ and $\cos x^2$

In integrals containing $\sin x^2$ and $\cos x^2$, it is expedient to make the substitution $x^2 = u$.

1. $$\int x^p \sin x^2 \, dx = -\frac{x^{p-1}}{2} \cos x^2 + \frac{p-1}{2} \int x^{p-2} \cos x^2 \, dx$$

2. $$\int x^p \cos x^2 \, dx = \frac{x^{p-1}}{2} \sin x^2 - \frac{p-1}{2} \int x^{p-2} \sin x^2 \, dx$$

3. $$\begin{aligned} \int x^n \sin x^2 \, dx = (n-1)!! \left\{ \sum_{k=1}^{r} (-1)^k \left[ \frac{x^{n-4k+3} \cos x^2}{2^{2k-1} (n-4k+3)!!} - \frac{x^{n-4k+1} \sin x^2}{2^{2k} (n-4k+1)!!} \right] \right. \\ \left. + \frac{(-1)^r}{2^{2r} (n-4r-1)!!} \int x^{n-4r} \sin x^2 \, dx \right\} \end{aligned}$$

$$\left[ r = \left\lfloor \frac{n}{4} \right\rfloor \right]$$ GU (336)(4a)

4. $$\begin{aligned} \int x^n \cos x^2 \, dx = (n-1)!! \left\{ \sum_{k=1}^{r} (-1)^{k-1} \left[ \frac{x^{n-4k+3} \sin x^2}{2^{2k-1} (n-4k+3)!!} + \frac{x^{n-4k+1} \cos x^2}{2^{2k} (n-4k+1)!!} \right] \right. \\ \left. + \frac{(-1)^r}{2^{2r} (n-4r-1)!!} \int x^{n-4r} \cos x^2 \, dx \right\} \end{aligned}$$

$$\left[ r = \left\lfloor \frac{n}{4} \right\rfloor \right]$$ GU (336)(5a)

5. $$\int x \sin x^2 \, dx = -\frac{\cos^2 x}{2}$$

6. $$\int x \cos x^2 \, dx = -\frac{\sin^2 x}{2}$$

7. $$\int x^2 \sin x^2 \, dx = -\frac{x}{2} \cos x^2 + \frac{1}{2} \sqrt{\frac{\pi}{2}} \, C(x)$$

8. $$\int x^2 \cos x^2 \, dx = \frac{x}{2} \sin x^2 - \frac{1}{2} \sqrt{\frac{\pi}{2}} \, S(x)$$

9. $$\int x^3 \sin x^2 \, dx = -\frac{x^2}{2} \cos x^2 + \frac{1}{2} \sin x^2$$

10. $$\int x^3 \cos x^2 \, dx = \frac{x^2}{2} \sin x^2 + \frac{1}{2} \cos x^2$$
