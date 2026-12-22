# Integration of a parabolic cylinder function
**849** ... **7.773**

**7.76 Combinations of parabolic cylinder functions and confluent hypergeometric functions**

**7.761**

1. $$\begin{aligned}
\int_0^\infty e^{\frac{1}{4}t^2} t^{2c-1}\, D_{-\nu}(t)\; {}_1F_1\left(a; c; -\frac{1}{2}pt^2\right) dt \\
= \frac{\pi^{1/2}}{2^{c+\frac{1}{2}\nu}} \frac{\Gamma(2c)\, \Gamma\left(\frac{1}{2}\nu - c + a\right)}{\Gamma\left(\frac{1}{2}\nu\right) \Gamma\left(a + \frac{1}{2} + \frac{1}{2}\nu\right)}\; F\left(a, c+\frac{1}{2}; a+\frac{1}{2}+\frac{1}{2}\nu; 1-p\right) \\
\left[|1-p|<1, \quad \operatorname{Re} c > 0, \quad \operatorname{Re} \nu > 2\operatorname{Re}(c-a)\right] \quad \text{EH II 121(12)}
\end{aligned}$$

2. $$\begin{aligned}
\int_0^\infty e^{\frac{1}{4}t^2} t^{2c-2}\, D_{-\nu}(t)\; {}_1F_1\left(a; c; -\frac{1}{2}pt^2\right) dt \\
= \frac{\pi^{1/2}}{2^{c+\frac{1}{2}\nu-\frac{1}{2}}} \frac{\Gamma(2c-1)\, \Gamma\left(\frac{1}{2}\nu + \frac{1}{2} - c + a\right)}{\Gamma\left(\frac{1}{2}+\frac{1}{2}\nu\right) \Gamma\left(a+\frac{1}{2}\nu\right)}\; F\left(a, c-\frac{1}{2}; a+\frac{1}{2}\nu; 1-p\right) \\
\left[|1-p|<1, \quad \operatorname{Re} c > \frac{1}{2}, \quad \operatorname{Re} \nu > 2\operatorname{Re}(c-a)-1\right] \quad \text{EH II 121(13)}
\end{aligned}$$

**7.77 Integration of a parabolic cylinder function with respect to the index**

**7.771** $$\begin{aligned}
\int_0^\infty \cos(ax)\, D_{x-\frac{1}{2}}(\beta)\, D_{-x-\frac{1}{2}}(\beta)\, dx &= \frac{1}{2}\left(\frac{\pi}{\cos a}\right)^{1/2} \exp\left(-\frac{\beta^2 \cos a}{2}\right) \quad \left[|a|<\tfrac{1}{2}\pi\right] \\
&= 0 \quad \left[|a|>\tfrac{1}{2}\pi\right]
\end{aligned}$$

ET II 298(22)

**7.772**

1. $$\begin{aligned}
\int_{-\frac{1}{2}-i\infty}^{-\frac{1}{2}+i\infty} \Bigg[ \frac{\left(\tan\frac{1}{2}\varphi\right)^\nu}{\cos\frac{1}{2}\varphi}\, D_\nu\left(-e^{\frac{1}{4}i\pi}\xi\right) D_{-\nu-1}\left(e^{\frac{1}{4}i\pi}\eta\right) \\
+ \frac{\left(\cot\frac{1}{2}\varphi\right)^\nu}{\sin\frac{1}{2}\varphi}\, D_{-\nu-1}\left(e^{\frac{1}{4}i\pi}\xi\right) D_\nu\left(-e^{\frac{1}{4}i\pi}\eta\right) \Bigg] \frac{d\nu}{\sin\nu\pi} \\
= -2i(2\pi)^{1/2} \exp\left[-\tfrac{1}{4}i\left(\xi^2-\eta^2\right)\cos\varphi - \tfrac{1}{2}i\xi\eta\sin\varphi\right]
\end{aligned}$$

EH II 125(7)

2. $$\begin{aligned}
\int_{-\frac{1}{2}-i\infty}^{-\frac{1}{2}+i\infty} \frac{\left(\tan\frac{1}{2}\varphi\right)^\nu}{\cos\frac{1}{2}\varphi}\, D_\nu\left(-e^{\frac{1}{4}i\pi}\zeta\right) D_{-\nu-1}\left(e^{\frac{1}{4}i\pi}\eta\right) \frac{d\nu}{\sin\nu\pi} \\
= -2i\, D_0\left[e^{\frac{1}{4}i\pi}\left(\zeta\cos\tfrac{1}{2}\varphi + \eta\sin\tfrac{1}{2}\varphi\right)\right] D_{-1}\left[e^{\frac{1}{4}i\pi}\left(\eta\cos\tfrac{1}{2}\varphi - \zeta\sin\tfrac{1}{2}\varphi\right)\right]
\end{aligned}$$

EH II 125(8)

**7.773**

1. $$\int_{c-i\infty}^{c+i\infty} D_\nu(z) t^\nu \Gamma(-\nu)\, d\nu = 2\pi i e^{-\frac{1}{4}z^2 - zt - \frac{1}{2}t^2} \quad \left[c<0, \quad |\arg t|<\frac{\pi}{4}\right] \quad \text{EH II 126(10)}$$
