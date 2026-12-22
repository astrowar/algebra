# Bessel and trigonometric functions
**725** ... **6.683**

**6.683**

1. $$\int_0^{\frac{\pi}{2}} J_\nu (z \sin x) \, I_\mu (z \cos x) \tan^{\nu+1} x \, dx = \frac{\left(\frac{z}{2}\right)^\nu \Gamma\left(\frac{\mu-\nu}{2}\right)}{\Gamma\left(\frac{\mu+\nu}{2}+1\right)} J_\mu(z)$$
$[\operatorname{Re} \nu > \operatorname{Re} \mu > -1]$ WA 407(4)

2. $$\int_0^{\frac{\pi}{2}} J_\nu (z_1 \sin x) \, J_\mu (z_2 \cos x) \sin^{\nu+1} x \cos^{\mu+1} x \, dx = \frac{z_1^\nu z_2^\mu J_{\nu+\mu+1}\left(\sqrt{z_1^2+z_2^2}\right)}{\sqrt{(z_1^2+z_2^2)^{\nu+\mu+1}}}$$
$[\operatorname{Re} \nu > -1, \quad \operatorname{Re} \mu > -1]$ WA 410(1)

3. $$\int_0^{\frac{\pi}{2}} J_\nu \left(z \cos^2 x\right) J_\mu \left(z \sin^2 x\right) \sin x \cos x \, dx = \frac{1}{z} \sum_{k=0}^{\infty} (-1)^k J_{\nu+\mu+2k+1}(z)$$
$[\operatorname{Re} \nu > -1, \quad \operatorname{Re} \mu > -1]$ (see also **6.513** 6) WA 414(1)

4. $$\int_0^{\frac{\pi}{2}} J_\mu (z \sin \theta) \, (\sin \theta)^{1-\mu} (\cos \theta)^{2\nu+1} \, d\theta = \frac{s_{\mu+\nu,\nu-\mu+1}(z)}{2^{\mu-1} z^{\nu+1} \Gamma(\mu)}$$
$[\operatorname{Re} \nu > -1]$ WA 407(2)

5. $$\int_0^{\frac{\pi}{2}} J_\mu (z \sin \theta) \, (\sin \theta)^{1-\mu} \, d\theta = \frac{\mathbf{H}_{\mu-\frac{1}{2}}(z)}{\sqrt{\frac{2z}{\pi}}}$$
WA 407(3)

6. $$\int_0^{\frac{\pi}{2}} J_\mu (a \sin \theta) \, (\sin \theta)^{\mu+1} (\cos \theta)^{2\varrho+1} \, d\theta = 2^\varrho \Gamma(\varrho+1) a^{-\varrho-1} J_{\varrho+\mu+1}(a)$$
$[\operatorname{Re} \varrho > -1, \quad \operatorname{Re} \mu > -1]$ WA 406(1), EH II 46(5)

7. $$\begin{aligned} \int_0^{\frac{\pi}{2}} J_\nu (2z \sin \theta) \, (\sin \theta)^\nu (\cos \theta)^{2\nu} \, d\theta \\ = \frac{1}{2} \sum_{m=0}^{\infty} \frac{(-1)^m z^{\nu+2m} \Gamma\left(\nu+m+\frac{1}{2}\right) \Gamma\left(\nu+\frac{1}{2}\right)}{m! \, \Gamma(\nu+m+1) \Gamma(2\nu+m+1)} \\ = \frac{1}{2} z^{-\nu} \sqrt{\pi} \, \Gamma\left(\nu+\frac{1}{2}\right) [J_\nu(z)]^2 \end{aligned}$$
$[\operatorname{Re} \nu > -\frac{1}{2}]$ EH II 47(10)

8. $$\int_0^{\frac{\pi}{2}} J_\nu (z \sin \theta) \, (\sin \theta)^{\nu+1} (\cos \theta)^{-2\nu} \, d\theta = 2^{-\nu} \frac{z^{\nu-1}}{\sqrt{\pi}} \Gamma\left(\frac{1}{2}-\nu\right) \sin z$$
$[-1 < \operatorname{Re} \nu < \frac{1}{2}]$ EH II 68(39)

9. $$\int_0^{\frac{\pi}{2}} J_\nu \left(z \sin^2 \theta\right) J_\nu \left(z \cos^2 \theta\right) (\sin \theta)^{2\nu+1} (\cos \theta)^{2\nu+1} \, d\theta = \frac{\Gamma\left(\frac{1}{2}+\nu\right) J_{2\nu+\frac{1}{2}}(z)}{2^{2\nu+\frac{3}{2}} \Gamma(\nu+1) \sqrt{z}}$$
$[\operatorname{Re} \nu > -\frac{1}{2}]$ WA 409(1)
