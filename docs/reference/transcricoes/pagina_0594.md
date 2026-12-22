# Powers and logarithms
**545** ... **4.267**

3. $$\int_0^\infty (\ln x)^5\,\frac{dx}{(x-1)(x+a)} = \frac{\left[\pi^2+(\ln a)^2\right]^2\left[3\pi^2+(\ln a)^2\right]}{6(1+a)}$$
$[a>0]$ BI (141)(4)

**4.265** $$\int_0^1 (\ln x)^6\,\frac{dx}{1+x^2} = \frac{61\pi^7}{256}$$ BI (109)(25)

**4.266**
1. $$\int_0^1 (\ln x)^7\,\frac{dx}{1+x} = -\frac{127\pi^8}{240}$$ BI (109)(28)
2. $$\int_0^1 (\ln x)^7\,\frac{dx}{1-x} = -\frac{8\pi^8}{15}$$ BI (109)(29)

**4.267**
1. $$\int_0^1 \frac{1-x}{1+x}\,\frac{dx}{\ln x} = \ln\frac{2}{\pi}$$ BI (127)(3)
2. $$\int_0^1 \frac{(1-x)^2}{1+x^2}\,\frac{dx}{\ln x} = \ln\frac{\pi}{4}$$ BI (128)(2)
3.$^8$ $$\int_0^1 \frac{(1-x)^2}{1+2x\cos\frac{mx}{n}+x^2}\cdot\frac{dx}{\ln x}$$
$$\begin{aligned}
&= \frac{1}{\sin\left(\frac{m\pi}{n}\right)}\sum_{k=1}^{n-1}(-1)^k\sin\left(\frac{km\pi}{n}\right)\ln\frac{\left\{\Gamma\left(\frac{n+k+1}{2n}\right)\right\}^2\Gamma\left(\frac{k+2}{2n}\right)\Gamma\left(\frac{k}{2n}\right)}{\left\{\Gamma\left(\frac{k+1}{2n}\right)\right\}^2\Gamma\left(\frac{n+k}{2n}\right)\Gamma\left(\frac{n+k+2}{2n}\right)} \quad [m+n \text{ is odd}]\\
&= \frac{1}{\sin\left(\frac{m\pi}{n}\right)}\sum_{k=1}^{\lfloor\frac{1}{2}(n-1)\rfloor}(-1)^k\sin\left(\frac{km\pi}{n}\right)\ln\frac{\left\{\Gamma\left(\frac{n-k+1}{n}\right)\right\}^2\Gamma\left(\frac{k+2}{n}\right)\Gamma\left(\frac{k}{n}\right)}{\left\{\Gamma\left(\frac{k+1}{n}\right)\right\}^2\Gamma\left(\frac{n-k}{n}\right)\Gamma\left(\frac{n-k+2}{n}\right)} \quad [m+n \text{ is even}]\\
&\hspace{6em} [m<n]
\end{aligned}$$ BI (130)(3)

4. $$\int_0^1 \frac{1-x}{1+x}\cdot\frac{1}{1+x^2}\cdot\frac{dx}{\ln x} = -\frac{\ln 2}{2}$$ BI (130)(16)
5. $$\int_0^1 \frac{1-x}{1+x}\cdot\frac{x^2}{1+x^2}\cdot\frac{dx}{\ln x} = \ln\frac{2\sqrt{2}}{\pi}$$ BI (130)(17)
6.$^{11}$ $$\int_0^1 (1-x)^p\,\frac{dx}{\ln x} = \sum_{k=1}^\infty (-1)^k \binom{p}{k} \ln(1+k) \quad [p \ge 1]$$ BI (123)(2)
7. $$\int_0^1 \left(\frac{1-x^p}{1-x}-p\right)\frac{dx}{\ln x} = \ln\Gamma(p+1)$$ GW (326)(10)
8. $$\int_0^1 \frac{x^{p-1}-x^{q-1}}{\ln x}\,dx = \ln\frac{p}{q} \quad [p>0,\quad q>0]$$ FI II 647
9. $$\int_0^1 \frac{x^{p-1}-x^{q-1}}{\ln x}\cdot\frac{dx}{1+x} = \ln\frac{\Gamma\left(\frac{q}{2}\right)\Gamma\left(\frac{p+1}{2}\right)}{\Gamma\left(\frac{p}{2}\right)\Gamma\left(\frac{q+1}{2}\right)} \quad [p>0,\quad q>0]$$ FI II 186
10. $$\int_0^1 \frac{x^{p-1}-x^{-p}}{(1+x)\ln x}\,dx = \frac{1}{2}\int_0^\infty \frac{x^{p-1}-x^{-p}}{(1+x)\ln x}\,dx = \ln\left(\tan\frac{p\pi}{2}\right)$$
$[0<p<1]$ FI II 816
