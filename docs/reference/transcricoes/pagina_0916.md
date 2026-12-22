# Jacobian elliptic functions
**867** ... **8.146**

2. $$\begin{aligned}
\operatorname{cn} u = 1 - \frac{1}{2!}u^2 + \frac{1+4k^2}{4!}u^4 - \frac{1+44k^2+16k^4}{6!}u^6 + \frac{1+408k^2+912k^4+64k^6}{8!}u^8 - \dots \\
\big[\,|u| < |\boldsymbol{K}'|\,\big] \qquad \text{ZH 81(98)}
\end{aligned}$$

3. $$\begin{aligned}
\operatorname{dn} u = 1 - \frac{k^2}{2!}u^2 + \frac{k^2\left(4+k^2\right)}{4!}u^4 - \frac{k^2\left(16+44k^2+k^4\right)}{6!}u^6 + \frac{k^2\left(64+912k^2+408k^4+k^6\right)}{8!}u^8 - \dots \\
\big[\,|u| < |\boldsymbol{K}'|\,\big] \qquad \text{ZH 81(99)}
\end{aligned}$$

4. $$\begin{aligned}
\operatorname{am} u = u - \frac{k^2}{3!}u^3 + \frac{k^2\left(4+k^2\right)}{5!}u^5 - \frac{k^2\left(16+44k^2+k^4\right)}{7!}u^7 + \frac{k^2\left(64+912k^2+408k^4+k^6\right)}{9!}u^9 - \dots \\
\big[\,|u| < |\boldsymbol{K}'|\,\big] \qquad \text{LA 380(4)}
\end{aligned}$$

**8.146** Representation as a trigonometric series or a product $\left(q = e^{-\frac{\pi K'}{K}} = e^{\pi i \tau}\right)$*

1.$^{11}$ $$\operatorname{sn} u = \frac{2\pi}{k\boldsymbol{K}}\sum_{n=1}^{\infty}\frac{q^{n-\frac{1}{2}}}{1-q^{2n-1}}\sin(2n-1)\frac{\pi u}{2\boldsymbol{K}}$$ WH 511a, ZH 84(108)

2.$^{11}$ $$\operatorname{cn} u = \frac{2\pi}{k\boldsymbol{K}}\sum_{n=1}^{\infty}\frac{q^{n-\frac{1}{2}}}{1+q^{2n-1}}\cos(2n-1)\frac{\pi u}{2\boldsymbol{K}}$$ WH 511a, ZH 84(109)

3. $$\operatorname{dn} u = \frac{\pi}{2\boldsymbol{K}} + \frac{2\pi}{\boldsymbol{K}}\sum_{n=1}^{\infty}\frac{q^n}{1+q^{2n}}\cos\frac{n\pi u}{\boldsymbol{K}}$$ WH 511a, ZH 84(110)

4.$^{11}$ $$\operatorname{am} u = \frac{\pi u}{2\boldsymbol{K}} + 2\sum_{n=1}^{\infty}\frac{1}{n}\frac{q^n}{1+q^{2n}}\sin\frac{n\pi u}{\boldsymbol{K}}$$ WH 511a

5. $$\frac{1}{\operatorname{sn} u} = \frac{\pi}{2\boldsymbol{K}}\left[\frac{1}{\sin\frac{\pi u}{2\boldsymbol{K}}} + 4\sum_{n=1}^{\infty}\frac{q^{2n-1}}{1-q^{2n-1}}\sin(2n-1)\frac{\pi u}{2\boldsymbol{K}}\right]$$ LA 369(3)

6. $$\frac{1}{\operatorname{cn} u} = \frac{\pi}{2k'\boldsymbol{K}}\left[\frac{1}{\cos\frac{\pi u}{2\boldsymbol{K}}} + 4\sum_{n=1}^{\infty}(-1)^n\frac{q^{2n-1}}{1+q^{2n-1}}\cos(2n-1)\frac{\pi u}{2\boldsymbol{K}}\right]$$ LA 369(3)

7. $$\frac{1}{\operatorname{dn} u} = \frac{\pi}{2k'\boldsymbol{K}}\left[1 + 4\sum_{n=1}^{\infty}(-1)^n\frac{q^n}{1+q^{2n}}\cos\frac{n\pi u}{\boldsymbol{K}}\right]$$ LA 369(3)

8. $$\frac{\operatorname{sn} u}{\operatorname{cn} u} = \frac{\pi}{2k'\boldsymbol{K}}\left[\tan\frac{\pi u}{2\boldsymbol{K}} + 4\sum_{n=1}^{\infty}(-1)^n\frac{q^{2n}}{1+q^{2n}}\sin\frac{n\pi u}{\boldsymbol{K}}\right]$$ LA 369(4)

9.$^{11}$ $$\frac{\operatorname{sn} u}{\operatorname{dn} u} = -\frac{2\pi}{kk'\boldsymbol{K}}\sum_{n=1}^{\infty}(-1)^n\frac{q^{n-\frac{1}{2}}}{1+q^{2n-1}}\sin(2n-1)\frac{\pi u}{2\boldsymbol{K}}$$ LA 369(4)

10. $$\frac{\operatorname{cn} u}{\operatorname{sn} u} = \frac{\pi}{2\boldsymbol{K}}\left[\cot\frac{\pi u}{2\boldsymbol{K}} - 4\sum_{n=1}^{\infty}\frac{q^{2n}}{1+q^{2n}}\sin\frac{\pi n u}{\boldsymbol{K}}\right]$$ LA 369(5)

*The expansions 1–22 are valid in every strip of the form $\left|\operatorname{Im}\frac{\pi u}{2\boldsymbol{K}}\right| < \frac{1}{2}\pi\,\operatorname{Im}\tau$. The expansions 23–25 are valid in an arbitrary bounded portion of $u$.*
