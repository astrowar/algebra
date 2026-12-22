# Bessel Functions and Functions Associated with Them
**948** ... **8.580**

$$\frac{\partial^2 U}{\partial z^2} - \frac{1}{z}\frac{\partial U}{\partial z} + \frac{z^2 U}{w^2} = \left(\frac{w}{z}\right)^{\nu-2} J_\nu(z)$$

WA 592(2)

4. The function $V_\nu(w, z)$ is a particular solution of the differential equation

$$\frac{\partial^2 V}{\partial z^2} - \frac{1}{z}\frac{\partial V}{\partial z} + \frac{z^2 V}{w^2} = \left(\frac{w}{z}\right)^{-\nu} J_{-\nu+2}(z)$$

WA 592(3)

## 8.58 Anger and Weber functions $\mathbf{J}_\nu(z)$ and $\mathbf{E}_\nu(z)$

**8.580** Definitions:

1. The Anger function $\mathbf{J}_\nu(z)$:

$$\mathbf{J}_\nu(z) = \frac{1}{\pi}\int_0^\pi \cos\left(\nu\theta - z\sin\theta\right)\, d\theta$$

WA 336(1), EH II 35(32)

2. The Weber function $\mathbf{E}_\nu(z)$:

$$\mathbf{E}_\nu(z) = \frac{1}{\pi}\int_0^\pi \sin\left(\nu\theta - z\sin\theta\right)\, d\theta$$

WA 336(2), EH II 35(32)

**8.581** Series representations:

1. $$\begin{aligned} \mathbf{J}_\nu(z) = \cos\frac{\nu\pi}{2} \sum_{n=0}^{\infty} \frac{(-1)^n \left(\frac{z}{2}\right)^{2n}}{\Gamma\left(n+1+\frac{1}{2}\nu\right) \Gamma\left(n+1-\frac{1}{2}\nu\right)} \\ + \sin\frac{\nu\pi}{2} \sum_{n=0}^{\infty} \frac{(-1)^n \left(\frac{z}{2}\right)^{2n+1}}{\Gamma\left(n+\frac{3}{2}+\frac{1}{2}\nu\right) \Gamma\left(n+\frac{3}{2}-\frac{1}{2}\nu\right)} \end{aligned}$$

EH II 36(36), WA 337(3)

2. $$\begin{aligned} \mathbf{E}_\nu(z) = \sin\frac{\nu\pi}{2} \sum_{n=0}^{\infty} \frac{(-1)^n \left(\frac{z}{2}\right)^{2n}}{\Gamma\left(n+1+\frac{1}{2}\nu\right) \Gamma\left(n+1-\frac{1}{2}\nu\right)} \\ - \cos\frac{\nu\pi}{2} \sum_{n=0}^{\infty} \frac{(-1)^n \left(\frac{z}{2}\right)^{2n+1}}{\Gamma\left(n+\frac{3}{2}+\frac{1}{2}\nu\right) \Gamma\left(n+\frac{3}{2}-\frac{1}{2}\nu\right)} \end{aligned}$$

EH II 36(37), WA 338(4)

**8.582** Functional relations:

1.$^6$ $$2\mathbf{J}_\nu'(z) = \mathbf{J}_{\nu-1}(z) - \mathbf{J}_{\nu+1}(z)$$ EH II 36(40), WA 340(2)

2.$^6$ $$2\mathbf{E}_\nu'(z) = \mathbf{E}_{\nu-1}(z) - \mathbf{E}_{\nu+1}(z)$$ EH II 36(41), WA 340(6)

3.$^6$ $$\mathbf{J}_{\nu-1}(z) + \mathbf{J}_{\nu+1}(z) = 2\nu z^{-1}\mathbf{J}_\nu(z) - 2(\pi z)^{-1}\sin(\nu\pi)$$ EH II 36(42), WA 340(1)

4.$^6$ $$\mathbf{E}_{\nu-1}(z) + \mathbf{E}_{\nu+1}(z) = 2\nu z^{-1}\mathbf{E}_\nu(z) - 2(\pi z)^{-1}(1 - \cos\nu\pi)$$ EH II 36(43), WA 340(5)
