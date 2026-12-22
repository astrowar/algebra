# Elliptic Integrals and Functions
**864** ... **8.126**

**8.126** In particular,

1. $$\boldsymbol{K}\left(\frac{1-k'}{1+k'}\right) = \frac{1+k'}{2}\,\boldsymbol{K}(k)$$ MO 130

2. $$\boldsymbol{E}\left(\frac{1-k'}{1+k'}\right) = \frac{1}{1+k'}\left[\boldsymbol{E}(k) + k'\boldsymbol{K}(k)\right]$$ MO 130

3. $$\boldsymbol{K}\left(\frac{2\sqrt{k}}{1+k}\right) = (1+k)\,\boldsymbol{K}(k)$$ MO 130

4. $$\boldsymbol{E}\left(\frac{2\sqrt{k}}{1+k}\right) = \frac{1}{1+k}\left[2\boldsymbol{E}(k) - k'^2\boldsymbol{K}(k)\right]$$ MO 130

**8.127**$^{11}$

| $k_1$ | $\sin\varphi_1$ | $\cos\varphi_1$ | $F\left(\varphi_1, k_1\right)$ | $E\left(\varphi_1, k_1\right)$ |
|---|---|---|---|---|
| $i\frac{k}{k'}$ | $k'\frac{\sin\varphi}{\Delta\varphi}$ | $\frac{\cos\varphi}{\Delta\varphi}$ | $k'F(\varphi, k)$ | $\frac{1}{k'}\left[E(\varphi, k) - \frac{k^2\sin\varphi\cos\varphi}{\Delta\varphi}\right]$ |
| $k'$ | $-i\tan\varphi$ | $\sec\varphi$ | $-iF(\varphi, k)$ | $ia\left[E(\varphi, k) - F(\varphi, k) - \Delta\varphi\tan\varphi\right]$ |
| $\frac{1}{k}$ | $k\sin\varphi$ | $\Delta\varphi$ | $kF(\varphi, k)$ | $\frac{1}{k}\left[E(\varphi, k) - k'^2 F(\varphi, k)\right]$ |
| $\frac{1}{k'}$ | $-ik'\tan\varphi$ | $\frac{\Delta\varphi}{\cos\varphi}$ | $-ik'F(\varphi, k)$ | $\frac{i}{k'}\left[E(\varphi, k) - k'^2 F(\varphi, k) - \Delta\varphi\tan\varphi\right]$ |
| $\frac{k'}{ik}$ | $\frac{-ik\sin\varphi}{\Delta\varphi}$ | $\frac{1}{\Delta\varphi}$ | $-ikF(\varphi, k)$ | $\frac{i}{k}\left[E(\varphi, k) - F(\varphi, k) - \frac{k^2\sin\varphi\cos\varphi}{\Delta\varphi}\right]$ |

(see **8.111** 1) MO 131

**8.128** In particular,

1. $$\boldsymbol{K}\left(i\frac{k}{k'}\right) = k'\boldsymbol{K}(k)$$ $\quad[\operatorname{Im}(k) < 0]$ MO 130

2. $$\boldsymbol{K}\left(i\frac{k}{k'}\right) = k'\left[\boldsymbol{K}'(k') - i\boldsymbol{K}(k)\right]$$ $\quad[\operatorname{Im}(k) < 0]$ MO 130

3. $$\boldsymbol{K}\left(\frac{1}{k}\right) = k\left[\boldsymbol{K}(k) + i\boldsymbol{K}'(k)\right]$$ $\quad[\operatorname{Im}(k) < 0]$ MO 130

For integrals of elliptic integrals, see **6.11**–**6.15**. For indefinite integrals of complete elliptic integrals, see **5.11**.

**8.129** Special values:

1. $$\boldsymbol{K}\left(\sin\frac{\pi}{4}\right) = \boldsymbol{K}\left(\frac{\sqrt{2}}{2}\right) = \boldsymbol{K}'\left(\frac{\sqrt{2}}{2}\right) = \sqrt{2}\int_0^1 \frac{dt}{\sqrt{1-t^4}} = \frac{1}{4\sqrt{\pi}}\left[\Gamma\left(\frac{1}{4}\right)\right]^2$$ MO 130

2. $$\boldsymbol{K}'\left(\sqrt{2}-1\right) = \sqrt{2}\,\boldsymbol{K}\left(\sqrt{2}-1\right)$$ MO 130
