# Bessel Functions and Functions Associated with Them
**946** ... **8.571**

**Integral representations**

**8.571** $$s_{\mu,\nu}(z) = \frac{\pi}{2}\left[ Y_\nu(z)\int_0^z z^\mu J_\nu(z)\,dz - J_\nu(z)\int_0^z z^\mu Y_\nu(z)\,dz \right]$$ WA 378(9)

**8.572** $$\begin{aligned} s_{\mu,\nu}(z) &= 2^\mu \left(\frac{z}{2}\right)^{\frac{1}{2}(1+\nu+\mu)} \Gamma\left(\frac{1}{2}+\frac{1}{2}\mu-\frac{1}{2}\nu\right) \int_0^{\pi/2} J_{\frac{1}{2}(1+\mu-\nu)}(z\sin\theta)\,(\sin\theta)^{\frac{1}{2}(1+\nu-\mu)}(\cos\theta)^{\nu+\mu}\,d\theta \\ &\qquad [\operatorname{Re}(\nu+\mu+1)>0] \end{aligned}$$ EH II 42(86)

**8.573** Special cases:

1. $$S_{1,2n}(z) = z O_{2n}(z)$$ WA 382(1)
2. $$S_{0,2n+1}(z) = \frac{z}{2n+1}\,O_{2n+1}(z)$$ WA 382(1)
3. $$S_{-1,2n}(z) = \frac{1}{4n}\,S_{2n}(z)$$ WA 382(2)
4. $$S_{0,2n+1}(z) = \frac{1}{2}\,S_{2n+1}(z)$$ WA 382(2)
5. $$S_{\nu,\nu}(z) = \Gamma\left(\nu+\frac{1}{2}\right)\sqrt{\pi}\,2^{\nu-1}\,\mathbf{H}_\nu(z)$$ EH II 42(84)
6. $$S_{\nu,\nu}(z) = [\mathbf{H}_\nu(z)-Y_\nu(z)]\,2^{\nu-1}\sqrt{\pi}\,\Gamma\left(\nu+\frac{1}{2}\right)$$ EH II 42(84)

**8.574** Connections with other special functions:

1. $$\mathbf{J}_\nu(z) = \frac{1}{\pi}\sin(\nu\pi)\left[s_{0,\nu}(z)-\nu\,s_{-1,\nu}(z)\right]$$ EH II 41(82)
2. $$\mathbf{E}_\nu(z) = -\frac{1}{\pi}\left[(1+\cos\nu\pi)\,s_{0,\nu}(z)+\nu(1-\cos\nu\pi)\,s_{-1,\nu}(z)\right]$$ EH II 42(83)

**A connection with a hypergeometric function**

3. $$s_{\mu,\nu}(z) = \frac{z^{\mu+1}}{(\mu-\nu+1)(\mu+\nu+1)}\;{}_1F_2\left(1;\,\frac{\mu-\nu+3}{2},\,\frac{\mu+\nu+3}{2};\,-\frac{z^2}{4}\right)$$ EH II 40(69), WA 378(10)

**8.575** Functional relations:

1. $$s_{\mu+2,\nu}(z) = z^{\mu+1} - \left[(\mu+1)^2-\nu^2\right]s_{\mu,\nu}(z)$$ EH II 41(73), WA 380(1)
2.$^8$ $$s'_{\mu,\nu}(z) + \left(\frac{\nu}{z}\right)s_{\mu,\nu}(z) = (\mu+\nu-1)\,s_{\mu-1,\nu-1}(z)$$ EH II 41(74), WA 380(2)
3. $$s'_{\mu,\nu}(z) - \left(\frac{\nu}{z}\right)s_{\mu,\nu}(z) = (\mu-\nu-1)\,s_{\mu-1,\nu+1}(z)$$ EH II 41(75), WA 380(3)
4. $$\left(2\frac{\nu}{z}\right)s_{\mu,\nu}(z) = (\mu+\nu-1)\,s_{\mu-1,\nu-1}(z)-(\mu-\nu-1)\,s_{\mu-1,\nu+1}(z)$$ EH II 41(76), WA 380(4)
5.$^8$ $$2\,s'_{\mu,\nu}(z) = (\mu+\nu-1)\,s_{\mu-1,\nu-1}(z)+(\mu-\nu-1)\,s_{\mu-1,\nu+1}(z)$$ EH II 41(77), WA 380(5)

In formulas **8.575** 1–5, $s_{\mu,\nu}(z)$ can be replaced with $S_{\mu,\nu}(z)$.
