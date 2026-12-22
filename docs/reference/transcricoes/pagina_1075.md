# Confluent Hypergeometric Functions
**1026** ... **9.227**

**Asymptotic representations**

**9.227**$^7$ For large values of $|z|$
$$ W_{\lambda,\mu}(z) \sim e^{-z/2} z^{\lambda} \left(1 + \sum_{k=1}^{\infty} \frac{[\mu^2 - (\lambda - \frac{1}{2})^2][\mu^2 - (\lambda - \frac{3}{2})^2] \dots [\mu^2 - (\lambda - k + \frac{1}{2})^2]}{k! z^k} \right) $$
$[|\arg z| \le \pi - \alpha < \pi]$ WH

**9.228** For large values of $|\lambda|$
$$ M_{\lambda,\mu}(z) \sim \frac{1}{\sqrt{\pi}} \Gamma(2\mu+1) \lambda^{-\mu-\frac{1}{2}} z^{1/4} \cos\left(2\sqrt{\lambda z} - \mu\pi - \frac{1}{4}\pi\right) $$ MO 118

**9.229**

1. $$ W_{\lambda,\mu} \sim - \left(\frac{4z}{\lambda}\right)^{1/4} e^{-\lambda + \lambda \ln \lambda} \sin\left(2\sqrt{\lambda z} - \lambda\pi - \frac{\pi}{4}\right) $$ MO 118

2. $$ W_{-\lambda,\mu} \sim \left(\frac{z}{4\lambda}\right)^{1/4} e^{\lambda - \lambda \ln \lambda - 2\sqrt{\lambda z}} $$ MO 118

Formulas **9.228** and **9.229** are applicable for
$|\lambda| \gg 1, \quad |\lambda| \gg |z|, \quad |\lambda| \gg |\mu|, \quad z \ne 0, \quad |\arg \sqrt{z}| < \frac{3\pi}{4}$ and $|\arg \lambda| < \frac{\pi}{2}$. MO 118

**Functional relations**

**9.231**

1. $$ M_{n+\mu+\frac{1}{2},\mu}(z) = \frac{z^{\frac{1}{2}-\mu} e^{\frac{1}{2} z}}{(2\mu+1)(2\mu+2) \dots (2\mu+n)} \frac{d^n}{dz^n} \left(z^{n+2\mu} e^{-z}\right) $$ $[n = 0, 1, 2, \dots;\quad 2\mu \ne -1, -2, -3, \dots]$ MO 117

2. $$ z^{-\frac{1}{2}-\mu} M_{\lambda,\mu}(z) = (-z)^{-\frac{1}{2}-\mu} M_{-\lambda,\mu}(-z) $$ $[2\mu \ne -1, -2, -3, \dots]$ WH

**9.232**

1. $$ W_{\lambda,\mu}(z) = W_{\lambda,-\mu}(z) $$ MO 116

2. $$ W_{-\lambda,\mu}(-z) = \frac{\Gamma(-2\mu)}{\Gamma\left(\frac{1}{2} - \mu + \lambda\right)} M_{-\lambda,\mu}(-z) + \frac{\Gamma(2\mu)}{\Gamma\left(\frac{1}{2} + \mu + \lambda\right)} M_{-\lambda,-\mu}(-z) $$ $[|\arg(-z)| < \frac{3\pi}{2}]$ WH

**9.233**

1. $$ M_{\lambda,\mu}(z) = \frac{\Gamma(2\mu+1)}{\Gamma\left(\mu - \lambda + \frac{1}{2}\right)} e^{i\pi\lambda} W_{-\lambda,\mu}(e^{i\pi} z) + \frac{\Gamma(2\mu+1)}{\Gamma\left(\mu + \lambda + \frac{1}{2}\right)} \exp\left[i\pi\left(\lambda - \mu - \frac{1}{2}\right)\right] W_{\lambda,\mu}(z) $$ $[-\frac{3}{2}\pi < \arg z < \frac{1}{2}\pi;\quad 2\mu \ne -1, -2, \dots]$ MO 117

2. $$ M_{\lambda,\mu}(z) = \frac{\Gamma(2\mu+1)}{\Gamma\left(\mu - \lambda + \frac{1}{2}\right)} e^{-i\pi\lambda} W_{-\lambda,\mu}(e^{-i\pi} z) + \frac{\Gamma(2\mu+1)}{\Gamma\left(\mu + \lambda + \frac{1}{2}\right)} \exp\left[-i\pi\left(\lambda - \mu - \frac{1}{2}\right)\right] W_{\lambda,\mu}(z) $$ $[-\frac{1}{2}\pi < \arg z < \frac{3}{2}\pi;\quad 2\mu \ne -1, -2, \dots]$ MO 117
