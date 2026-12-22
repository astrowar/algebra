# The gamma function, the exponential, and powers
**653** ... **6.422**

3. $$\int_{\gamma-i\infty}^{\gamma+i\infty} \Gamma(-s)\,\Gamma(\beta+s)\,t^{s}\,ds = 2\pi i\,\Gamma(\beta)(1+t)^{-\beta} \qquad [0 > \gamma > \operatorname{Re}(1-\beta), \quad |\arg t| < \pi]$$

EH I 256, BU 75

4. $$\int_{-\infty i}^{\infty i} \Gamma\left(\frac{t-p}{2}\right)\Gamma(-t)\left(\sqrt{2}\right)^{t-p-2} z^{t}\,dt = 2\pi i e^{\frac{1}{4}z^2}\,\Gamma(-p)\,D_p(z)$$

$$[|\arg z| < \tfrac{3}{4}\pi, \quad p \text{ is not a positive integer}] \quad \text{WH}$$

5. $$\int_{-i\infty}^{i\infty} \Gamma(s)\,\Gamma\left(\tfrac{1}{2}\nu + \tfrac{1}{4} - s\right)\Gamma\left(\tfrac{1}{2}\nu - \tfrac{1}{4} - s\right) \left(\frac{z^2}{2}\right)^{s} ds$$
$$= 2\pi i \cdot 2^{\frac{1}{4} - \frac{1}{2}\nu} z^{-\frac{1}{2}} e^{\frac{3}{4}z^2}\,\Gamma\left(\tfrac{1}{2}\nu + \tfrac{1}{4}\right)\Gamma\left(\tfrac{1}{2}\nu - \tfrac{1}{4}\right) D_\nu(z)$$
$$[|\arg z| < \tfrac{3}{4}\pi, \quad \nu \neq \tfrac{1}{2}, \quad -\tfrac{1}{2}, \quad -\tfrac{3}{2}, \ldots] \quad \text{EH II 120}$$

6.$^{3}$ $$\int_{c-i\infty}^{c+i\infty} \left(\tfrac{1}{2}x\right)^{-s} \Gamma\left(\tfrac{1}{2}\nu + \tfrac{1}{2}s\right) \left[\Gamma\left(1 + \tfrac{1}{2}\nu - \tfrac{1}{2}s\right)\right]^{-1} ds = 4\pi i\, J_\nu(x)$$

$$[x > 0, \quad -\operatorname{Re}\nu < c < 1] \quad \text{EH II 21(34)}$$

7. $$\int_{-c-i\infty}^{-c+i\infty} \Gamma(-\nu - s)\,\Gamma(-s)\,\left(-\tfrac{1}{2}iz\right)^{\nu+2s} ds = -2\pi^2 e^{\frac{1}{2}i\nu\pi}\, H_\nu^{(1)}(z)$$

$$\left[|\arg(-iz)| < \frac{\pi}{2}, \quad 0 < \operatorname{Re}\nu < c\right]$$

EH II 83(34)

8. $$\int_{-c-i\infty}^{-c+i\infty} \Gamma(-\nu - s)\,\Gamma(-s)\,\left(\tfrac{1}{2}iz\right)^{\nu+2s} ds = 2\pi^2 e^{-\frac{1}{2}i\nu\pi}\, H_\nu^{(2)}(z)$$

$$\left[|\arg(iz)| < \frac{\pi}{2}, \quad 0 < \operatorname{Re}\nu < c\right]$$

EH II 83(35)

9. $$\int_{-i\infty}^{i\infty} \Gamma(-s)\,\frac{\left(\frac{1}{2}x\right)^{\nu+2s}}{\Gamma(\nu + s + 1)}\,ds = 2\pi i\, J_\nu(x) \qquad [x > 0, \quad \operatorname{Re}\nu > 0] \quad \text{EH II 83(36)}$$

10. $$\int_{-i\infty}^{i\infty} \Gamma(-s)\,\Gamma(-2\nu - s)\,\Gamma\left(\nu + s + \tfrac{1}{2}\right)\,(-2iz)^{s}\,ds = -\pi^{\frac{5}{2}} e^{-i(z-\nu\pi)}\, \sec(\nu\pi)(2z)^{-\nu}\, H_\nu^{(1)}(z)$$

$$[|\arg(-iz)| < \tfrac{3}{2}\pi, \quad 2\nu \neq \pm 1, \quad \pm 3\ldots]$$

EH II 83(37)

11. $$\int_{-i\infty}^{i\infty} \Gamma(-s)\,\Gamma(-2\nu - s)\,\Gamma\left(\nu + s + \tfrac{1}{2}\right)\,(2iz)^{s}\,ds = \pi^{\frac{5}{2}} e^{i(z-\nu\pi)}\, \sec(\nu\pi)(2z)^{-\nu}\, H_\nu^{(2)}(z)$$

$$[|\arg(iz)| < \tfrac{3}{2}\pi, \quad 2\nu \neq \pm 1, \quad \pm 3\ldots]$$

EH II 84(38)

12. $$\int_{-i\infty}^{i\infty} \Gamma(s)\,\Gamma\left(\tfrac{1}{2} - s - \nu\right)\Gamma\left(\tfrac{1}{2} - s + \nu\right)\,(2z)^{s}\,ds = 2^{\frac{3}{2}}\pi^{\frac{3}{2}} i z^{\frac{1}{2}} e^z \sec(\nu\pi)\, K_\nu(z)$$

$$[|\arg z| < \tfrac{3}{2}\pi, \quad 2\nu \neq \pm 1, \quad \pm 3, \ldots]$$

EH II 84(39)

13. $$\int_{-\frac{1}{2}-i\infty}^{-\frac{1}{2}+i\infty} \frac{\Gamma(-s)}{s\,\Gamma(1+s)}\,x^{2s}\,ds = 4\pi \int_{2x}^{\infty} \frac{J_0(t)}{t}\,dt \qquad [x > 0] \quad \text{MO 41}$$
