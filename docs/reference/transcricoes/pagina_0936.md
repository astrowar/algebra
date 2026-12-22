# The probability integral, Fresnel integrals and error functions
**887** ... **8.250**

**8.235**

1. $$\lim_{x\to+\infty}\left(x^{\varrho}\operatorname{si}(x)\right)=0,\quad\lim_{x\to+\infty}\left(x^{\varrho}\operatorname{ci}(x)\right)=0$$ $[\varrho<1]$ NT 38(5)
2. $$\lim_{x\to-\infty}\operatorname{si}(x)=-\pi,\quad\lim_{x\to-\infty}\operatorname{ci}(x)=\pm\pi i$$ NT 38(6)

- For integrals of the sine integral and cosine integral, see **6.24–6.26**, **6.781**, **6.782**, and **6.783**.
- For indefinite integrals of the sine integral and cosine integral, see **5.3**.

**8.24 The logarithm integral $\operatorname{li}(x)$**

**8.240**

1. $$\operatorname{li}(x)=\int_0^x\frac{dt}{\ln t}=\operatorname{Ei}(\ln x)$$ $[x<1]$ JA
2. $$\operatorname{li}(x)=\lim_{\varepsilon\to0}\left[\int_0^{1-\varepsilon}\frac{dt}{\ln t}+\int_{1+\varepsilon}^x\frac{dt}{\ln t}\right]=\operatorname{Ei}(\ln x)$$ $[x>1]$ JA
3. $$\operatorname{li}\left\{\exp\left(-xe^{\pm\pi i}\right)\right\}=\operatorname{Ei}\left(-xe^{\pm i\pi}\right)=\operatorname{Ei}(x\mp i0)=\operatorname{Ei}(x)\pm i\pi=\operatorname{li}(e^x)\pm i\pi$$
$[x>0]$ JA, NT 2(6)

**Integral representations**

**8.241**

1. $$\operatorname{li}(x)=\int_{-\infty}^{\ln x}\frac{e^t}{t}\,dt=x\ln\ln\frac{1}{x}-\int_{-\ln x}^{\infty}e^{-t}\ln t\,dt$$ $[x<1]$ LA 281(33)
2. $$\operatorname{li}(x)=x\int_0^1\frac{dt}{\ln x+\ln t}$$ LA 280(22)
$$=\frac{x}{\ln x}+x\int_0^1\frac{dt}{(\ln x+\ln t)^2}$$ LA 280(29)
$$=x\int_1^{\infty}\frac{1}{\ln x-\ln t}\,\frac{dt}{t^2}$$ $[x<1]$ LA 280(30)
3. $$\operatorname{li}(a^x)=\frac{1}{\ln a}\int_{-\infty}^x\frac{a^t}{t}\,dt$$ $[x>0]$

For integrals of the logarithm integral, see **6.21**

**8.25 The probability integral $\Phi(x)$, the Fresnel integrals $S(x)$ and $C(x)$, the error function $\operatorname{erf}(x)$, and the complementary error function $\operatorname{erfc}(x)$**

**8.250** Definition:

1.$^{11}$ $$\Phi(x)=\operatorname{erf}(x)=\frac{2}{\sqrt{\pi}}\int_0^x e^{-t^2}\,dt$$ (called the error function)
2. $$S(x)=\frac{2}{\sqrt{2\pi}}\int_0^x\sin t^2\,dt$$
