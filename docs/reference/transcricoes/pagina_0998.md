# Neumann’s and Schläfli’s polynomials
**949** ... **8.591**

**8.583** Asymptotic expansions:

1.$^{6}$
$$\begin{aligned}
\mathbf{J}_{\nu}(z) = J_{\nu}(z) &+ \frac{\sin \nu\pi}{\pi z}\left[\sum_{n=0}^{p-1}(-1)^{n}2^{2n}\frac{\Gamma\left(n+\frac{1+\nu}{2}\right)\Gamma\left(n+\frac{1-\nu}{2}\right)}{\Gamma\left(\frac{1+\nu}{2}\right)\Gamma\left(\frac{1-\nu}{2}\right)}z^{-2n}\right.\\
&\left.+ O\left(|z|^{-2p}\right) - \nu\sum_{n=0}^{p-1}(-1)^{n}2^{2n}\frac{\Gamma\left(n+1+\frac{1}{2}\nu\right)\Gamma\left(n+1-\frac{1}{2}\nu\right)}{\Gamma\left(1+\frac{1}{2}\nu\right)\Gamma\left(1-\frac{1}{2}\nu\right)}z^{-2n-1} + \nu O\left(|z|^{-2p-1}\right)\right]
\end{aligned}$$
$$[|\arg z| < \pi] \quad \text{EH II 37(47), WA 344(1)}$$

2.
$$\begin{aligned}
\mathbf{E}_{\nu}(z) = &- Y_{\nu}(z)\\
&- \frac{1+\cos(\nu\pi)}{\pi z}\left[\sum_{n=0}^{p-1}(-1)^{n}2^{2n}\frac{\Gamma\left(n+\frac{1+\nu}{2}\right)\Gamma\left(n+\frac{1-\nu}{2}\right)}{\Gamma\left(\frac{1+\nu}{2}\right)\Gamma\left(\frac{1-\nu}{2}\right)}z^{-2n} + O\left(|z|^{-2p}\right)\right]\\
&- \frac{\nu(1-\cos\nu\pi)}{z\pi}\left[\sum_{n=0}^{p-1}(-1)^{n}2^{2n}\frac{\Gamma\left(n+1+\frac{1}{2}\nu\right)\Gamma\left(n+1-\frac{1}{2}\nu\right)}{\Gamma\left(1+\frac{1}{2}\nu\right)\Gamma\left(1-\frac{1}{2}\nu\right)}z^{-2n-1} + O\left(|z|^{-2p-1}\right)\right]
\end{aligned}$$
$$\text{WA344(2), EH II 37(48)}$$

For the asymptotic expansion of $J_{\nu}(z)$ and $Y_{\nu}(z)$, see **8.451**.

**8.584** The Anger and Weber functions satisfy the differential equation

$$y'' + z^{-1}y' + \left(1-\frac{\nu^2}{z^2}\right)y = f(\nu,z),$$

where $f(\nu,z) = \frac{z-\nu}{\pi z^2}\sin\nu\pi$ for $\mathbf{J}_{\nu}(z)$

and $f(\nu,z) = -\frac{1}{\pi z^2}[z+\nu+(z-\nu)\cos\nu\pi]$ for $\mathbf{E}_{\nu}(z)$

WA 341(9), EH II 37(44)

EH II 37(45), WA 341(10)

**8.59 Neumann’s and Schläfli’s polynomials: $O_n(z)$ and $S_n(z)$**

**8.590** Definition of Neumann’s polynomials

1. $$O_n(z) = \frac{1}{4}\sum_{m=0}^{\lfloor\frac{n}{2}\rfloor}\frac{n(n-m-1)!}{m!}\left(\frac{z}{2}\right)^{2m-n-1} \quad [n \geq 1]$$
WA 299(2), EH II 33(6)

2. $$O_{-n}(z) = (-1)^n O_n(z) \quad [n \geq 1]$$
WA 303(8)

3. $$O_0(z) = \frac{1}{z}$$
WA 299(3), EH II 33(7)

4. $$O_1(z) = \frac{1}{z^2}$$
EH II 33(7)

5. $$O_2(z) = \frac{1}{z} + \frac{4}{z^3}$$
EH II 33(7)

In general, $O_n(z)$ is a polynomial in $z^{-1}$ of degree $n+1$.

**8.591** Functional relations:

1. $$O_0'(z) = -O_1(z)$$
EH II 33(9), WA 301(3)

2. $$2O_n'(z) = O_{n-1}(z) - O_{n+1}(z) \quad [n \geq 1]$$
EH II 33(10), WA 301(2)
