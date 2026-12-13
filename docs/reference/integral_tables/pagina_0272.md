# Trigonometric functions and powers
**223** ... **2.645**

5. $$\int \frac{x\, dx}{\sin x} = x + \sum_{k=1}^{\infty} (-1)^{k+1} \frac{2\left(2^{2k-1} - 1\right)}{(2k+1)!} B_{2k} x^{2k+1}$$

6. $$\int \frac{x\, dx}{\cos x} = \sum_{k=0}^{\infty} \frac{|E_{2k}| x^{2k+2}}{(2k+2)(2k)!}$$

7. $$\int \frac{x\, dx}{\sin^2 x} = -x \cot x + \ln \sin x$$

8. $$\int \frac{x\, dx}{\cos^2 x} = x \tan x + \ln \cos x$$

9. $$\int \frac{x\, dx}{\sin^3 x} = -\frac{\sin x + x \cos x}{2 \sin^2 x} + \frac{1}{2} \int \frac{x}{\sin x}\, dx$$ (see **2.644 5**)

10. $$\int \frac{x\, dx}{\cos^3 x} = \frac{x \sin x - \cos x}{2 \cos^2 x} + \frac{1}{2} \int \frac{x\, dx}{\cos x}$$ (see **2.644 6**)

11. $$\int \frac{x\, dx}{\sin^4 x} = -\frac{x \cos x}{3 \sin^3 x} - \frac{1}{6 \sin^2 x} - \frac{2}{3} x \cot x + \frac{2}{3} \ln (\sin x)$$

12. $$\int \frac{x\, dx}{\cos^4 x} = \frac{x \sin x}{3 \cos^3 x} - \frac{1}{6 \cos^2 x} + \frac{2}{3} x \tan x - \frac{2}{3} \ln (\cos x)$$

13. $$\int \frac{x\, dx}{\sin^5 x} = -\frac{x \cos x}{4 \sin^4 x} - \frac{1}{12 \sin^3 x} - \frac{3x \cos x}{8 \sin^2 x} - \frac{3}{8 \sin x} + \frac{3}{8} \int \frac{x\, dx}{\sin x}$$ (see **2.644 5**)

14. $$\int \frac{x\, dx}{\cos^5 x} = \frac{x \sin x}{4 \cos^4 x} - \frac{1}{12 \cos^3 x} + \frac{3x \sin x}{8 \cos^2 x} - \frac{3}{8 \cos x} + \frac{3}{8} \int \frac{x\, dx}{\cos x}$$ (see **2.644 6**)

**2.645**

1. $$\int x^p \frac{\sin^{2m} x}{\cos^n x}\, dx = \sum_{k=0}^{m} (-1)^k \binom{m}{k} \int \frac{x^p\, dx}{\cos^{n-2k} x}$$ (see **2.643 2**)

2. $$\int x^p \frac{\sin^{2m+1} x}{\cos^n x}\, dx = \sum_{k=0}^{m} (-1)^k \binom{m}{k} \int \frac{x^p \sin x}{\cos^{n-2k} x}\, dx$$ (see **2.645 3**)

3. $$\int x^p \frac{\sin x\, dx}{\cos^n x} = \frac{x^p}{(n-1)\cos^{n-1} x} - \frac{p}{n-1} \int \frac{x^{p-1}}{\cos^{n-1} x}\, dx$$ $[n > 1]$ (see **2.643 2**) GU (333)(12)

4. $$\int x^p \frac{\cos^{2m} x}{\sin^n x}\, dx = \sum_{k=0}^{m} (-1)^k \binom{m}{k} \int \frac{x^p\, dx}{\sin^{n-2k} x}$$ (see **2.643 1**)

5. $$\int x^p \frac{\cos^{2m+1} x}{\sin^n x}\, dx = \sum_{k=0}^{m} (-1)^k \binom{m}{k} \int \frac{x^p \cos x}{\sin^{n-2k} x}\, dx$$ (see **2.645 6**)

6. $$\int x^p \frac{\cos x}{\sin^n x} = -\frac{x^p}{(n-1)\sin^{n-1} x} + \frac{p}{n-1} \int \frac{x^{p-1}\, dx}{\sin^{n-1} x}$$ $[n > 1]$ (see **2.643 1**) GU (333)(13)
