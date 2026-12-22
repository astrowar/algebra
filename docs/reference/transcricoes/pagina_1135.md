# Inequalities for the Characteristic Polynomial
**1086** ... **15**

$$ M^2 = \max \left\{ 1 + |b_j|, |b_n|^2 + 2 \sum_{j=1}^{n-1} |b_j|^2 \right\}. $$

The next group of inequalities are named theorems that apply to the explicit form of the characteristic polynomial $P(\lambda)$. MG 145

**15.712 Parodi's theorem**

The eigenvalues $\lambda$ satisfying $P(\lambda) = 0$ lie in the union of the disks

$$ |z| \le 1, \qquad |z + b_1| \le \sum_{j=1}^{n} |b_j|. $$ MG 143

**15.713 Corollary of Brauer's theorem**

If

$$ |b_1| > 1 + \sum_{j=2}^{n} |b_j|, $$

then one and only one eigenvalue satisfying $P(\lambda) = 0$ lies on the disk

$$ |z + b_1| \le \sum_{j=2}^{n} |b_j|. $$ MG 141

**15.714 Ballieu's theorem**

For any set $\mu = (\mu_1, \mu_2, \dots, \mu_n)$ of positive numbers, let $\mu_0 = 0$ and

$$ M_\mu = \max_{0 \le k \le n-1} \left[ \frac{\mu_k + \mu_n |b_{n-k}|}{\mu_{k+1}} \right]. $$

Then all the eigenvalues satisfying $P(\lambda) = 0$ lie on the disk $\|z\| \le M_\mu$. MG 144

**15.715 Routh-Hurwitz theorem**

Consider the characteristic equation

$$ |\mathbf{I} - \mathbf{A}| = \lambda^n + b_1 \lambda^{n-1} + \cdots + b_{n-1} \lambda + b_n = 0 $$

determining the $n$ eigenvalues $\lambda$ of the real $n \times n$ matrix $\mathbf{A}$. Then the eigenvalues $\lambda$ all have negative real parts if

$$ \Delta_1 > 0, \qquad \Delta_2 > 0, \qquad \dots, \qquad \Delta_n > 0, $$

where

$$ \Delta_k = \begin{vmatrix} b_1 & 1 & 0 & 0 & 0 & 0 & \cdots & 0 \\ b_3 & b_2 & b_1 & 1 & 0 & 0 & \cdots & 0 \\ b_5 & b_4 & b_3 & b_2 & b_1 & 0 & \cdots & 0 \\ \vdots & \vdots & \vdots & \vdots & \vdots & & & \\ b_{2k-1} & b_{2k-2} & b_{2k-3} & b_{2k-4} & b_{2k-5} & b_{2k-6} & \cdots & b_k \end{vmatrix}. $$ GM 230
