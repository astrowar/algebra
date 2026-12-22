# Trigonometric Functions
**398** ... **3.632**

11. $$\int_0^\pi \sin^\nu x \cos \nu x \, dx = \frac{\pi}{2^\nu} \cos \frac{\nu\pi}{2} \qquad [\operatorname{Re}\nu > -1] \qquad \text{LO V 121(70)a}$$

12. $$\begin{aligned} \int_0^\pi \sin^{2n} x \cos 2mx \, dx &= 2\int_0^{\pi/2} \sin^{2n} x \cos 2mx \, dx = \frac{(-1)^m}{2^{2n}} \binom{2n}{n-m} \pi \qquad [n \ge m] \\ &= 0 \qquad [n < m] \end{aligned}$$
BI(40)(16), GW(332)(12b)

13.$^{7}$ $$\begin{aligned} \int_0^\pi \sin^{2n+1} x \cos 2mx \, dx &= 2\int_0^{\pi/2} \sin^{2n+1} x \cos 2mx \, dx = \frac{(-1)^m 2^{n+1} n! (2n+1)!!}{(2m-2n-3)!! (2m+2n+1)!!} \qquad [n \ge m-1] \\ &= \frac{(-1)^{n+1} 2^{n+1} n! (2m-2n+3)!! (2n+1)!!}{(2m+2n+1)!!} \qquad [n < m-1] \end{aligned}$$
GW (332)(12c)

14. $$\int_0^{\pi/2} \cos^{\nu-2} x \sin \nu x \, dx = \frac{1}{\nu-1} \qquad [\operatorname{Re}\nu > 1] \qquad \text{GW(332)(16c), FI II 152}$$

15. $$\begin{aligned} \int_0^\pi \cos^m x \sin nx \, dx &= [1-(-1)^{m+n}] \int_0^{\pi/2} \cos^m x \sin nx \, dx \\ &= [1-(-1)^{m+n}] \left\{ \sum_{k=0}^{r-1} \frac{m!}{(m-k)!} \frac{(m+n-2k-2)!!}{(m+n)!!} + s\frac{m!(n-m-2)!!}{(m+n)!!} \right\} \\ &\quad \left[ r = \begin{cases} m & \text{if } m \le n \\ n & \text{if } m \ge n \end{cases} \quad s = \begin{cases} 2 & \text{if } n-m = 4l+2 > 0 \\ 1 & \text{if } n-m = 2l+1 > 0 \\ 0 & \text{if } n-m = 4l \ \text{or} \ n-m < 0 \end{cases} \right] \end{aligned}$$
GW (332)(13a)

16. $$\int_0^{\pi/2} \cos^n x \sin nx \, dx = \frac{1}{2^{n+1}} \sum_{k=1}^n \frac{2^k}{k} \qquad \text{FI II 153}$$

17.$^{11}$ $$\int_0^\pi \cos^n x \sin mx \, dx = \begin{cases} [1+(-1)^{m+n}] \dfrac{\pi}{2^{n+1}} \binom{n}{k} & \text{if } m \le n \ \text{and} \ n-m = 2k \\ 0 & \text{otherwise} \end{cases}$$
GW (332)(15a)

18.$^{6}$ $$\begin{aligned} \int_0^\pi \cos^m x \cos ax \, dx &= \frac{(-1)^m \sin a\pi}{2^m (m+a)} \, {}_2F_1\left(-m, -\frac{a+m}{2}; 1-\frac{a+m}{2}; -1\right) \\ &\qquad [a \ne 0, \pm 1, \pm 2, \ldots] \end{aligned}$$
WA 313

19. $$\int_0^{\pi/2} \cos^{\nu-2} x \cos \nu x \, dx = 0 \qquad [\operatorname{Re}\nu > 1] \qquad \text{GW(332)(16a), FI II 152}$$

20.$^{10}$ $$\int_0^{\pi/2} \cos^n x \cos nx \, dx = \frac{\pi}{2^{n+1}} \qquad [\operatorname{Re} n > -1] \qquad \text{LO V 122(78), FI II 153}$$

**3.632**

1. $$\begin{aligned} \int_0^\pi \sin^{p-1} x \cos\left[a\left(\frac{\pi}{2} - x\right)\right] dx &= 2^{p-1} \frac{\Gamma\left(\frac{p-a}{2}\right)\Gamma\left(\frac{p+a}{2}\right)}{\Gamma(p-a)\Gamma(p+a)} \Gamma(p) \\ &\qquad [p^2 < a^2] \end{aligned}$$
BI (62)(11)
