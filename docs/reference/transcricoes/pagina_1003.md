# Mathieu Functions
**954** ... **8.653**

**8.653** Analogously, if we replace $z$ with $\frac{\pi}{2}i + z$ in equation **8.630** 1, we get the equation
$$\frac{d^2 y}{dz^2} - (a + 2q \cosh z)\, y = 0.$$
It has the following solutions:
**8.654**
1. $$\operatorname{Ce}_{2n}(z, -q) = (-1)^n \operatorname{Ce}_{2n}\left(\frac{\pi}{2} i + z, q\right)$$ MA
2. $$\operatorname{Ce}_{2n+1}(z, -q) = (-1)^{n+1} i \operatorname{Se}_{2n+1}\left(\tfrac{1}{2}\pi i + z, q\right)$$ MA
3. $$\operatorname{Se}_{2n+1}(z, -q) = (-1)^{n+1} i \operatorname{Ce}_{2n+1}\left(\tfrac{1}{2}\pi i + z, q\right)$$ MA
4. $$\operatorname{Se}_{2n+2}(z, -q) = (-1)^{n+1} \operatorname{Se}_{2n+2}\left(\tfrac{1}{2}\pi i + z, q\right)$$ MA
5. $$\operatorname{Fe}_{2n}(z, -q) = (-1)^n \operatorname{Fe}_{2n}\left(\tfrac{1}{2}\pi i + z, q\right)$$ MA
6.$^{11}$ $$\operatorname{Fe}_{2n+1}(z, -q) = (-1)^{n+1} i \operatorname{Ge}_{2n+1}\left(\tfrac{1}{2}\pi i + z, q\right)$$ MA
7.$^{11}$ $$\operatorname{Ge}_{2n+1}(z, -q) = (-1)^{n+1} i \operatorname{Fe}_{2n+1}\left(\tfrac{1}{2}\pi i + z, q\right)$$ MA
8.$^{11}$ $$\operatorname{Ge}_{2n+2}(z, -q) = (-1)^{n+1} \operatorname{Ge}_{2n+2}\left(\tfrac{1}{2}\pi i + z, q\right)$$ MA

## 8.66 Representation of Mathieu functions as series of Bessel functions

**8.661**
1. $$\operatorname{ce}_{2n}(z, q) = \frac{\operatorname{ce}_{2n}\left(\frac{\pi}{2}, q\right)}{A_0^{(2n)}} \sum_{r=0}^{\infty} (-1)^r A_{2r}^{(2n)} J_{2r}(2k \cos z)$$ MA
$$= \frac{\operatorname{ce}_{2n}(0, q)}{A_0^{(2n)}} \sum_{r=0}^{\infty} (-1)^r A_{2r}^{(2n)} I_{2r}(2k \sin z)$$ MA
2. $$\operatorname{ce}_{2n+1}(z, q) = -\frac{\operatorname{ce}'_{2n+1}\left(\frac{\pi}{2}, q\right)}{k A_1^{(2n+1)}} \sum_{r=0}^{\infty} (-1)^r A_{2r+1}^{(2n+1)} J_{2r+1}(2k \cos z)$$ MA
$$= \frac{\operatorname{ce}_{2n+1}(0, q)}{k A_1 (2n+1)} \cot z \sum_{r=0}^{\infty} (-1)^r (2r+1) A_{2r+1}^{(2n+1)} I_{2r+1}(2k \sin z)$$ MA
3. $$\operatorname{se}_{2n+1}(z, q) = \frac{\operatorname{se}_{2n+1}\left(\frac{\pi}{2}, q\right)}{k B_1^{(2n+1)}} \tan z \sum_{r=0}^{\infty} (-1)^r (2r+1) B_{2r+1}^{(2n+1)} J_{2r+1}(2k \cos z)$$ MA
$$= \frac{\operatorname{se}'_{2n+1}(0, q)}{k B_1^{(2n+1)}} \sum_{r=0}^{\infty} (-1)^r B_{2r+1}^{(2n+1)} I_{2r+1}(2k \sin z)$$ MA
4. $$\operatorname{se}_{2n+2}(z, q) = \frac{-\operatorname{se}'_{2n+2}\left(\frac{\pi}{2}, q\right)}{k^2 B_2^{(2n+2)}} \tan z \sum_{r=0}^{\infty} (-1)^r (2r+2) B_{2r+2}^{(2n+2)} J_{2r+2}(2k \cos z)$$ MA
$$= \frac{\operatorname{se}'_{2n+2}(0, q)}{k^2 B_2^{(2n+2)}} \cot z \sum_{r=0}^{\infty} (-1)^r (2r+2) B_{2r+2}^{(2n+2)} I_{2r+2}(2k \sin z)$$ MA

**8.662**
1. $$\operatorname{fe}_{2n}(z, q) = -\frac{\pi \operatorname{fe}'_{2n}(0, q)}{2 \operatorname{ce}_{2n}\left(\frac{\pi}{2}, q\right)} \sum_{r=0}^{\infty} (-1)^r A_{2r}^{(2n)} \operatorname{Im}\left[J_r\left(k e^{iz}\right) Y_r\left(k e^{-iz}\right)\right]$$ MA
