# Powers and trigonometric functions
**469** ... **3.834**

32. $$\int_0^\infty \cos^m x \cos[(m+1)x] \frac{dx}{a^2+x^2} = \frac{\pi}{2^{m+1}a} e^{-a} (1+e^{-2a})^m$$
$$[m=0,1,\ldots,\quad a>0]$$ BI (163)(17)

33. $$\begin{aligned}
\int_0^\infty \sin^p x \cos x \frac{dx}{x^q} &= \frac{p}{q-1}\int_0^\infty \frac{\sin^{p-1}x}{x^{q-1}}\,dx - \frac{p+1}{q-1}\int_0^\infty \frac{\sin^{p+1}x}{x^{q-1}}\,dx \quad [p>q-1>0] \\
&= \frac{p(p-1)}{(q-1)(q-2)}\int_0^\infty \sin^{p-2}x \cos x \frac{dx}{x^{q-2}} \\
&\quad - \frac{(p+1)^2}{(q-1)(q-2)}\int_0^\infty \sin^p x \cos x \frac{dx}{x^{q-2}} \quad [p>q-1>1]
\end{aligned}$$
GW (333)(18)

34. $$\int_0^\infty \cos^{2m} x \cos 2nx \sin x \frac{dx}{x} x = \int_0^\infty \cos^{2m-1} x \cos 2nx \sin \frac{dx}{x} x = \frac{\pi}{2^{2m+1}} \binom{2m}{m+n}$$
BI (152)(5, 6)

35. $$\int_0^\infty \cos^p ax \sin bx \cos x \frac{dx}{x} = \frac{\pi}{2} \quad [b>ap,\quad p>-1]$$ BI (153)(12)

36. $$\int_0^\infty \cos^p ax \sin pax \cos x \frac{dx}{x} = \frac{\pi}{2^{p+1}} (2^p-1) \quad [p>-1]$$ BI (153)(2)

37. $$\int_0^\infty \frac{dx}{x^2} \left( \prod_{k=1}^n \cos^{p_k} a_k x \right) \sin bx \sin x = \frac{\pi}{2} \quad \left[ b > \sum_{k=1}^n a_k p_k,\quad a_k>0,\quad p_k>0 \right]$$ BI (157)(15)

**3.833**

1.$^{10}$ $$\int_0^\infty \sin^{2m+1} x \cos^{2n} x \frac{dx}{x} = \int_0^\infty \sin^{2m+1} x \cos^{2n-1} x \frac{dx}{x} = \frac{(2m-1)!!(2n-1)!!}{2^{m+n+1}(m+n)!}\pi$$
BI (151)(24, 25)
$$= \frac{1}{2} \operatorname{B}\left( m+\frac{1}{2}, n+\frac{1}{2} \right)$$
GW (333)(24)

2. $$\int_0^\infty \sin^{2m+1} 2x \cos^{2n-1} 2x \cos^2 x \frac{dx}{x} = \frac{\pi}{2} \cdot \frac{(2m-1)!!(2n-1)!!}{(2m+2n)!!}$$ LI (152)(4)

**3.834**

1. $$\begin{aligned}
\int_0^\infty \frac{\sin^{2m+1} x}{1-2a\cos x + a^2} \cdot \frac{dx}{x} &= \frac{(-1)^m \pi (1+a)^{4m}}{2^{2m+2} a^{2m+1}} \left\{ \left| \frac{1-a}{1+a} \right|^{2m-1} \right. \\
&\quad \left. - \sum_{k=0}^{2m} (-1)^k \binom{m-\frac{1}{2}}{k} \left( \frac{4a}{(1+a)^2} \right)^k \right\}
\end{aligned}$$
$$[|a| \neq 1]$$ GW (333)(62a)
