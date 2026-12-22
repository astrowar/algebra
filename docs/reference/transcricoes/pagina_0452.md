# Trigonometric functions: powers and rational functions
**403** ... **3.652**

**3.648**

1. $$\begin{aligned}
&\int_0^{\pi/4} \frac{\tan^l x \, dx}{1 + \cos \frac{m}{n}\pi \sin 2x} \\
&\quad = \frac{1}{2n} \operatorname{cosec} \frac{m}{n}\pi \sum_{k=0}^{n-1} (-1)^{k-1} \sin \frac{km}{n}\pi \left[ \psi\left( \frac{n+l+k}{2n} \right) - \psi\left( \frac{l+k}{2n} \right) \right] \quad [m+n \text{ is odd}] \\
&\quad = \frac{1}{n} \operatorname{cosec} \frac{m}{n}\pi \sum_{k=0}^{\frac{n-1}{2}} (-1)^{k-1} \sin \frac{km}{n}\pi \left[ \psi\left( \frac{n+l-k}{n} \right) - \psi\left( \frac{l+k}{n} \right) \right] \quad [m+n \text{ is even}] \\
&\qquad [l \text{ is a natural number}] \qquad \text{BI (36)(5)}
\end{aligned}$$

2. $$\int_0^{\pi/2} \frac{\tan^{\pm\mu} x \, dx}{1 + \cos t \sin 2x} = \pi \operatorname{cosec} t \sin \mu t \operatorname{cosec}(\mu\pi) \quad [|\operatorname{Re} \mu| < 1, \quad t^2 < \pi^2] \quad \text{BI (47)(4)}$$

**3.649**

1. $$\begin{aligned}
\int_0^{\pi/2} \frac{\tan^{\pm\mu} x \sin 2x \, dx}{1 \mp 2a \cos 2x + a^2} &= \frac{\pi}{4a} \operatorname{cosec} \frac{\mu\pi}{2} \left[ 1 - \left( \frac{1-a}{1+a} \right)^{\mu} \right] \quad [a^2 < 1] \\
&= \frac{\pi}{4a} \operatorname{cosec} \frac{\mu\pi}{2} \left[ 1 + \left( \frac{a-1}{a+1} \right)^{\mu} \right] \quad [a^2 > 1] \\
&\quad [-2 < \operatorname{Re} \mu < 1] \qquad \text{BI (50)(3)}
\end{aligned}$$

2. $$\begin{aligned}
\int_0^{\pi/2} \frac{\tan^{\pm\mu} x \, (1 \mp a \cos 2x)}{1 \mp 2a \cos 2x + a^2} \, dx &= \frac{\pi}{4} \sec \frac{\mu\pi}{2} \left[ 1 + \left( \frac{1-a}{1+a} \right)^{\mu} \right] \quad [a^2 < 1] \\
&= \frac{\pi}{4} \sec \frac{\mu\pi}{2} \left[ 1 - \left( \frac{a-1}{a+1} \right)^{\mu} \right] \quad [a^2 > 1] \\
&\quad [|\operatorname{Re} \mu| < 1] \qquad \text{BI (50)(4)}
\end{aligned}$$

**3.651**

1. $$\int_0^{\pi/4} \frac{\tan^{\mu} x \, dx}{1 + \sin x \cos x} = \frac{1}{3} \left[ \psi\left( \frac{\mu+2}{3} \right) - \psi\left( \frac{\mu+1}{3} \right) \right] \quad [\operatorname{Re} \mu > -1] \quad \text{BI (36)(3)}$$

2. $$\int_0^{\pi/4} \frac{\tan^{\mu} x \, dx}{1 - \sin x \cos x} = \frac{1}{3} \left[ \beta\left( \frac{\mu+2}{3} \right) + \beta\left( \frac{\mu+1}{3} \right) \right] \quad [\operatorname{Re} \mu > -1] \quad \text{BI (36)(4)a}$$

**3.652**

1. $$\begin{aligned}
\int_0^{\pi/2} \frac{\tan^{\mu} x \, dx}{(\sin x + \cos x)\sin x} &= \int_0^{\pi/2} \frac{\cot^{\mu} x \, dx}{(\sin x + \cos x)\cos x} = \pi \operatorname{cosec} \mu\pi \\
&\quad [0 < \operatorname{Re} \mu < 1] \qquad \text{BI (49)(1)}
\end{aligned}$$

2. $$\begin{aligned}
\int_0^{\pi/2} \frac{\tan^{\mu} x \, dx}{(\sin x - \cos x)\sin x} &= \int_0^{\pi/2} \frac{\cot^{\mu} x \, dx}{(\cos x - \sin x)\cos x} = -\pi \cot \mu\pi \\
&\quad [0 < \operatorname{Re} \mu < 1] \qquad \text{BI (49)(2)}
\end{aligned}$$

3. $$\begin{aligned}
\int_0^{\pi/2} \frac{\cot^{\mu+\frac{1}{2}x} \, dx}{(\sin x + \cos x)\cos x} &= \int_0^{\pi/2} \frac{\tan^{\mu-\frac{1}{2}x} \, dx}{(\sin x + \cos x)\cos x} = \pi \sec \mu\pi \\
&\quad [|\operatorname{Re} \mu| < \tfrac{1}{2}] \qquad \text{BI (61)(1, 2)}
\end{aligned}$$
