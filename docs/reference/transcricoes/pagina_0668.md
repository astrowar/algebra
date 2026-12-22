# Indefinite Integrals of Special Functions
**619** ... **5.11**

## 5.1 Elliptic Integrals and Functions

Notation: $k' = \sqrt{1 - k^2}$ (cf. 8.1).

## 5.11 Complete elliptic integrals

**5.111**

1. $$\int \boldsymbol{K}(k) k^{2p+3} \, dk = \frac{1}{(2p+3)^2} \left\{ 4(p+1)^2 \int \boldsymbol{K}(k) k^{2p+1} \, dk + k^{2p+2} \left[ \boldsymbol{E}(k) - (2p+3) \boldsymbol{K}(k) k'^2 \right] \right\}$$
BY (610.04)

2. $$\int \boldsymbol{E}(k) k^{2p+3} \, dk = \frac{1}{4p^2 + 16p + 15} \left\{ 4(p+1)^2 \int \boldsymbol{E}(k) k^{2p+1} \, dk \right.$$
$$\left. - \boldsymbol{E}(k) k^{2p+2} \left[ (2p+3) k'^2 - 2 \right] - k^{2p+2} k'^2 \boldsymbol{K}(k) \right\}$$
BY (611.04)

**5.112**

1. $$\int \boldsymbol{K}(k) \, dk = \frac{\pi k}{2} \left[ 1 + \sum_{j=1}^{\infty} \frac{[(2j)!]^2 k^{2j}}{(2j+1) 2^{4j} (j!)^4} \right]$$
BY (610.00)

2.$^{6}$ $$\int \boldsymbol{E}(k) \, dk = \frac{\pi k}{2} \left[ 1 - \sum_{j=1}^{\infty} \frac{[(2j)!]^2 k^{2j}}{(4j^2 - 1) 2^{4j} (j!)^4} \right]$$
BY (611.00)

3. $$\int \boldsymbol{K}(k) k \, dk = \boldsymbol{E}(k) - k'^2 \boldsymbol{K}(k)$$
BY (610.01)

4. $$\int \boldsymbol{E}(k) k \, dk = \frac{1}{3} \left[ (1+k^2) \boldsymbol{E}(k) - k'^2 \boldsymbol{K}(k) \right]$$
BY (611.01)

5. $$\int \boldsymbol{K}(k) k^3 \, dk = \frac{1}{9} \left[ (4+k^2) \boldsymbol{E}(k) - k'^2 (4+3k^2) \boldsymbol{K}(k) \right]$$
BY (610.02)

619
