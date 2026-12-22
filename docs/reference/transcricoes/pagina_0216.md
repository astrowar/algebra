# Sines and cosines of multiple angles and functions of the argument
**167** ... **2.541**

3. $$\int \cos^p x \cos 2nx \, dx$$
$$= (-1)^n \left\{ \int \cos^p x \, dx + \sum_{k=1}^{n} (-1)^k \frac{4n^2 \left[4n^2 - 2^2\right] \dots \left[4n^2 - (2k-2)^2\right]}{(2k)!} \int \cos^{2k+p} x \, dx \right\}$$
TI (294)
$$= \frac{\Gamma(p+1)}{\Gamma\left(\frac{p}{2} + n + 1\right)} \left\{ \sum_{k=0}^{n-1} \frac{\Gamma\left(\frac{p}{2} + n - k\right)}{2^{k+1} \Gamma(p-k+1)} \cos^{p-k} x \sin(2n-k)x \right.$$
$$\left. + \frac{\Gamma\left(\frac{p}{2} + 1\right)}{2^n \Gamma(p-n+1)} \int \cos^{p-n} x \cos nx \, dx \right\}$$
GU (332)(8b)a

**2.539**

1. $$\int \frac{\sin(2n+1)x}{\sin x} \, dx = 2 \sum_{k=1}^{n} \frac{\sin 2kx}{2k} + x$$

2. $$\int \frac{\sin 2nx}{\sin x} \, dx = 2 \sum_{k=1}^{n} \frac{\sin(2k-1)x}{2k-1}$$
GU (332)(5e)

3. $$\int \frac{\cos(2n+1)x}{\sin x} \, dx = 2 \sum_{k=1}^{n} \frac{\cos 2kx}{2k} + \ln \sin x$$

4. $$\int \frac{\cos 2nx}{\sin x} \, dx = 2 \sum_{k=1}^{n} \frac{\cos(2k-1)x}{2k-1} + \ln \tan \frac{x}{2}$$
GI (332)(6e)

5. $$\int \frac{\sin(2n+1)x}{\cos x} \, dx = 2 \sum_{k=1}^{n} (-1)^{n-k+1} \frac{\cos 2kx}{2k} + (-1)^{n+1} \ln \cos x$$

6. $$\int \frac{\sin 2nx}{\cos x} \, dx = 2 \sum_{k=1}^{n} (-1)^{n-k+1} \frac{\cos(2k-1)x}{2k-1}$$
GU (332)(7d)

7. $$\int \frac{\cos(2n+1)x}{\cos x} \, dx = 2 \sum_{k=1}^{n} (-1)^{n-k} \frac{\sin 2kx}{2k} + (-1)^n x$$

8. $$\int \frac{\cos 2nx}{\cos x} \, dx = 2 \sum_{k=1}^{n} (-1)^{n-k} \frac{\sin(2k-1)x}{2k-1} + (-1)^n \ln \tan \left(\frac{\pi}{4} + \frac{x}{2}\right).$$
GU (332)(8d)

**2.541**

1. $$\int \sin(n+1)x \sin^{n-1} x \, dx = \frac{1}{n} \sin^n x \sin nx$$
BI (71)(1)a

2. $$\int \sin(n+1)x \cos^{n-1} x \, dx = -\frac{1}{n} \cos^n x \cos nx$$
BI (71)(2)a
