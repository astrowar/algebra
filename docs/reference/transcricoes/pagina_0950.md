# The incomplete gamma function
**901** ... **8.356**

2. $$\Gamma(\alpha,x)=\Gamma(\alpha)-\sum_{n=0}^{\infty}\frac{(-1)^{n}x^{\alpha+n}}{n!(\alpha+n)}\qquad[\alpha\neq0,-1,-2,\ldots]$$
EH II 135(5), LE 340(2)

3. $$\begin{aligned}\Gamma(\alpha,x)-\Gamma(\alpha,x+y)&=\gamma(\alpha,x+y)-\gamma(\alpha,x)\\&=e^{-x}x^{\alpha-1}\sum_{k=0}^{\infty}\frac{(-1)^{k}\left[1-e^{-y}e_{k}(y)\right]\Gamma(1-\alpha+k)}{x^{k}\,\Gamma(1-\alpha)}\\e_{k}(x)&=\sum_{m=0}^{k}\frac{x^{m}}{m!}\qquad[\,|y|<|x|]\end{aligned}$$
EH II 139(2)

4. $$\gamma(\alpha,x)=\Gamma(\alpha)e^{-x}x^{\frac{1}{2}\alpha}\sum_{n=0}^{\infty}x^{\frac{1}{2}n}\,I_{n+\alpha}\left(2\sqrt{x}\right)\,\sum_{m=0}^{n}\frac{(-1)^{m}}{m!}\qquad[x\neq0,\quad\alpha\neq0,\quad-1,-2,\ldots]$$
EH II 139(3)

5. $$\Gamma(\alpha,x)=e^{-x}x^{\alpha}\sum_{n=0}^{\infty}\frac{L_{n}^{\alpha}(x)}{n+1}\qquad[x>0]$$
EH II 140(5)

**8.355** $$\begin{aligned}\Gamma(\alpha,x)\gamma(\alpha,y)&=e^{-x-y}(xy)^{\alpha}\sum_{n=0}^{\infty}\frac{n!\,\Gamma(\alpha)}{(n+1)\Gamma(\alpha+n+1)}\,L_{n}^{\alpha}(x)\,L_{n}^{\alpha}(y)\\[y>0,\quad x\geq y,\quad \alpha\neq0,-1,\ldots]\end{aligned}$$
EH II 139(4)

**8.356** Functional relations:

1.$^{11}$ $$\gamma(\alpha+1,x)=\alpha\,\gamma(\alpha,x)-x^{\alpha}e^{-x}$$
EH II 134(2)

2. $$\Gamma(\alpha+1,x)=\alpha\,\Gamma(\alpha,x)+x^{\alpha}e^{-x}$$
EH II 134(3)

3. $$\Gamma(\alpha,x)+\gamma(\alpha,x)=\Gamma(\alpha)$$
EH II 134(1)

4. $$\frac{d\gamma(\alpha,x)}{dx}=-\frac{d\Gamma(\alpha,x)}{dx}=x^{\alpha-1}e^{-x}$$
EH II 135(8)

5. $$\frac{\Gamma(\alpha+n,x)}{\Gamma(\alpha+n)}=\frac{\Gamma(\alpha,x)}{\Gamma(\alpha)}+e^{-x}\sum_{s=0}^{n-1}\frac{x^{\alpha+s}}{\Gamma(\alpha+s+1)}$$
NH 4(3)

6.$^{11}$ $$\Gamma(\alpha)\Gamma(\alpha+n,x)-\Gamma(\alpha+n)\Gamma(\alpha,x)=\Gamma(\alpha+n)\gamma(\alpha,x)-\Gamma(\alpha)\gamma(\alpha+n,x)$$
NH 5

7.* $$\begin{aligned}\Gamma(a+k,x)&=(a+k-1)\,\Gamma(a+k-1,x)+x^{a+k-1}e^{-x}\\&=\frac{1}{a+k}\left[\Gamma(a+k+1,x)-x^{a+k}e^{-x}\right]\end{aligned}$$

8.* $$\begin{aligned}\Gamma(a-k,x)&=(a-k-1)\,\Gamma(a-k-1,x)+x^{a-k-1}e^{-x}\\&=\frac{1}{a-k}\left[\Gamma(a-k+1,x)-x^{a-k}e^{-x}\right]\end{aligned}$$

9.* $$\begin{aligned}\gamma(a+k,x)&=(a+k-1)\,\gamma(a+k-1,x)-x^{a+k-1}e^{-x}\\&=\frac{1}{a+k}\left[\Gamma(a+k+1,x)+x^{a+k}e^{-x}\right]\end{aligned}$$
