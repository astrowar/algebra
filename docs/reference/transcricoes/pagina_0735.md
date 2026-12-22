# Bessel Functions
**686** ... **6.578**

8.$^{11}$
$$\begin{aligned}
&\int_0^\infty x^{1-\mu} J_\mu(ax)\, J_\nu(bx)\, J_\nu(cx)\, dx \\
&\quad = \sqrt{\frac{2}{\pi^3}}\, a^{-\mu} (bc)^{\mu-1} (\sinh u)^{\mu-\frac{1}{2}} \sin[(\mu-\nu)\pi]\, e^{(\mu-\frac{1}{2})\pi i}\, Q_{\nu-\frac{1}{2}}^{\frac{1}{2}-\mu}(\cosh u) \quad [a > b+c] \\
&\quad = \frac{1}{\sqrt{2\pi}}\, a^{-\mu} (bc)^{\mu-1} (\sin v)^{\mu-\frac{1}{2}} P_{\nu-\frac{1}{2}}^{\frac{1}{2}-\mu}(\cos v) \quad [|b-c| < a < b+c] \\
&\quad = 0 \quad [0 < a < |b-c|]
\end{aligned}$$
$$[2bc\cosh u = a^2 - b^2 - c^2, \quad 2bc\cos v = b^2 + c^2 - a^2, \quad b>0, \quad c>0; \quad \operatorname{Re}\nu > -1, \operatorname{Re}\mu > -\tfrac{1}{2}]$$

9.
$$\begin{aligned}
&\int_0^\infty J_\nu(ax)\, J_\nu(bx)\, J_\nu(cx)\, x^{1-\nu}\, dx = 0 \quad [0 < c \le |a-b| \ \text{or}\ c \ge a+b] \\
&\quad = \frac{2^{\nu-1}\Delta^{2\nu-1}}{(abc)^\nu\, \Gamma\left(\nu+\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\right)} \quad [|a-b| < c < a+b] \\
&\Delta = \frac{1}{4}\sqrt{[c^2-(a-b)^2]\,[(a+b)^2-c^2]}, \quad [a>0, \quad b>0, \quad c>0; \quad \operatorname{Re}\nu > -\tfrac{1}{2}]
\end{aligned}$$

$(\Delta > 0$ is equal to the area of a triangle whose sides are $a$, $b$, and $c$.)

10.$^{11}$
$$\begin{aligned}
&\int_0^\infty x^{\nu+1} K_\mu(ax)\, K_\mu(bx)\, J_\nu(cx)\, dx = \frac{\sqrt{\pi}\, c^\nu\, \Gamma(\nu+\mu+1)\,\Gamma(\nu-\mu+1)}{2^{3/2}(ab)^{\nu+1}(u^2-1)^{\frac{1}{2}\nu+\frac{1}{4}}}\, P_{\mu-\frac{1}{2}}^{-\nu-\frac{1}{2}}(u) \\
&[2abu = a^2+b^2+c^2, \quad \operatorname{Re}(a+b) > |\operatorname{Im} c|, \quad \operatorname{Re}(\nu\pm\mu) > -1, \quad \operatorname{Re}\nu > -1] \quad \text{ET II 67(30)}
\end{aligned}$$

11.$^{11}$
$$\begin{aligned}
&\int_0^\infty x^{\nu+1} K_\mu(ax)\, I_\mu(bx)\, J_\nu(cx)\, dx = \frac{(ab)^{-\nu-1} c^\nu e^{-(\nu+\frac{1}{2})\pi i}\, Q_{\mu-\frac{1}{2}}^{\nu+\frac{1}{2}}(u)}{\sqrt{2\pi}\,(u^2-1)^{\frac{1}{2}\nu+\frac{1}{4}}} \quad 2abu = a^2+b^2+c^2 \\
&[\operatorname{Re} a > |\operatorname{Re} b| + |\operatorname{Im} c|; \quad \operatorname{Re}\nu > -1, \quad \operatorname{Re}(\mu+\nu) > -1] \quad \text{ET II 66(24)}
\end{aligned}$$

12.$^{8}$
$$\begin{aligned}
&\int_0^\infty x^{\nu+1} [J_\nu(ax)]^2\, Y_\nu(bx)\, dx = 0 \quad [0 < b < 2a, \quad |\operatorname{Re}\nu| < \tfrac{1}{2}] \\
&\quad = \frac{2^{3\nu+1} a^{2\nu} b^{-\nu-1}}{\sqrt{\pi}\,\Gamma\left(\frac{1}{2}-\nu\right)}\, (b^2-4a^2)^{-\nu-\frac{1}{2}} \quad [0 < 2a < b, \quad |\operatorname{Re}\nu| < \tfrac{1}{2}]
\end{aligned}$$
ET II 109(3)

13.
$$\begin{aligned}
&\int_0^\infty x^{\nu+1} J_\nu(ax)\, Y_\nu(ax)\, J_\nu(bx)\, dx \\
&\quad = 0 \quad [a>0, \quad |\operatorname{Re}\nu| < \tfrac{1}{2}, \quad 0 < b < 2a] \\
&\quad = -\frac{2^{3\nu+1} a^{2\nu} b^{-\nu-1}}{\sqrt{\pi}\,\Gamma\left(\frac{1}{2}-\nu\right)}\, (b^2-4a^2)^{-\nu-\frac{1}{2}} \quad [a>0, \quad 2a < b < \infty, \quad |\operatorname{Re}\nu| < \tfrac{1}{2}]
\end{aligned}$$
ET II 55(49)

14.
$$\begin{aligned}
&\int_0^\infty x^{\nu+1} J_\mu(xa\sin\psi)\, J_\nu(xa\sin\varphi)\, K_\mu(xa\cos\varphi\cos\psi)\, dx \\
&\quad = \frac{2^\nu\, \Gamma(\mu+\nu+1)\, (\sin\varphi)^\nu\, \left(\cos\frac{\alpha}{2}\right)^{2\nu+1}}{a^{\nu+2}(\cos\psi)^{2\nu+2}}\, P_\nu^{-\mu}(\cos\alpha)
\end{aligned}$$
$$\left[\tan\frac{1}{2}\alpha = \tan\psi\cos\varphi, \quad a>0, \quad \frac{\pi}{2} > \varphi > 0, \quad 0 < \psi < \frac{\pi}{2}, \quad \operatorname{Re}\nu > -1, \quad \operatorname{Re}(\mu+\nu) > -1\right]$$
ET II 64(11)
