# Change of the order of integration and change of variables
**609** ... **4.613**

**4.613**

1. $$\begin{aligned} \int_0^\alpha dx \int_0^{\beta/(\beta+x)} f(x,y)\, dy &= \int_0^{\beta/(\beta+\alpha)} dy \int_0^\alpha f(x,y)\, dx \\ &\quad + \int_{\beta/(\beta+\alpha)}^1 dy \int_0^{\beta(1-y)/y} f(x,y)\, dx \end{aligned}$$

2. $$\begin{aligned} \int_0^\alpha dx \int_{\beta x}^{\delta-\gamma x} f(x,y)\, dy &= \int_0^{\alpha\beta} dy \int_0^{y/\beta} f(x,y)\, dx \\ &\quad + \int_{\alpha\beta}^\delta dy \int_0^{(\delta-y)/\gamma} f(x,y)\, dx \end{aligned}$$

$$\left[\alpha = \frac{\delta}{\beta+\gamma}, \quad \alpha > 0, \quad \beta > 0, \quad \gamma > 0\right]$$

3. $$\begin{aligned} \int_0^{2\alpha} dx \int_{x^2/4\alpha}^{3\alpha-x} f(x,y)\, dy &= \int_0^\alpha dy \int_0^{2\sqrt{\alpha y}} f(x,y)\, dx \\ &\quad + \int_\alpha^{3\alpha} dy \int_0^{3\alpha-y} f(x,y)\, dx \end{aligned}$$

4. $$\begin{aligned} \int_0^R dx \int_{\sqrt{R^2-x^2}}^{x+2R} f(x,y)\, dy &= \int_0^R dy \int_{\sqrt{R^2-y^2}}^R f(x,y)\, dx \\ &\quad + \int_R^{2R} dy \int_0^R f(x,y)\, dx \\ &\quad + \int_{2R}^{3R} dy \int_{y-2R}^R f(x,y)\, dx \end{aligned}$$
