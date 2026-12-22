# Struve functions
**943** ... **8.554**

2. $$\mathbf{L}_\nu(z) = \frac{2\left(\frac{z}{2}\right)^\nu}{\sqrt{\pi}\,\Gamma\left(\nu+\frac{1}{2}\right)} \int_0^{\pi/2} \sinh(z\cos\varphi)\,(\sin\varphi)^{2\nu}\,d\varphi$$

$[\operatorname{Re}\nu > -\frac{1}{2}]$ \quad WA 360(11)

**8.552** Special cases:

1.$^6$ $$\mathbf{H}_n(z) = \frac{1}{\pi} \sum_{m=0}^{\left[\frac{n-1}{2}\right]} \frac{\Gamma\left(m+\frac{1}{2}\right)\left(\frac{z}{2}\right)^{n-2m-1}}{\Gamma\left(n+\frac{1}{2}-m\right)} - \mathbf{E}_n(z)$$

$[n=1,2,\ldots]$ \quad EH II 40(66), WA 337(1)

2.$^6$ $$\mathbf{H}_{-n}(z) = (-1)^{n+1}\frac{1}{\pi} \sum_{m=0}^{\left[\frac{n-1}{2}\right]} \frac{\Gamma\left(n-m-\frac{1}{2}\right)\left(\frac{z}{2}\right)^{-n+2m+1}}{\Gamma\left(m+\frac{3}{2}\right)} - \mathbf{E}_{-n}(z)$$

$[n=1,2,\ldots]$ \quad EH II 40(67), WA 337(2)

3. $$\mathbf{H}_{n+\frac{1}{2}}(z) = Y_{n+\frac{1}{2}}(z) + \frac{1}{\pi} \sum_{m=0}^{n} \frac{\Gamma\left(m+\frac{1}{2}\right)\left(\frac{z}{2}\right)^{-2m+n-\frac{1}{2}}}{\Gamma(n+1-m)}$$

$[n=0,1,\ldots]$ \quad EH II 39(64)

4. $$\mathbf{H}_{-(n+\frac{1}{2})}(z) = (-1)^n J_{n+\frac{1}{2}}(z)$$ \quad $[n=0,1,\ldots]$ \quad EH II 39(65)

5. $$\mathbf{L}_{-(n+\frac{1}{2})}(z) = I_{n+\frac{1}{2}}(z)$$ \quad $[n=0,1,\ldots]$ \quad EH II 39(65)

6. $$\mathbf{H}_{\frac{1}{2}}(z) = \frac{\sqrt{2}}{\sqrt{\pi z}}\,(1-\cos z)$$ \quad EH II 39, WA 364(3)

7. $$\mathbf{H}_{\frac{3}{2}}(z) = \left(\frac{z}{2\pi}\right)^{1/2}\left(1+\frac{2}{z^2}\right) - \left(\frac{2}{\pi z}\right)^{1/2}\left(\sin z + \frac{\cos z}{z}\right)$$ \quad WA 364(3)

**8.553** Functional relations:

1. $$\mathbf{H}_\nu\left(ze^{im\pi}\right) = e^{i\pi(\nu+1)m}\,\mathbf{H}_\nu(z)$$ \quad $[m=1,2,3,\ldots]$ \quad WA 362(5)

2. $$\frac{d}{dz}\left[z^\nu \mathbf{H}_\nu(z)\right] = z^\nu \mathbf{H}_{\nu-1}(z)$$ \quad WA 358

3. $$\frac{d}{dz}\left[z^{-\nu} \mathbf{H}_\nu(z)\right] = 2^{-\nu}\pi^{-1/2}\left[\Gamma\left(\nu+\frac{3}{2}\right)\right]^{-1} - z^{-\nu}\mathbf{H}_{\nu+1}(z)$$ \quad WA 359

4. $$\mathbf{H}_{\nu-1}(z) + \mathbf{H}_{\nu+1}(z) = 2\nu z^{-1}\mathbf{H}_\nu(z) + \pi^{-1/2}\left(\frac{z}{2}\right)^\nu \left[\Gamma\left(\nu+\frac{3}{2}\right)\right]^{-1}$$ \quad WA 359(5)

5. $$\mathbf{H}_{\nu-1}(z) - \mathbf{H}_{\nu+1}(z) = 2\mathbf{H}_\nu'(z) - \pi^{-1/2}\left(\frac{z}{2}\right)^\nu \left[\Gamma\left(\nu+\frac{3}{2}\right)\right]^{-1}$$ \quad WA 359(6)

**8.554** Asymptotic representations:

$$\mathbf{H}_\nu(\xi) = Y_\nu(\xi) + \frac{1}{\pi} \sum_{m=0}^{p-1} \frac{\Gamma\left(m+\frac{1}{2}\right)\left(\frac{\xi}{2}\right)^{-2m+\nu-1}}{\Gamma\left(\nu+\frac{1}{2}-m\right)} + O\left(|\xi|^{\nu-2p-1}\right)$$

$[|\arg\xi| < \pi]$ \quad EH II 39(63), WA 363(2)

For the asymptotic representation of $Y_\nu(\xi)$, see **8.451 2**.
