# Bessel functions and powers
**679** ... **6.567**

8.$^{11}$
$$\begin{aligned}
\int_0^\infty \frac{x^{\varrho-1} J_\nu(ax)}{(x^2+k^2)^{\mu+1}}\,dx
&= \frac{a^\nu k^{\varrho+\nu-2\mu-2}\,\Gamma\left(\frac{1}{2}\varrho+\frac{1}{2}\nu\right)\Gamma\left(\mu+1-\frac{1}{2}\varrho-\frac{1}{2}\nu\right)}{2^{\nu+1}\,\Gamma(\mu+1)\,\Gamma(\nu+1)}\\
&\quad\times\,{}_1F_2\left(\frac{\varrho+\nu}{2};\ \frac{\varrho+\nu}{2}-\mu,\ \nu+1;\ \frac{a^2k^2}{4}\right)\\
&\quad+\frac{a^{2\mu+2-\varrho}\,\Gamma\left(\frac{1}{2}\nu+\frac{1}{2}\varrho-\mu-1\right)}{2^{2\mu+3-\varrho}\,\Gamma\left(\mu+2+\frac{1}{2}\nu-\frac{1}{2}\varrho\right)}\\
&\quad\times\,{}_1F_2\left(\mu+1;\ \mu+2+\frac{\nu-\varrho}{2},\ \mu+2-\frac{\nu+\varrho}{2};\ \frac{a^2k^2}{4}\right)\\
&\quad\left[a>0,\quad -\operatorname{Re}\nu<\operatorname{Re}\varrho<2\operatorname{Re}\mu+\frac{7}{2},\quad \operatorname{Re}k>0\right]\quad\text{WA 477(1)}
\end{aligned}$$

**6.566**

1.
$$\begin{aligned}
\int_0^\infty x^\mu\,Y_\nu(bx)\,\frac{dx}{x^2+a^2}
&= 2^{\mu-2}\pi^{-1}b^{1-\mu}\\
&\quad\times\cos\left[\frac{\pi}{2}\,(\mu-\nu+1)\right]\Gamma\left(\frac{1}{2}\mu+\frac{1}{2}\nu-\frac{1}{2}\right)\Gamma\left(\frac{1}{2}\mu-\frac{1}{2}\nu-\frac{1}{2}\right)\\
&\quad\times\,{}_1F_2\left(1;\ 2-\frac{\mu+1+\nu}{2},\ 2-\frac{\mu+1-\nu}{2};\ \frac{a^2b^2}{4}\right)\\
&\quad-\frac{1}{2}\pi a^{\mu-1}\operatorname{cosec}\left[\frac{\pi}{2}(\mu+\nu+1)\right]\cot\left[\frac{\pi}{2}(\mu-\nu+1)\right]I_\nu(ab)\\
&\quad-a^{\mu-1}\operatorname{cosec}\left[\frac{\pi}{2}(\mu-\nu+1)\right]K_\nu(ab)\\
&\quad\left[b>0,\quad \operatorname{Re}a>0,\quad |\operatorname{Re}\nu|-1<\operatorname{Re}\mu<\frac{5}{2}\right]\quad\text{ET II 100(17)}
\end{aligned}$$

2.
$$\begin{aligned}
\int_0^\infty x^{\nu+1} J_\nu(ax)\,\frac{dx}{x^2+b^2} &= b^\nu K_\nu(ab)\\
&\quad\left[a>0,\quad \operatorname{Re}b>0,\quad -1<\operatorname{Re}\nu<\frac{3}{2}\right]
\end{aligned}$$
EH II 96(58)

3.
$$\begin{aligned}
\int_0^\infty x^\nu K_\nu(ax)\,\frac{dx}{x^2+b^2} &= \frac{\pi^2 b^{\nu-1}}{4\cos\nu\pi}\left[\mathbf{H}_{-\nu}(ab)-Y_{-\nu}(ab)\right]\\
&\quad\left[a>0,\quad \operatorname{Re}b>0,\quad \operatorname{Re}\nu>-\frac{1}{2}\right]
\end{aligned}$$
WA 468(9)

4.
$$\begin{aligned}
\int_0^\infty x^{-\nu} K_\nu(ax)\,\frac{dx}{x^2+b^2} &= \frac{\pi^2}{4b^{\nu+1}\cos\nu\pi}\left[\mathbf{H}_\nu(ab)-Y_\nu(ab)\right]\\
&\quad\left[a>0,\quad \operatorname{Re}b>0,\quad \operatorname{Re}\nu<\frac{1}{2}\right]
\end{aligned}$$
WA 468(10)

5.
$$\begin{aligned}
\int_0^\infty x^{-\nu} J_\nu(ax)\,\frac{dx}{x^2+b^2} &= \frac{\pi}{2b^{\nu+1}}\left[I_\nu(ab)-\mathbf{L}_\nu(ab)\right]\\
&\quad\left[a>0,\quad \operatorname{Re}b>0,\quad \operatorname{Re}\nu>-\frac{5}{2}\right]
\end{aligned}$$
WA 468(11)

**6.567**

1.
$$\begin{aligned}
\int_0^1 x^{\nu+1}\,(1-x^2)^\mu\,J_\nu(bx)\,dx &= 2^\mu\,\Gamma(\mu+1)\,b^{-(\mu+1)}\,J_{\nu+\mu+1}(b)\\
&\quad\left[b>0,\quad \operatorname{Re}\nu>-1,\quad \operatorname{Re}\mu>-1\right]
\end{aligned}$$
ET II 26(33)a
