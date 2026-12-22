# Lommel functions
**945** ... **8.570**

**Asymptotic representation**

**8.566**

1. $$\operatorname{ber}(z) = \frac{e^{\alpha(z)}}{\sqrt{2\pi z}} \cos \beta(z) \qquad \left[ |\arg z| < \frac{\pi}{4} \right] \qquad \text{WA 227(1)}$$

2. $$\operatorname{bei}(z) = \frac{e^{\alpha(z)}}{\sqrt{2\pi z}} \sin \beta(z) \qquad \left[ |\arg z| < \frac{\pi}{4} \right] \qquad \text{WA 227(1)}$$

3. $$\operatorname{ker}(z) = \sqrt{\frac{\pi}{2z}}\, e^{\alpha(-z)} \cos \beta(-z) \qquad \left[ |\arg z| < \frac{5}{4}\pi \right] \qquad \text{WA 227(2)}$$

4. $$\operatorname{kei}(z) = \sqrt{\frac{\pi}{2z}}\, e^{\alpha(-z)} \sin \beta(-z) \qquad \left[ |\arg z| < \frac{5}{4}\pi \right], \qquad \text{WA 227(2)}$$

where

$$\begin{aligned}
\alpha(z) &\sim \frac{z}{\sqrt{2}} + \frac{1}{8z\sqrt{2}} - \frac{25}{384 z^3 \sqrt{2}} - \frac{13}{128 z^4} - \cdots, \\
\beta(z) &\sim \frac{z}{\sqrt{2}} - \frac{\pi}{8} - \frac{1}{8z\sqrt{2}} - \frac{1}{16 z^2} - \frac{25}{384 z^3 \sqrt{2}} + \cdots
\end{aligned}$$

**8.567** Functional relations

1. $$\operatorname{ker}(z) + i \operatorname{kei}(z) = K_0\left(z\sqrt{i}\right) \qquad (\text{see } \mathbf{8.562}) \qquad \text{WA 96(5), DW}$$

2. $$\operatorname{ker}(z) - i \operatorname{kei}(z) = K_0\left(z\sqrt{-i}\right) \qquad (\text{see } \mathbf{8.562}) \qquad \text{WA 96(5), DW}$$

For integrals of Thomson's functions, see **6.87**.

**8.57 Lommel functions**

**8.570** Definitions of the Lommel functions $s_{\mu,\nu}(z)$ and $S_{\mu,\nu}(z)$:

1. $$\begin{aligned}
s_{\mu,\nu}(z) &= \frac{(-1)^m z^{\mu+1+2m}}{[(\mu+1)^2 - \nu^2]\,[(\mu+3)^2 - \nu^2]\,\dots\,[(\mu+2m+1)^2 - \nu^2]} \\
&= z^{\mu-1} \sum_{m=0}^{\infty} \frac{(-1)^m \left(\frac{z}{2}\right)^{2m+2} \Gamma\left(\frac{1}{2}\mu - \frac{1}{2}\nu + \frac{1}{2}\right) \Gamma\left(\frac{1}{2}\mu + \frac{1}{2}\nu + \frac{1}{2}\right)}{\Gamma\left(\frac{1}{2}\mu - \frac{1}{2}\nu + m + \frac{3}{2}\right) \Gamma\left(\frac{1}{2}\mu + \frac{1}{2}\nu + m + \frac{3}{2}\right)} \\
&\quad [\mu \pm \nu \text{ is not a negative odd integer}] \qquad \text{EH II 40(69), WA 377(2)}
\end{aligned}$$

2.$^{11}$ $$\begin{aligned}
S_{\mu,\nu}(z) &= s_{\mu,\nu}(z) + 2^{\mu-1} \Gamma\left(\frac{1}{2}\mu - \frac{1}{2}\nu + \frac{1}{2}\right) \Gamma\left(\frac{1}{2}\mu + \frac{1}{2}\nu + \frac{1}{2}\right) \\
&\quad \times \frac{\cos\left[\frac{1}{2}(\mu-\nu)\pi\right] J_{-\nu}(z) - \cos\left[\frac{1}{2}(\mu+\nu)\pi\right] J_{\nu}(z)}{\sin \nu\pi} \qquad \text{EH II 40(71), WA 379(2)} \\
&= s_{\mu,\nu}(z) + 2^{\mu-1} \Gamma\left(\frac{1}{2}\mu - \frac{1}{2}\nu + \frac{1}{2}\right) \Gamma\left(\frac{1}{2}\mu + \frac{1}{2}\nu + \frac{1}{2}\right) \\
&\quad \times \left\{ \sin\left[\frac{1}{2}(\mu-\nu)\pi\right] J_{\nu}(z) - \cos\left[\frac{1}{2}(\mu-\nu)\pi\right] Y_{\nu}(z) \right\} \qquad \text{EH II 41(71), WA 379(3)}
\end{aligned}$$
