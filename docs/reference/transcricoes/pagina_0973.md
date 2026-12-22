# Bessel Functions and Functions Associated with Them
**924** ... **8.461**

**8.46 Bessel functions of order equal to an integer plus one-half**

**The function $J_\nu(z)$**

**8.461**

1.$^{11}$
$$
\begin{aligned}
J_{n+\frac{1}{2}}(z) &= \sqrt{\frac{2}{\pi z}} \left\{ \sin\left(z - \frac{\pi}{2}n\right) \sum_{k=0}^{\lfloor \frac{n}{2} \rfloor} \frac{(-1)^k (n+2k)!}{(2k)!(n-2k)!} (2z)^{-2k} \right. \\
&\qquad \left. + \cos\left(z - \frac{\pi}{2}n\right) \sum_{k=0}^{\lfloor \frac{n-1}{2} \rfloor} \frac{(-1)^k (n+2k+1)!}{(2k+1)!(n-2k-1)!} (2z)^{-(2k+1)} \right\}
\end{aligned}
$$
$[n+1 \text{ is a natural number}]$ $\quad$ (cf. $\mathbf{8.451}$ 1) $\quad$ KU 59(6), WA 66(2)

2.
$$
\begin{aligned}
J_{-n-\frac{1}{2}}(z) &= \sqrt{\frac{2}{\pi z}} \left\{ \cos\left(z + \frac{\pi}{2}n\right) \sum_{k=0}^{\lfloor \frac{n}{2} \rfloor} \frac{(-1)^k (n+2k)!}{(2k)!(n-2k)!(2z)^{2k}} \right. \\
&\qquad \left. - \sin\left(z + \frac{\pi}{2}n\right) \sum_{k=0}^{\lfloor \frac{n-1}{2} \rfloor} \frac{(-1)^k (n+2k+1)!}{(2k+1)!(n-2k-1)!(2z)^{2k+1}} \right\}
\end{aligned}
$$
$[n+1 \text{ is a natural number}]$ $\quad$ (cf. $\mathbf{8.451}$ 1) $\quad$ KU 58(7), WA 67(5)

**8.462**

1.
$$
J_{n+\frac{1}{2}}(z) = \frac{1}{\sqrt{2\pi z}} \left\{ e^{iz} \sum_{k=0}^{n} \frac{i^{-n+k-1}(n+k)!}{k!(n-k)!(2z)^k} + e^{-iz} \sum_{k=0}^{n} \frac{(-i)^{-n+k-1}(n+k)!}{k!(n-k)!(2z)^k} \right\}
$$
$[n+1 \text{ is a natural number}]$
KU 59(6), WA 66(1)

2.
$$
J_{-n-\frac{1}{2}}(z) = \frac{1}{\sqrt{2\pi z}} \left\{ e^{iz} \sum_{k=0}^{n} \frac{i^{n+k}(n+k)!}{k!(n-k)!(2z)^k} + e^{-iz} \sum_{k=0}^{n} \frac{(-i)^{n+k}(n+k)!}{k!(n-k)!(2z)^k} \right\}
$$
$[n+1 \text{ is a natural number}]$
KU 59(7), WA 67(4)

**8.463**

1. $$J_{n+\frac{1}{2}}(z) = (-1)^n z^{n+\frac{1}{2}} \sqrt{\frac{2}{\pi}} \frac{d^n}{(z\,dz)^n} \left( \frac{\sin z}{z} \right)$$ KU 58(4)

2. $$J_{-n-\frac{1}{2}}(z) = z^{n+\frac{1}{2}} \sqrt{\frac{2}{\pi}} \frac{d^n}{(z\,dz)^n} \left( \frac{\cos z}{z} \right)$$ KU 58(5)

**8.464** Special cases:

1. $$J_{\frac{1}{2}}(z) = \sqrt{\frac{2}{\pi z}} \sin z$$ DW

2. $$J_{-\frac{1}{2}}(z) = \sqrt{\frac{2}{\pi z}} \cos z$$ DW
