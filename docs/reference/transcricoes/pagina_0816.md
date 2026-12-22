# Eigenfunctions of Helmholtz equation
**767** ... **6.941**

**6.93 Combinations of Mathieu and Bessel functions**

**6.931**

1. $$\int_0^{\pi} J_0\left\{k\left[2\left(\cos 2u + \cos 2z\right)\right]^{1/2}\right\} \operatorname{ce}_{2n}(u,q)\,du = \frac{\pi\left[A_0^{(2n)}\right]^2}{\operatorname{ce}_{2n}(0,q)\,\operatorname{ce}_{2n}\left(\frac{\pi}{2},q\right)}\,\operatorname{ce}_{2n}(z,q) \quad \text{MA}$$

2. $$\int_0^{2\pi} Y_0\left\{k\left[2\left(\cos 2u + \cosh 2z\right)\right]^{1/2}\right\} \operatorname{ce}_{2n}(u,q)\,du = \frac{2\pi\left[A_0^{(2n)}\right]^2}{\operatorname{ce}_{2n}(0,q)\,\operatorname{ce}_{2n}\left(\frac{\pi}{2},q\right)}\,\operatorname{Fey}_{2n}(z,q) \quad \text{MA}$$

**6.94 Relationships between eigenfunctions of the Helmholtz equation in different coordinate systems**

**Notation:** Particular solutions of the Helmholtz equation in three-dimensional infinite space

$$\nabla^2 \Psi + k^2 \Psi = 0$$

in Cartesian $(x,y,z)$, spherical $(r,\theta,\phi)$, and cylindrical $(\rho,z,\phi)$ coordinates are

$$\Psi_{k_x k_y k_z}(x,y,z) \propto e^{i(k_x x + k_y y + k_z z)} \quad \text{with} \quad k^2 = k_x^2 + k_y^2 + k_z^2$$

$$\Psi_{lm}(r,\theta,\phi) \propto e^{im\phi}\sqrt{\frac{k}{r}}\,Z_{l+1/2}(kr)\,P_l^m(\cos\theta)$$

$$\Psi_{mk_z}(\rho,z,\phi) \propto e^{i(m\phi + k_z z)}\,Z_{l+1/2}\left(\rho\sqrt{k^2 - k_z^2}\right)$$

with $P_l^m(\cos\theta)$ the associated Legendre function, $Z$ is any Bessel function, $m = 0,1,\ldots,l$; $l \in \mathbb{N}$, $r^2 = \rho^2 + z^2$, $\rho = r\sin\theta$, $z = r\cos\theta$, $\phi = \operatorname{arccot}(x/y)$, and $k_t^2 = k^2 - k_z^2$.

**6.941**

1. $$\int_{-k}^{k} e^{i\rho z}\,J_m\left(\rho\sqrt{k^2 - \rho^2}\right)P_l^m\left(\frac{\rho}{k}\right)\,d\rho = i^{l-m}\sqrt{\frac{2\pi k}{r}}\,J_{l+1/2}(kr)\,P_l^m\left(\frac{z}{r}\right)$$
$$[\rho > 0, \quad l \ge m \ge 0]$$

2. $$\int_{-\infty}^{\infty} e^{-i\rho z}\,J_{l+1/2}(kr)\,P_l^m\left(\frac{z}{r}\right)\,dz = i^{m-l}\sqrt{\frac{2\pi r}{k}}\,J_m\left(\rho\sqrt{k^2 - \rho^2}\right)P_l^m\left(\frac{\rho}{k}\right)$$
$$[\rho > 0, \quad l \ge m \ge 0]$$

3. $$\begin{aligned}\int_0^{\infty} J_m(\rho k_t)\cos\left[k_x x + m\arcsin\left(\frac{x}{\rho}\right)\right]\,dx &= \frac{(-1)^m}{\sqrt{k_t^2 - k_x^2}}\cos\left[y\sqrt{k_t^2 - k_x^2} + m\arccos\left(\frac{k_x}{k_t}\right)\right] \quad \left[k_x^2 < k_t^2\right] \\ &= 0 \quad \left[k_x^2 > k_t^2\right]\end{aligned}$$
