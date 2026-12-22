# Jacobian elliptic functions
**623** ... **5.131**

**5.125**

1. $$\int_0^x \Pi\left(x,\alpha^2,k\right)\sin x\,dx$$

$$\begin{aligned}=-\cos x\,\Pi\left(x,\alpha^2,k\right)+\frac{1}{\sqrt{k^2-\alpha^2}}\arctan\left[\sqrt{\frac{k^2-\alpha^2}{1-k^2\sin^2 x}}\sin x\right]\qquad\left[\alpha^2<k^2\right]$$
$$=-\cos x\,\Pi\left(x,\alpha^2,k\right)+\frac{1}{\sqrt{\alpha^2-k^2}}\arctanh\left[\sqrt{\frac{\alpha^2-k^2}{1-k^2\sin^2 x}}\sin x\right]\qquad\left[\alpha^2>k^2\right]\end{aligned}$$

BY (630.13)

2. $$\int_0^x \Pi\left(x,\alpha^2,k\right)\cos x\,dx=\sin x\,\Pi\left(x,\alpha^2,k\right)-f-f_0$$

where

$$f=\frac{1}{2\sqrt{(1-\alpha^2)\left(\alpha^2-k^2\right)}}\arctan\left[\frac{2\left(1-\alpha^2\right)\left(\alpha^2-k^2\right)+\left(1-\alpha^2\sin^2 x\right)\left(2k^2-\alpha^2-\alpha^2 k^2\right)}{2\alpha^2\sqrt{(1-\alpha^2)\left(\alpha^2-k^2\right)}\cos x\sqrt{1-k^2\sin^2 x}}\right]$$
$$\text{for }\left(1-\alpha^2\right)\left(\alpha^2-k^2\right)>0;$$

$$\begin{aligned}=\frac{1}{2\sqrt{\left(\alpha^2-1\right)\left(\alpha^2-k^2\right)}}\ln\left[\frac{2\left(\alpha^2-1\right)\left(\alpha^2-k^2\right)+\left(1-\alpha^2\sin^2 x\right)\left(\alpha^2+\alpha^2 k^2-2k^2\right)}{1-\alpha^2\sin^2 x}\right.\\ \left.+\frac{2\alpha^2\sqrt{\left(\alpha^2-1\right)\left(\alpha^2-k^2\right)}\cos x\sqrt{1-k^2\sin^2 x}}{1-\alpha^2\sin^2 x}\right]\end{aligned}$$

$$\text{for }\left(1-\alpha^2\right)\left(\alpha^2-k^2\right)<0,$$

$f_0$ is the value of $f$ at $x=0$ $\quad$ BY (630.23)

**Integration with respect to the modulus**

**5.126** $$\int F(x,k)k\,dk=E(x,k)-k'^2F(x,k)+\left(\sqrt{1-k^2\sin^2 x}-1\right)\cot x\quad\text{BY (613.01)}$$

**5.127** $$\int E(x,k)k\,dk=\frac{1}{3}\left[(1+k^2)E(x,k)-k'^2F(x,k)+\left(\sqrt{1-k^2\sin^2 x}-1\right)\cot x\right]\quad\text{BY (613.02)}$$

**5.128** $$\int \Pi\left(x,r^2,k\right)k\,dk=\left(k^2-r^2\right)\Pi\left(x,r^2,k\right)-F(x,k)+E(x,k)+\left(\sqrt{1-k^2\sin^2 x}-1\right)\cot x\quad\text{BY (613.03)}$$

**5.13 Jacobian elliptic functions**

**5.131**

1. $$\int \operatorname{sn}^m u\,du=\frac{1}{m+1}\left[\operatorname{sn}^{m+1}u\operatorname{cn}u\operatorname{dn}u+(m+2)\left(1+k^2\right)\int \operatorname{sn}^{m+2}u\,du\right.$$
$$\left.-(m+3)k^2\int \operatorname{sn}^{m+4}u\,du\right]$$

SI 259, PE(567)
