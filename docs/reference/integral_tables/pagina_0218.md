# Sines and cosines of multiple angles and functions of the argument
**169** ... **2.548**

**2.545**

1. $$\int \frac{\sin 3x}{\cos^n x}\, dx = \frac{4}{(n-3)\cos^{n-3} x} - \frac{1}{(n-1)\cos^{n-1} x}$$

For $n = 1$ and $n = 3$:

2. $$\int \frac{\sin 3x}{\cos x}\, dx = 2\sin^2 x + \ln \cos x$$

3. $$\int \frac{\sin 3x}{\cos^3 x}\, dx = -\frac{1}{2\cos^2 x} - 4\ln \cos x$$

**2.546**

1. $$\int \frac{\cos 3x}{\sin^n x}\, dx = \frac{4}{(n-3)\sin^{n-3} x} - \frac{1}{(n-1)\sin^{n-1} x}$$

For $n = 1$ and $n = 3$:

2. $$\int \frac{\cos 3x}{\sin x}\, dx = -2\sin^2 x + \ln \sin x$$

3. $$\int \frac{\cos 3x}{\sin^3 x}\, dx = -\frac{1}{2\sin^2 x} - 4\ln \sin x$$

**2.547**

1. $$\int \frac{\sin nx}{\cos^p x}\, dx = 2\int \frac{\sin(n-1)x\, dx}{\cos^{p-1} x} - \int \frac{\sin(n-2)x\, dx}{\cos^p x}$$

2. $$\int \frac{\cos 3x}{\cos x}\, dx = \sin 2x - x$$

3. $$\int \frac{\cos 3x}{\cos^2 x}\, dx = 4\sin x - 3\ln \tan\left(\frac{\pi}{4} + \frac{x}{2}\right)$$

4. $$\int \frac{\cos 3x}{\cos^3 x}\, dx = 4x - 3\tan x$$

**2.548**

1. $$\int \frac{\sin^m x\, dx}{\sin(2n+1)x} = \frac{1}{2n+1}\sum_{k=0}^{2n} (-1)^{n+k} \cos^m\left[\frac{2k+1}{2(2n+1)}\pi\right] \ln \frac{\sin\left[\frac{(k-n)\pi}{2(2n+1)} + \frac{x}{2}\right]}{\sin\left[\frac{k+n+1}{(2n+1)}\pi - \frac{x}{2}\right]}$$

$[m \text{ a natural number} \le 2n]$ TI (378)

2. $$\int \frac{\sin^{2m} x\, dx}{\sin 2nx} = \frac{(-1)^n}{2n}\left\{\ln \cos x + \sum_{k=1}^{n-1} (-1)^k \cos^{2m} \frac{k\pi}{2n} \ln\left(\cos^2 x - \sin^2 \frac{k\pi}{2n}\right)\right\}$$

$[m \text{ a natural number} \le n]$ TI (379)

3. $$\begin{aligned}
\int \frac{\sin^{2m+1} x}{\sin 2nx}\, dx = \frac{(-1)^n}{2n}\Bigg\{ & \ln \tan\left(\frac{\pi}{4} - \frac{x}{2}\right) \\
& + \sum_{k=1}^{n-1} (-1)^k \cos^{2m+1} \frac{k\pi}{2n} \ln\left[\tan\left(\frac{n+k}{4n}\pi - \frac{x}{2}\right)\tan\left(\frac{n-k}{4n}\pi - \frac{x}{2}\right)\right]\Bigg\}
\end{aligned}$$

$[m \text{ a natural number} < n]$
