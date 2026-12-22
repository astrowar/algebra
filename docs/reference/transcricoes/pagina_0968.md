# Series representation
**919** ... **8.447**

**8.444** Special cases,

1. $$\pi\, Y_0(z) = 2 J_0(z) \left(\ln \frac{z}{2} + \boldsymbol{C}\right) - 2 \sum_{k=1}^{\infty} \frac{(-1)^k}{(k!)^2} \left(\frac{z}{2}\right)^{2k} \sum_{m=1}^{k} \frac{1}{m}$$ KU 44

2.$^{11}$ $$\pi\, Y_1(z) = 2 J_1(z) \left(\ln \frac{z}{2} + \boldsymbol{C}\right) - \frac{2}{z} - \frac{z}{2} - \sum_{k=2}^{\infty} \frac{(-1)^{k+1} \left(\frac{z}{2}\right)^{2k-1}}{k! (k-1)!} \left(\frac{1}{k} + 2 \sum_{m=1}^{k-1} \frac{1}{m}\right)$$

**The functions $I_\nu(z)$ and $K_n(z)$**

**8.445** $$I_\nu(z) = \sum_{k=0}^{\infty} \frac{1}{k! \, \Gamma(\nu + k + 1)} \left(\frac{z}{2}\right)^{\nu+2k}$$ WH 372a

**8.446**$^{8}$ $$\begin{aligned} K_n(z) = \frac{1}{2} \sum_{k=0}^{n-1} (-1)^k \frac{(n-k-1)!}{k! \left(\frac{z}{2}\right)^{n-2k}} \\ + (-1)^{n+1} \sum_{k=0}^{\infty} \frac{\left(\frac{z}{2}\right)^{n+2k}}{k! (n+k)!} \left[\ln \frac{z}{2} - \frac{1}{2} \psi(k+1) - \frac{1}{2} \psi(n+k+1)\right] \end{aligned}$$

WA 95(15)

$$\begin{aligned} = (-1)^{n+1} I_n(z) \left(\ln \frac{1}{2} z + \boldsymbol{C}\right) &+ \frac{1}{2} (-1)^n \sum_{l=0}^{\infty} \frac{\left(\frac{z}{2}\right)^{n+2l}}{l! (n+l)!} \left(\sum_{k=1}^{l} \frac{1}{k} + \sum_{k=1}^{n+l} \frac{1}{k}\right) \\ &+ \frac{1}{2} \sum_{l=0}^{n-1} \frac{(-1)^l (n-l-1)!}{l!} \left(\frac{z}{2}\right)^{2l-n} \end{aligned}$$

$$[n+1 \text{ is a natural number}]$$
MO 29

**8.447** Special cases:

1. $$I_0(z) = \sum_{k=0}^{\infty} \frac{\left(\frac{z}{2}\right)^{2k}}{(k!)^2}$$

2. $$I_1(z) = I_0'(z) = \sum_{k=0}^{\infty} \frac{\left(\frac{z}{2}\right)^{2k+1}}{k! (k+1)!}$$

3. $$K_0(z) = -\ln \frac{z}{2}\, I_0(z) + \sum_{k=0}^{\infty} \frac{z^{2k}}{2^{2k} (k!)^2} \psi(k+1)$$ WA 95(14)
