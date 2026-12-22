# Change of variables in multiple integrals
**607** ... **4.601**

**4.58 A combination involving an inverse and a direct trigonometric function and a power**

4.581$^{10}$ $$\int_0^\infty \arctan x \cos px \frac{dx}{x} = \int_0^\infty \arctan \frac{x}{p} \cos x \frac{dx}{x} = -\frac{\pi}{2} \operatorname{Ei}(-p)$$
$$[\operatorname{Re}(p) > 0]$$ ET I 29(3), NT 25(13)

**4.59 Combinations of inverse trigonometric functions and logarithms**

**4.591**

1. $$\int_0^1 \arcsin x \ln x \, dx = 2 - \ln 2 - \frac{1}{2}\pi$$ BI (339)(1)

2. $$\int_0^1 \arccos x \ln x \, dx = \ln 2 - 2$$ BI (339)(2)

**4.592** $$\int_0^1 \arccos x \frac{dx}{\ln x} = -\sum_{k=0}^\infty \frac{(2k-1)!!}{2^k k!} \frac{\ln(2k+2)}{2k+1}$$ BI (339)(8)

**4.593**

1. $$\int_0^1 \arctan x \ln x \, dx = \frac{1}{2}\ln 2 - \frac{\pi}{4} + \frac{1}{48}\pi^2$$ BI (339)(3)

2. $$\int_0^1 \operatorname{arccot} x \ln x \, dx = -\frac{1}{48}\pi^2 - \frac{\pi}{4} - \frac{1}{2}\ln 2$$ BI (339)(4)

**4.594** $$\int_0^1 \arctan x (\ln x)^{n-1} (\ln x + n) \, dx = \frac{n!}{(-2)^{n+1}} (2^{-n} - 1) \zeta(n+1)$$ BI (339)(7)

**4.6 Multiple Integrals**

**4.60 Change of variables in multiple integrals**

**4.601**

1. $$\iint_{(\sigma)} f(x,y) \, dx \, dy = \iint_{(\sigma')} f[\varphi(u,v), \psi(u,v)] |\Delta| \, du \, dv$$

where $x = \varphi(u,v)$, $y = \psi(u,v)$, and $\Delta = \frac{\partial \varphi}{\partial u} \frac{\partial \psi}{\partial v} - \frac{\partial \psi}{\partial u} \frac{\partial \varphi}{\partial v} \equiv \frac{D(\varphi,\psi)}{D(u,v)}$ is the Jacobian determinant of the functions $\varphi$ and $\psi$.

2. $$\iiint_{(V)} f(x,y,z) \, dx \, dy \, dz = \iiint_{(V')} f[\varphi(u,v,w), \psi(u,v,w), \chi(u,v,w) |\Delta| \, du \, dv \, dw]$$

where $x = \varphi(u,v,w)$, $y = \psi(u,v,w)$, and $z = \chi(u,v,w)$ and where

$$\Delta = \begin{vmatrix} \frac{\partial \varphi}{\partial u} & \frac{\partial \varphi}{\partial v} & \frac{\partial \varphi}{\partial w} \\ \frac{\partial \psi}{\partial u} & \frac{\partial \psi}{\partial v} & \frac{\partial \psi}{\partial w} \\ \frac{\partial \chi}{\partial u} & \frac{\partial \chi}{\partial v} & \frac{\partial \chi}{\partial w} \end{vmatrix} \equiv \frac{D(\varphi,\psi,\chi)}{D(u,v,w)}$$

is the Jacobian determinant of the functions $\varphi$, $\psi$, and $\chi$.

Here, we assume, both in (**4.601** 1) and in (**4.601** 2) that
