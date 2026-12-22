# Trigonometric functions and powers
**221** ... **2.643**

5. $$\int \frac{\sin^{2m} x}{x^2}\, dx = -\binom{2m}{m} \frac{1}{2^{2m} x} + \frac{(-1)^m}{2^{2m-1}} \sum_{k=0}^{m-1} (-1)^{k+1} \binom{2m}{k} \left\{ \frac{\cos(2m-2k)x}{x} + (2m-2k) \operatorname{si}[(2m-2k)x] \right\}$$

6. $$\int \frac{\sin^{2m+1} x}{x^2}\, dx = \frac{(-1)^m}{2^{2m}} \sum_{k=0}^{m} (-1)^{k+1} \binom{2m+1}{k} \times \left\{ \frac{\sin(2m-2k+1)x}{x} - (2m-2k+1) \operatorname{ci}[(2m-2k+1)x] \right\}$$

7. $$\int \frac{\cos^{2m} x}{x^2}\, dx = -\binom{2m}{m} \frac{1}{2^{2m} x} - \frac{1}{2^{2m-1}} \sum_{k=0}^{m-1} \binom{2m}{k} \left\{ \frac{\cos(2m-2k)x}{x} + (2m-2k) \operatorname{si}[(2m-2k)x] \right\}$$

8. $$\int \frac{\cos^{2m+1} x}{x^2} = -\frac{1}{2^{2m}} \sum_{k=0}^{m} \binom{2m+1}{k} \left\{ \frac{\cos(2m-2k+1)x}{x} \right. \\ \left. + (2m-2k+1) \operatorname{si}[(2m-2k+1)x] \right\}$$

**2.643**

1. $$\int \frac{x^p\, dx}{\sin^q x} = -\frac{x^{p-1} [p \sin x + (q-2)x \cos x]}{(q-1)(q-2) \sin^{q-1} x} + \frac{q-2}{q-1} \int \frac{x^p\, dx}{\sin^{q-2} x} + \frac{p(p-1)}{(q-1)(q-2)} \int \frac{x^{p-2}\, dx}{\sin^{q-2} x}$$

2. $$\int \frac{x^p\, dx}{\cos^q x} = -\frac{x^{p-1} [p \cos x - (q-2)x \sin x]}{(q-1)(q-2) \cos^{q-1} x} \\ + \frac{q-2}{q-1} \int \frac{x^p\, dx}{\cos^{q-2} x} + \frac{p(p-1)}{(q-1)(q-2)} \int \frac{x^{p-2}\, dx}{\cos^{q-2} x}$$

3.$^4$ $$\int \frac{x^n}{\sin x}\, dx = \frac{x^n}{n} + \sum_{k=1}^{\infty} (-1)^{k+1} \frac{2\left(2^{2k-1}-1\right)}{(n+2k)(2k)!} B_{2k} x^{n+2k}$$
$$\left[ |x| < \pi, \quad n > 0 \right] \qquad \text{TU (333)(8b)}$$

4. $$\int \frac{dx}{x^n \sin x} = -\frac{1}{n x^n} - [1+(-1)^n](-1)^{\frac{n}{2}} \frac{2^{n-1}-1}{n!} B_n \ln x - \sum_{\substack{k=1 \\ k \neq \frac{n}{2}}}^{\infty} (-1)^k \frac{2\left(2^{2n}-1\right)}{(2k-n) \cdot (2k)!} B_{2k} x^{2k-n}$$
$$\left[ n > 1, \quad |x| > \pi \right] \qquad \text{GU (333)(9b)}$$

5.$^8$ $$\int \frac{x^n\, dx}{\cos x} = \sum_{k=0}^{\infty} \frac{|E_{2k}| x^{n+2k+1}}{(n+2k+1)(2k)!} \qquad \left[ |x| < \frac{\pi}{2}, \quad n > 0 \right] \qquad \text{GU (333)(10b)}$$

6. $$\int \frac{dx}{x^n \cos x} = \frac{1}{2} [1-(-1)^n] \frac{|E_{n-1}|}{(n-1)!} \ln x + \sum_{\substack{k=0 \\ k \neq \frac{n-1}{2}}}^{\infty} \frac{|E_{2k}| x^{2k-n+1}}{(2k-n+1) \cdot (2k)!}$$
$$\left[ |x| < \frac{\pi}{2} \right] \qquad \text{GU (333)(11b)}$$
