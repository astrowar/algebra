# Rational functions of sines and cosines
**393** ... **3.616**

**3.614**$^{7}$
$$\begin{aligned}
\int_0^{\pi} \frac{\sin x}{a^2 - 2ab\cos x + b^2} \cdot \frac{\sin px \cdot dx}{1 - 2a^p \cos px + a^{2p}} \\
= \frac{\pi b^{p-1}}{2a^{p+1}\left(1 - b^p\right)} \qquad [0 < b \le a \le 1,\quad p = 1,2,3,\ldots] \\
= \frac{\pi a^{p-1}}{2b\left(b^p - a^{2p}\right)} \qquad [0 < a \le 1,\quad a^2 < b,\quad p = 1,2,3,\ldots]
\end{aligned}$$
BI (66)(9)

**3.615**

1. $$\int_0^{\pi/2} \frac{\cos 2nx\, dx}{1 - a^2 \sin^2 x} = \frac{(-1)^n \pi}{2\sqrt{1 - a^2}} \left(\frac{1 - \sqrt{1 - a^2}}{a}\right)^{2n} \qquad [a^2 < 1]$$
BI (47)(27)

2. $$\int_0^{\pi} \frac{\cos x \sin 2nx\, dx}{1 + (a + b \sin x)^2} = -\frac{\pi}{b} \sin\left\{2n \arctan \sqrt{\frac{s}{2}}\right\} \tan^{2n}\left(\frac{1}{2} \arccos \sqrt{\frac{s}{2a^2}}\right)$$

3. $$\int_0^{\pi} \frac{\cos x \cos(2n+1)x\, dx}{1 + (a + b \sin x)^2} = \frac{\pi}{b} \cos\left\{(2n+1)\arctan \sqrt{\frac{s}{2}}\right\} \tan^{2n+1}\left(\frac{1}{2} \arccos \sqrt{\frac{s}{2a^2}}\right)$$
where $s = -\left(1 + b^2 - a^2\right) + \sqrt{\left(1 + b^2 - a^2\right)^2 + 4a^2}$
BI (65)(21, 22)

**3.616**

1. $$\int_0^{\pi} \left(1 - 2a\cos x + a^2\right)^n dx = \pi \sum_{k=0}^{n} \binom{n}{k}^2 a^{2k}$$
BI (63)(1)

2.$^{10}$
$$\begin{aligned}
\int_0^{\pi} \frac{dx}{\left(1 - 2a\cos x + a^2\right)^n} &= \frac{1}{2}\int_0^{2\pi} \frac{dx}{\left(1 - 2a\cos x + a^2\right)^n} \\
&= \frac{\pi}{\left(1 - a^2\right)^n} \sum_{k=0}^{n-1} \frac{(n+k-1)!}{(k!)^2 (n-k-1)!} \left(\frac{a^2}{1 - a^2}\right)^k \qquad [a^2 < 1] \\
&= \frac{\pi}{\left(a^2 - 1\right)^n} \sum_{k=0}^{n-1} \frac{(n+k-1)!}{(k!)^2 (n-k-1)!} \frac{1}{\left(a^2 - 1\right)^k} \qquad [a^2 > 1]
\end{aligned}$$
BI (331)(63)

3. $$\int_0^{\pi} \left(1 - 2a\cos x + a^2\right)^n \cos nx\, dx = (-1)^n \pi a^n$$
BI (63)(2)

4.
$$\begin{aligned}
\int_0^{\pi} \left(1 - 2a\cos x + a^2\right)^n \cos mx\, dx &= \frac{1}{2}\int_0^{2\pi} \left(1 - 2a\cos x + a^2\right)^n \cos mx\, dx \\
&= 0 \qquad [n < m] \\
&= \pi (-a)^m \left(1 + a^2\right)^{n-m} \sum_{k=0}^{[(n-m)/2]} \binom{n}{k}\binom{n-k}{m+k} \left(\frac{a}{1 + a^2}\right)^{2k} \qquad [n \ge m]
\end{aligned}$$
GW (332)(35a)

5. $$\int_0^{2\pi} \frac{\sin nx\, dx}{\left(1 - 2a\cos 2x + a^2\right)^m} = 0$$
GW (332)(32a)
