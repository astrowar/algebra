# Lommel functions
**947** ... **8.579**

**8.576** Asymptotic expansion of $S_{\mu,\nu}(z)$.

In the case in which $\mu\pm\nu$ is not a positive odd integer, $S_{\mu,\nu}(z)$ has the following asymptotic expansion:

$$S_{\mu,\nu}(z) \sim z^{\mu-1} \sum_{m=0}^{\infty} (-1)^m \left(\frac{1-\mu+\nu}{2}\right)_m \left(\frac{1-\mu-\nu}{2}\right)_m \left(\frac{z}{2}\right)^{-2m}$$

$$[|z| \to \infty, \quad |\arg z| < \pi]$$ WA 347, 352

The series terminates and is equal to $S_{\mu,\nu}(z)$ when $\mu \pm \nu$ is a positive odd integer.

**8.577** Lommel functions satisfy the following differential equation:

$$z^2 w'' + z w' + \left(z^2 - \nu^2\right) w = z^{\mu+1}$$ WA 377(1), EH II 40(68)

**8.578** Lommel functions of two variables $U_\nu(w,z)$ and $V_\nu(w,z)$:

**Definition**

1. $$U_\nu(w,z) = \sum_{m=0}^{\infty} (-1)^m \left(\frac{w}{z}\right)^{\nu+2m} J_{\nu+2m}(z)$$ EH II 42(87), WA 591(5)

2. $$V_\nu(w,z) = \cos\left[\frac{1}{2}\left(w + \frac{z^2}{w} + \nu\pi\right)\right] + U_{-\nu+2}(w,z)$$ EH II 42(88), WA 591(6)

Particular values:

3. $$U_0(z,z) = V_0(z,z) = \frac{1}{2}\left\{J_0(z) + \cos z\right\}$$ WA 591(9)

4. $$U_1(z,z) = -V_1(z,z) = \frac{1}{2}\sin z$$ WA 591(10)

5. $$U_{2n}(z,z) = \frac{(-1)^n}{2}\left\{\cos z - \sum_{m=0}^{n-1} (-1)^m \varepsilon_{2m} J_{2m}(z)\right\}$$

$$[n \geq 1], \quad \varepsilon_m = \begin{cases} 2, & m > 0, \\ 1, & m = 0 \end{cases}$$ WA 591(11)

6. $$U_{2n+1}(z,z) = \frac{(-1)^n}{2}\left\{\sin z - \sum_{m=0}^{n-1} (-1)^m \varepsilon_{2m+1} J_{2m+1}(z)\right\}$$

$$[n \geq 0], \quad \varepsilon_m = \begin{cases} 2, & m > 0, \\ 1, & m = 0 \end{cases}$$ WA 591(12)

7. $$V_n(w,z) = (-1)^n U_n\left(\frac{z^2}{w}, z\right)$$

8. $$U_\nu(w,0) = \frac{\left(\frac{w}{2}\right)^{1/2}}{\Gamma(\nu-1)} S_{\nu-\frac{3}{2},\frac{1}{2}}\left(\frac{w}{2}\right)$$ WA 593(9)

9. $$V_{-\nu+2}(w,0) = \frac{\left(\frac{w}{2}\right)^{1/2}}{\Gamma(\nu-1)} S_{\nu-\frac{3}{2},\frac{1}{2}}\left(\frac{w}{2}\right)$$ WA 593(10)

**8.579** Functional relations:

1. $$2\frac{\partial}{\partial w} U_\nu(w,z) = U_{\nu-1}(w,z) + \left(\frac{z}{w}\right)^2 U_{\nu+1}(w,z)$$ WA 593(2)

2. $$2\frac{\partial}{\partial w} V_\nu(w,z) = V_{\nu+1}(w,z) + \left(\frac{z}{w}\right)^2 V_{\nu-1}(w,z)$$ WA 593(4)

3. The function $U_\nu(w,z)$ is a particular solution of the differential equation
