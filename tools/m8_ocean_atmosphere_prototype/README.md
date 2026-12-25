# M8 Ocean + Atmosphere Prototype (isolated, NOT mainline)
CPU reference math extending `tools/m8_sky_prototype`: Gerstner
wave sum with analytic normals, Schlick Fresnel (water IOR
1.333), Beer-Lambert atmosphere transmittance (Rayleigh+Mie),
Henyey-Greenstein phase, sun-glitter lobe, composed shade
reference. Intended as shader-parity contract source.
Status: IMPLEMENTED (prototype), tests PASS on VM.
NOT VERIFIED: measured radiance, FFT spectrum, GPU, Windows.
Admission to mainline M8 requires GPT adjudication.
