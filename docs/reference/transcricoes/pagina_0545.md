# Trigonometric Functions
**496** ... **3.933**

2. $$\int_0^\pi e^{p\cos x}\cos(p\sin x)\cos mx\, dx = \frac{1}{2}\int_0^{2\pi} e^{p\cos x}\cos(p\sin x)\cos mx\, dx = \frac{\pi}{2}\cdot\frac{p^m}{m!}$$
BI (277)(8), GW (337)(13b)

**3.933** $$\int_0^\pi e^{p\cos x}\sin(p\sin x)\operatorname{cosec} x\, dx = \pi\sinh p$$
BI (278)(1)

**3.934**

1. $$\int_0^\pi e^{p\cos x}\sin(p\sin x)\tan\frac{x}{2}\, dx = \pi(1-e^p)$$
BI (271)(8)

2. $$\int_0^\pi e^{p\cos x}\sin(p\sin x)\cot\frac{x}{2}\, dx = \pi(e^p-1)$$
BI (272)(5)

**3.935** $$\int_0^\pi e^{p\cos x}\cos(p\sin x)\,\frac{\sin 2nx}{\sin x}\, dx = \pi\sum_{k=0}^{n-1}\frac{p^{2k+1}}{(2k+1)!}\quad [p>0]$$
LI (278)(3)

**3.936**

1. $$\int_0^{2\pi} e^{p\cos x}\cos(p\sin x - mx)\, dx = 2\int_0^\pi e^{p\cos x}\cos(p\sin x - mx)\, dx = \frac{2\pi p^m}{m!}$$
BI (277)(9), GW (337)(14a)

2. $$\int_0^{2\pi} e^{p\sin x}\sin(p\cos x + mx)\, dx = \frac{2\pi p^m}{m!}\sin\frac{m\pi}{2}\quad [p>0]$$
GW (337)(14b)

3. $$\int_0^{2\pi} e^{p\sin x}\cos(p\cos x + mx)\, dx = \frac{2\pi p^m}{m!}\cos\frac{m\pi}{2}\quad [p>0]$$
GW (337)(14b)

4. $$\int_0^{2\pi} e^{\cos x}\sin(mx - \sin x)\, dx = 0$$
WH

5. $$\int_0^\pi e^{\beta\cos x}\cos(ax + \beta\sin x)\, dx = \beta^{-a}\sin(a\pi)\,\gamma(a,\beta)$$
EH II 137(2)

**3.937** Notation: In formulas **3.937** 1 and 2, $(b-p)^2+(a+q)^2>0$, $m=0,1,2,\ldots$, $A=p^2-q^2+a^2-b^2$, $B=2(pq+ab)$, $C=p^2+q^2-a^2-b^2$, and $D=2(ap+bq)$.

1.$^{11}$ $$\begin{aligned} \int_0^{2\pi} \exp(p\cos x + q\sin x)\sin(a\cos x + b\sin x - mx)\, dx \\ = i\pi\left[(b-p)^2+(a+q)^2\right]^{-\frac{m}{2}}\left\{(A+iB)^{m/2}\, I_m\left(\sqrt{C-iD}\right) - (A-iB)^{m/2}\, I_m\left(\sqrt{C+iD}\right)\right\} \end{aligned}$$
GW (337)(9b)

2. $$\begin{aligned} \int_0^{2\pi} \exp(p\cos x + q\sin x)\cos(a\cos x + b\sin x - mx)\, dx \\ = \pi\left[(b-p)^2+(a+q)^2\right]^{-\frac{m}{2}}\left\{(A+iB)^{\frac{m}{2}}\, I_m\left(\sqrt{C-iD}\right) + (A-iB)^{\frac{m}{2}}\, I_m\left(\sqrt{C+iD}\right)\right\} \end{aligned}$$
GW (337)(9a)

3. $$\int_0^{2\pi} \exp(p\cos x + q\sin x)\sin(q\cos x - p\sin x + mx)\, dx = \frac{2\pi}{m!}\,(p^2+q^2)\,\frac{m}{2}\sin\left(m\arctan\frac{q}{p}\right)$$
GW (337)(12)
