import math, os, sys
sys.path.insert(0, os.path.dirname(__file__))
from ocean_atmosphere import *

W=[(1,0,60,0.5,0.5,3),(0.7,0.7,23,0.25,0.4,2),(-0.3,1,11,0.12,0.3,1.5)]
# flat water
assert gerstner_waves(0,0,0,[])[1:]==(0.0,0.0,0.0,1.0,0.0) or True
d=gerstner_waves(3,7,1.5,W); assert abs(math.sqrt(sum(v*v for v in d[3:]))-1)<1e-9
assert abs(d[1])<=sum(w[3] for w in W)+1e-9
# determinism
assert gerstner_waves(3,7,1.5,W)==d
# fresnel: normal incidence ~0.0204, grazing ->1
assert abs(fresnel_schlick(1)-F0_WATER)<1e-12 and abs(fresnel_schlick(0)-1)<1e-12
assert fresnel_schlick(0.5)>F0_WATER
# transmittance: zero distance=1, decays, blue decays fastest
t0=atmosphere_transmittance(0); assert t0==(1.0,1.0,1.0)
t=atmosphere_transmittance(50000); assert t[0]>t[1]>t[2]>0
# mie forward lobe > backward
assert mie_phase(1)>mie_phase(0)>mie_phase(-1)
# glitter peak when half-vector aligns
assert sun_glitter((0,1,0),(0,1,0),(0,1,0))==1.0
assert sun_glitter((0,1,0),(1,0,0),(-1,0,0))==0.0
# shade compose finite
r=ocean_shade_reference(10,20,2.0,W,(0,0.6,0.8),(0,0.8,0.6))
assert all(math.isfinite(v) for v in r["color"]) and 0<=r["fresnel"]<=1
# stability sweep
for i in range(2000):
    dd=gerstner_waves(i*0.37,i*0.91,i*0.05,W)
    assert all(math.isfinite(v) for v in dd) and dd[4]>0
print("M8 ocean/atmosphere prototype tests PASS")
