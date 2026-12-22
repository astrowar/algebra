# Vectors, Vector Operators, and Integral Theorems
**1058** ... **10.812**

**10.812** *Rate of change of flux through a surface.* Let $\mathbf{q}$ be a vector function that may also depend on the time $t$, and $\mathbf{n}$ be the unit outward drawn normal to the surface $S$ that moves with velocity $\mathbf{v}$. Defining the flux of $\mathbf{q}$ through $S$ as

$$ m = \int_S \mathbf{q} \cdot \mathbf{n} dS, $$

then

$$ \frac{Dm}{Dt} = \int_S \left( \frac{\partial \mathbf{q}}{\partial t} + \mathbf{v} \operatorname{div} \mathbf{q} + \operatorname{curl} (\mathbf{q} \times \mathbf{v}) \right) \cdot \mathbf{n} dS. $$ MV 90

**10.813** *Rate of change of the circulation around a given moving curve.* Let $C$ be a closed curve, moving with velocity $\mathbf{v}$, on which is defined a vector field $\mathbf{q}$. Defining the circulation $\zeta$ of $\mathbf{q}$ around $C$ by

$$ \zeta = \int_C \mathbf{q} \cdot d\mathbf{r}, $$

then

$$ \frac{D\zeta}{Dt} = \int_C \left( \frac{\partial \mathbf{q}}{\partial t} + (\operatorname{curl} \mathbf{q}) \times \mathbf{v} \right) \cdot d\mathbf{r}. $$ MV 94
