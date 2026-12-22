# Mathieu Functions
**768** ... **6.941**

4. $$\begin{aligned} \int_0^\infty Y_m\left(\rho k_t\right) \cos\left[k_x x + m \arcsin\left(\frac{x}{\rho}\right)\right] dx \\ = \frac{(-1)^m}{\sqrt{k_t^2 - k_x^2}} \sin\left[y\sqrt{k_t^2 - k_x^2} + m \arccos\left(\frac{k_x}{k_t}\right)\right] \qquad \left[k_x^2 < k_t^2\right] \\ = \frac{(-1)^m}{\sqrt{k_x^2 - k_t^2}} \exp\left[-y\sqrt{k_x^2 - k_t^2} - m \operatorname{sign}\left(k_x\right) \operatorname{arccosh}\left(\frac{|k_x|}{k_t}\right)\right] \qquad \left[k_x^2 > k_t^2\right] \end{aligned}$$

5. $$\int_{-\infty}^\infty H_{l+1/2}^{(j)}(kr) \, P_l^m\left(\frac{z}{r}\right) e^{-ik_z z} \, dz = i^{m-l} \sqrt{\frac{2\pi r}{k}} \, H_m^{(j)}\left(\rho\sqrt{k^2 - k_z^2}\right) P_l^m\left(\frac{k_z}{k}\right)$$
$$\left[\rho > 0\right]$$
The result is true for $j=1$ if $\pi > \arg \sqrt{k^2 - k_z^2} \geq 0$, for $j=2$ if $-\pi < \arg \sqrt{k^2 - k_z^2} \leq 0$.

6. $$\int_{-\infty}^\infty H_m^{(j)}\left(\rho\sqrt{k^2 - k_z^2}\right) P_l^m\left(\frac{k_z}{k}\right) e^{ik_z z} \, dk_z = i^{l-m} \sqrt{\frac{2\pi k}{r}} \, H_{l+1/2}^{(j)}(kr) \, P_l^m\left(\frac{z}{r}\right)$$
The result is true for $j=1$ if $\pi > \arg \sqrt{k^2 - k_z^2} \geq 0$, for $j=2$ if $-\pi < \arg \sqrt{k^2 - k_z^2} \leq 0$.

7. $$\begin{aligned} \int_{-\infty}^\infty J_{l+1/2}(kr) \, P_l^m\left(\frac{z}{r}\right) e^{-ik_z z} \, dz &= i^{m-l} \sqrt{\frac{2\pi r}{k}} \, J_m\left(\rho\sqrt{k^2 - k_z^2}\right) P_l^m\left(\frac{k_z}{k}\right) \qquad \left[k_z^2 < k^2\right] \\ &= 0 \qquad \left[k_z^2 > k^2\right] \end{aligned}$$

8. $$\int_{-k}^k J_m\left(\rho\sqrt{k^2 - k_z^2}\right) P_l^m\left(\frac{k_z}{k}\right) e^{ik_z z} \, dk_z = i^{l-m} \sqrt{\frac{2\pi k}{r}} \, J_{l+1/2}(kr) \, P_l^m\left(\frac{z}{r}\right)$$

9. $$\begin{aligned} \int_{-\infty}^\infty Y_{l+1/2}(kr) \, P_l^m\left(\frac{z}{r}\right) e^{-ik_z z} \, dz &= i^{m-l} \sqrt{\frac{2\pi r}{k}} \, Y_m\left(\rho\sqrt{k^2 - k_z^2}\right) P_l^m\left(\frac{k_z}{k}\right) \qquad \left[k_z^2 < k^2\right] \\ &= -2i^{m-l} \sqrt{\frac{2r}{k\pi}} \, K_m\left(\rho\sqrt{k_z^2 - k^2}\right) P_l^m\left(\frac{k_z}{k}\right) \qquad \left[k_z^2 > k^2\right] \end{aligned}$$

10. $$\begin{aligned} i^{l-m} \int_{-k}^k Y_m\left(\rho\sqrt{k^2 - k_z^2}\right) P_l^m\left(\frac{k_z}{k}\right) e^{ik_z z} \, dk_z \\ - \frac{4}{\pi} \int_k^\infty \cos\left[k_z z + \frac{1}{2}\pi(m-l)\right] P_l^m\left(\frac{k_z}{k}\right) K_m\left(\rho\sqrt{k_z^2 - k^2}\right) e^{ik_z z} \, dk_z \\ = \sqrt{\frac{2\pi k}{r}} \, Y_{l+1/2}(kr) \, P_l^m\left(\frac{z}{r}\right) \end{aligned}$$
