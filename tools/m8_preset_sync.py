#!/usr/bin/env python3
"""M8 promo preset single-source check (2026-12-25, 4th cut).

Preset JSON m8_sunset_promo_20261225 is the authority.
Checked against it, item by item, drift named:
  1. tools/tri_backend_gen_v2.py composition params
     (sun elev/az, coverage, slab lo/hi, march/light steps)
  2. generated beach video shader constants
     (docs/reports/beach-video-20261225/beach_scene_opengl.frag:
      SUN_DIR, COVERAGE, SLAB_LO/HI, MARCH/LIGHT_STEPS)
  3. native Metal app constants
     (native/macos-beach-loop/Sources/Shader.metal SUN_DIR /
      COVERAGE / SLAB_LO/HI, main.swift top-quality steps)

With --preset-v2, additionally checks the v2 look
parameters (cloud contrast/ambient/AO/haze, shallow
water, rock height radii; sixth cut) in
tools/tri_backend_gen_v2.py against
docs/reports/m8-m11-advance6-20261225/
m8_sunset_preset_v2.json (superseded by v3; drift
against current sources is expected and reported).
With --preset-v3, checks the v3 look (seventh cut:
cloud shape threshold/slope, Worley billow remap and
coeffs, centred erosion, bottom-heavy height profile,
gamma, ambient/AO/base-dark/haze/sun-tint/direct/alpha,
shallow water, rock centres/radii) in BOTH
tools/tri_backend_gen_v2.py and native Metal
Shader.metal against docs/reports/
m8-m11-advance7-20261225/m8_sunset_preset_v3.json.
With --preset-v5, checks the v5 look (ninth cut:
lower-edge cream pressed further, billow/erosion detail
frequencies up; new fields cloud_billow_freq/_y,
cloud_billow2_freq_mult, cloud_erosion_freq/_y, defaulted
to the pre-v5 literals 0.0026/0.0042/2.7/0.016/0.024
when checking v3/v4 so their drift vs current sources
is named by value) in BOTH sources against
docs/reports/m8-m11-advance9-20261225/
m8_sunset_preset_v5.json; sky/cirrus checks apply to
look_ver>=4.
With --preset-v191, checks the v191 look (one-hundred-
ninety-fifth cut C group, preview v193: bright fringe
cloud_thin_center 1.470->1.475, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.21->3.23,
sea_glitter_strength 0.0000000000000000000000000000000000048148248609680896326400277606378879345638300719656399451196193695068359375->0.00000000000000000000000000000000000240741243048404481632001388031894396728191503598281997255980968475341796875,
wide 0.00000000000000000000000000000000000048148248609680896326400277606378879345638300719656399451196193695068359375->0.000000000000000000000000000000000000240741243048404481632001388031894396728191503598281997255980968475341796875; band span
held 1.24; metrics in advance195 m8_v193_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance195-20261228/m8_sunset_preset_v191.json.
With --preset-v190, checks the v190 look (one-hundred-
ninety-fourth cut C group, preview v192: bright fringe
cloud_thin_center 1.465->1.470, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.19->3.21,
sea_glitter_strength 0.000000000000000000000000000000000009629649721936179265280055521275775869127660143931279890239238739013671875->0.0000000000000000000000000000000000048148248609680896326400277606378879345638300719656399451196193695068359375,
wide 0.0000000000000000000000000000000000009629649721936179265280055521275775869127660143931279890239238739013671875->0.00000000000000000000000000000000000048148248609680896326400277606378879345638300719656399451196193695068359375; band span
held 1.24; metrics in advance194 m8_v192_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance194-20261228/m8_sunset_preset_v190.json.
With --preset-v189, checks the v189 look (one-hundred-
ninety-third cut C group, preview v191: bright fringe
cloud_thin_center 1.460->1.465, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.17->3.19,
sea_glitter_strength 0.00000000000000000000000000000000001925929944387235853056011104255155173825532028786255978047847747802734375->0.000000000000000000000000000000000009629649721936179265280055521275775869127660143931279890239238739013671875,
wide 0.000000000000000000000000000000000001925929944387235853056011104255155173825532028786255978047847747802734375->0.0000000000000000000000000000000000009629649721936179265280055521275775869127660143931279890239238739013671875; band span
held 1.24; metrics in advance193 m8_v191_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance193-20261228/m8_sunset_preset_v189.json.
With --preset-v188, checks the v188 look (one-hundred-
ninety-second cut C group, preview v190: bright fringe
cloud_thin_center 1.455->1.460, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.15->3.17,
sea_glitter_strength 0.0000000000000000000000000000000000385185988877447170611202220851031034765106405757251195609569549560546875->0.00000000000000000000000000000000001925929944387235853056011104255155173825532028786255978047847747802734375,
wide 0.00000000000000000000000000000000000385185988877447170611202220851031034765106405757251195609569549560546875->0.000000000000000000000000000000000001925929944387235853056011104255155173825532028786255978047847747802734375; band span
held 1.24; metrics in advance192 m8_v190_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance192-20261228/m8_sunset_preset_v188.json.
With --preset-v187, checks the v187 look (one-hundred-
ninety-first cut C group, preview v189: bright fringe
cloud_thin_center 1.450->1.455, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.13->3.15,
sea_glitter_strength 0.000000000000000000000000000000000077037197775489434122240444170206206953021281151450239121913909912109375->0.0000000000000000000000000000000000385185988877447170611202220851031034765106405757251195609569549560546875,
wide 0.0000000000000000000000000000000000077037197775489434122240444170206206953021281151450239121913909912109375->0.00000000000000000000000000000000000385185988877447170611202220851031034765106405757251195609569549560546875; band span
held 1.24; metrics in advance191 m8_v189_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance191-20261228/m8_sunset_preset_v187.json.
With --preset-v186, checks the v186 look (one-hundred-
ninetieth cut C group, preview v188: bright fringe
cloud_thin_center 1.445->1.450, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.11->3.13,
sea_glitter_strength 0.00000000000000000000000000000000015407439555097886824448088834041241390604256230290047824382781982421875->0.000000000000000000000000000000000077037197775489434122240444170206206953021281151450239121913909912109375,
wide 0.000000000000000000000000000000000015407439555097886824448088834041241390604256230290047824382781982421875->0.0000000000000000000000000000000000077037197775489434122240444170206206953021281151450239121913909912109375; band span
held 1.24; metrics in advance190 m8_v188_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance190-20261228/m8_sunset_preset_v186.json.
With --preset-v185, checks the v185 look (one-hundred-
eighty-ninth cut C group, preview v187: bright fringe
cloud_thin_center 1.440->1.445, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.09->3.11,
sea_glitter_strength 0.0000000000000000000000000000000003081487911019577364889617766808248278120851246058009564876556396484375->0.00000000000000000000000000000000015407439555097886824448088834041241390604256230290047824382781982421875,
wide 0.00000000000000000000000000000000003081487911019577364889617766808248278120851246058009564876556396484375->0.000000000000000000000000000000000015407439555097886824448088834041241390604256230290047824382781982421875; band span
held 1.24; metrics in advance189 m8_v187_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance189-20261228/m8_sunset_preset_v185.json.
With --preset-v184, checks the v184 look (one-hundred-
eighty-eighth cut C group, preview v186: bright fringe
cloud_thin_center 1.435->1.440, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.07->3.09,
sea_glitter_strength 0.000000000000000000000000000000000616297582203915472977923553361649655624170249211601912975311279296875->0.0000000000000000000000000000000003081487911019577364889617766808248278120851246058009564876556396484375,
wide 0.0000000000000000000000000000000000616297582203915472977923553361649655624170249211601912975311279296875->0.00000000000000000000000000000000003081487911019577364889617766808248278120851246058009564876556396484375; band span
held 1.24; metrics in advance188 m8_v186_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance188-20261228/m8_sunset_preset_v184.json.
With --preset-v183, checks the v183 look (one-hundred-
eighty-seventh cut C group, preview v185: bright fringe
cloud_thin_center 1.430->1.435, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.05->3.07,
sea_glitter_strength 0.00000000000000000000000000000000123259516440783094595584710672329931124834049842320382595062255859375->0.000000000000000000000000000000000616297582203915472977923553361649655624170249211601912975311279296875,
wide 0.000000000000000000000000000000000123259516440783094595584710672329931124834049842320382595062255859375->0.0000000000000000000000000000000000616297582203915472977923553361649655624170249211601912975311279296875; band span
held 1.24; metrics in advance187 m8_v185_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance187-20261228/m8_sunset_preset_v183.json.
With --preset-v182, checks the v182 look (one-hundred-
eighty-sixth cut C group, preview v184: bright fringe
cloud_thin_center 1.425->1.430, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.03->3.05,
sea_glitter_strength 0.0000000000000000000000000000000024651903288156618919116942134465986224966809968464076519012451171875->0.00000000000000000000000000000000123259516440783094595584710672329931124834049842320382595062255859375,
wide 0.00000000000000000000000000000000024651903288156618919116942134465986224966809968464076519012451171875->0.000000000000000000000000000000000123259516440783094595584710672329931124834049842320382595062255859375; band span
held 1.24; metrics in advance186 m8_v184_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance186-20261228/m8_sunset_preset_v182.json.
With --preset-v181, checks the v181 look (one-hundred-
eighty-fifth cut C group, preview v183: bright fringe
cloud_thin_center 1.420->1.425, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 3.01->3.03,
sea_glitter_strength 0.000000000000000000000000000000004930380657631323783823388426893197244993361993692815303802490234375->0.0000000000000000000000000000000024651903288156618919116942134465986224966809968464076519012451171875,
wide 0.0000000000000000000000000000000004930380657631323783823388426893197244993361993692815303802490234375->0.00000000000000000000000000000000024651903288156618919116942134465986224966809968464076519012451171875; band span
held 1.24; metrics in advance185 m8_v183_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance185-20261228/m8_sunset_preset_v181.json.
With --preset-v180, checks the v180 look (one-hundred-
eighty-fourth cut C group, preview v182: bright fringe
cloud_thin_center 1.415->1.420, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.99->3.01,
sea_glitter_strength 0.00000000000000000000000000000000986076131526264756764677685378639448998672398738563060760498046875->0.000000000000000000000000000000004930380657631323783823388426893197244993361993692815303802490234375,
wide 0.000000000000000000000000000000000986076131526264756764677685378639448998672398738563060760498046875->0.0000000000000000000000000000000004930380657631323783823388426893197244993361993692815303802490234375; band span
held 1.24; metrics in advance184 m8_v182_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance184-20261228/m8_sunset_preset_v180.json.
With --preset-v179, checks the v179 look (one-hundred-
eighty-third cut C group, preview v181: bright fringe
cloud_thin_center 1.410->1.415, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.97->2.99,
sea_glitter_strength 0.0000000000000000000000000000000197215226305252951352935537075727889799734479747712612152099609375->0.00000000000000000000000000000000986076131526264756764677685378639448998672398738563060760498046875,
wide 0.00000000000000000000000000000000197215226305252951352935537075727889799734479747712612152099609375->0.000000000000000000000000000000000986076131526264756764677685378639448998672398738563060760498046875; band span
held 1.24; metrics in advance183 m8_v181_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance183-20261228/m8_sunset_preset_v179.json.
With --preset-v178, checks the v178 look (one-hundred-
eighty-second cut C group, preview v180: bright fringe
cloud_thin_center 1.405->1.410, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.95->2.97,
sea_glitter_strength 0.000000000000000000000000000000039443045261050590270587107415145577959946895949542522430419921875->0.0000000000000000000000000000000197215226305252951352935537075727889799734479747712612152099609375,
wide 0.0000000000000000000000000000000039443045261050590270587107415145577959946895949542522430419921875->0.00000000000000000000000000000000197215226305252951352935537075727889799734479747712612152099609375; band span
held 1.24; metrics in advance182 m8_v180_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance182-20261228/m8_sunset_preset_v178.json.
With --preset-v177, checks the v177 look (one-hundred-
eighty-first cut C group, preview v179: bright fringe
cloud_thin_center 1.400->1.405, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.93->2.95,
sea_glitter_strength 0.00000000000000000000000000000007888609052210118054117421483029115591989379189908504486083984375->0.000000000000000000000000000000039443045261050590270587107415145577959946895949542522430419921875,
wide 0.000000000000000000000000000000007888609052210118054117421483029115591989379189908504486083984375->0.0000000000000000000000000000000039443045261050590270587107415145577959946895949542522430419921875; band span
held 1.24; metrics in advance181 m8_v179_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance181-20261228/m8_sunset_preset_v177.json.
With --preset-v176, checks the v176 look (one-hundred-
eightieth cut C group, preview v178: bright fringe
cloud_thin_center 1.395->1.400, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.91->2.93,
sea_glitter_strength 0.0000000000000000000000000000001577721810442023610823484296605823118397875837981700897216796875->0.00000000000000000000000000000007888609052210118054117421483029115591989379189908504486083984375,
wide 0.00000000000000000000000000000001577721810442023610823484296605823118397875837981700897216796875->0.000000000000000000000000000000007888609052210118054117421483029115591989379189908504486083984375; band span
held 1.24; metrics in advance180 m8_v178_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance180-20261228/m8_sunset_preset_v176.json.
With --preset-v175, checks the v175 look (one-hundred-
seventy-ninth cut C group, preview v177: bright fringe
cloud_thin_center 1.390->1.395, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.89->2.91,
sea_glitter_strength 0.000000000000000000000000000000315544362088404722164696859321164623679575167596340179443359375->0.0000000000000000000000000000001577721810442023610823484296605823118397875837981700897216796875,
wide 0.0000000000000000000000000000000315544362088404722164696859321164623679575167596340179443359375->0.00000000000000000000000000000001577721810442023610823484296605823118397875837981700897216796875; band span
held 1.24; metrics in advance179 m8_v177_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance179-20261228/m8_sunset_preset_v175.json.
With --preset-v174, checks the v174 look (one-hundred-
seventy-eighth cut C group, preview v176: bright fringe
cloud_thin_center 1.385->1.390, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.87->2.89,
sea_glitter_strength 0.00000000000000000000000000000063108872417680944432939371864232924735915033519268035888671875->0.000000000000000000000000000000315544362088404722164696859321164623679575167596340179443359375,
wide 0.000000000000000000000000000000063108872417680944432939371864232924735915033519268035888671875->0.0000000000000000000000000000000315544362088404722164696859321164623679575167596340179443359375; band span
held 1.24; metrics in advance178 m8_v176_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance178-20261228/m8_sunset_preset_v174.json.
With --preset-v173, checks the v173 look (one-hundred-
seventy-seventh cut C group, preview v175: bright fringe
cloud_thin_center 1.380->1.385, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.85->2.87,
sea_glitter_strength 0.0000000000000000000000000000012621774483536188886587874372846584947183006703853607177734375->0.00000000000000000000000000000063108872417680944432939371864232924735915033519268035888671875,
wide 0.00000000000000000000000000000012621774483536188886587874372846584947183006703853607177734375->0.000000000000000000000000000000063108872417680944432939371864232924735915033519268035888671875; band span
held 1.24; metrics in advance177 m8_v175_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance177-20261227/m8_sunset_preset_v173.json.
With --preset-v172, checks the v172 look (one-hundred-
seventy-sixth cut C group, preview v174: bright fringe
cloud_thin_center 1.375->1.380, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.83->2.85,
sea_glitter_strength 0.000000000000000000000000000002524354896707237777317574874569316989436601340770721435546875->0.0000000000000000000000000000012621774483536188886587874372846584947183006703853607177734375,
wide 0.0000000000000000000000000000002524354896707237777317574874569316989436601340770721435546875->0.00000000000000000000000000000012621774483536188886587874372846584947183006703853607177734375; band span
held 1.24; metrics in advance176 m8_v174_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance176-20261227/m8_sunset_preset_v172.json.
With --preset-v171, checks the v171 look (one-hundred-
seventy-fifth cut C group, preview v173: bright fringe
cloud_thin_center 1.370->1.375, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.81->2.83,
sea_glitter_strength 0.00000000000000000000000000000504870979341447555463514974913863397887320268154144287109375->0.000000000000000000000000000002524354896707237777317574874569316989436601340770721435546875,
wide 0.000000000000000000000000000000504870979341447555463514974913863397887320268154144287109375->0.0000000000000000000000000000002524354896707237777317574874569316989436601340770721435546875; band span
held 1.24; metrics in advance175 m8_v173_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance175-20261227/m8_sunset_preset_v171.json.
With --preset-v170, checks the v170 look (one-hundred-
seventy-fourth cut C group, preview v172: bright fringe
cloud_thin_center 1.365->1.370, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.79->2.81,
sea_glitter_strength 0.0000000000000000000000000000100974195868289511092702994982772679577464053630828857421875->0.00000000000000000000000000000504870979341447555463514974913863397887320268154144287109375,
wide 0.00000000000000000000000000000100974195868289511092702994982772679577464053630828857421875->0.000000000000000000000000000000504870979341447555463514974913863397887320268154144287109375; band span
held 1.24; metrics in advance174 m8_v172_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance174-20261227/m8_sunset_preset_v170.json.
With --preset-v169, checks the v169 look (one-hundred-
seventy-third cut C group, preview v171: bright fringe
cloud_thin_center 1.360->1.365, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.77->2.79,
sea_glitter_strength 0.000000000000000000000000000020194839173657902218540598996554535915492810726165771484375->0.0000000000000000000000000000100974195868289511092702994982772679577464053630828857421875,
wide 0.0000000000000000000000000000020194839173657902218540598996554535915492810726165771484375->0.00000000000000000000000000000100974195868289511092702994982772679577464053630828857421875; band span
held 1.24; metrics in advance173 m8_v171_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance173-20261227/m8_sunset_preset_v169.json.
With --preset-v168, checks the v168 look (one-hundred-
seventy-second cut C group, preview v170: bright fringe
cloud_thin_center 1.355->1.360, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.75->2.77,
sea_glitter_strength 0.00000000000000000000000000004038967834731580443708119799310907183098562145233154296875->0.000000000000000000000000000020194839173657902218540598996554535915492810726165771484375,
wide 0.000000000000000000000000000004038967834731580443708119799310907183098562145233154296875->0.0000000000000000000000000000020194839173657902218540598996554535915492810726165771484375; band span
held 1.24; metrics in advance172 m8_v170_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance172-20261227/m8_sunset_preset_v168.json.
With --preset-v167, checks the v167 look (one-hundred-
seventy-first cut C group, preview v169: bright fringe
cloud_thin_center 1.350->1.355, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.73->2.75,
sea_glitter_strength 0.0000000000000000000000000000807793566946316088741623959862181436619712429046630859375->0.00000000000000000000000000004038967834731580443708119799310907183098562145233154296875,
wide 0.00000000000000000000000000000807793566946316088741623959862181436619712429046630859375->0.000000000000000000000000000004038967834731580443708119799310907183098562145233154296875; band span
held 1.24; metrics in advance171 m8_v169_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance171-20261227/m8_sunset_preset_v167.json.
With --preset-v166, checks the v166 look (one-hundred-
seventieth cut C group, preview v168: bright fringe
cloud_thin_center 1.345->1.350, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.71->2.73,
sea_glitter_strength 0.000000000000000000000000000161558713389263217748324791972436287323942485809326171875->0.0000000000000000000000000000807793566946316088741623959862181436619712429046630859375,
wide 0.0000000000000000000000000000161558713389263217748324791972436287323942485809326171875->0.00000000000000000000000000000807793566946316088741623959862181436619712429046630859375; band span
held 1.24; metrics in advance170 m8_v168_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance170-20261227/m8_sunset_preset_v166.json.
With --preset-v165, checks the v165 look (one-hundred-
sixty-ninth cut C group, preview v167: bright fringe
cloud_thin_center 1.340->1.345, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.69->2.71,
sea_glitter_strength 0.00000000000000000000000000032311742677852643549664958394487257464788497161865234375->0.000000000000000000000000000161558713389263217748324791972436287323942485809326171875,
wide 0.000000000000000000000000000032311742677852643549664958394487257464788497161865234375->0.0000000000000000000000000000161558713389263217748324791972436287323942485809326171875; band span
held 1.24; metrics in advance169 m8_v167_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance169-20261227/m8_sunset_preset_v165.json.
With --preset-v164, checks the v164 look (one-hundred-
sixty-eighth cut C group, preview v166: bright fringe
cloud_thin_center 1.335->1.340, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.67->2.69,
sea_glitter_strength 0.0000000000000000000000000006462348535570528709932991678897451492957699432373046875->0.00000000000000000000000000032311742677852643549664958394487257464788497161865234375,
wide 0.00000000000000000000000000006462348535570528709932991678897451492957699432373046875->0.000000000000000000000000000032311742677852643549664958394487257464788497161865234375; band span
held 1.24; metrics in advance168 m8_v166_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance168-20261227/m8_sunset_preset_v164.json.
With --preset-v163, checks the v163 look (one-hundred-
sixty-seventh cut C group, preview v165: bright fringe
cloud_thin_center 1.330->1.335, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.65->2.67,
sea_glitter_strength 0.000000000000000000000000001292469707114105741986598335779490298591539886474609375->0.0000000000000000000000000006462348535570528709932991678897451492957699432373046875,
wide 0.0000000000000000000000000001292469707114105741986598335779490298591539886474609375->0.00000000000000000000000000006462348535570528709932991678897451492957699432373046875; band span
held 1.24; metrics in advance167 m8_v165_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance167-20261227/m8_sunset_preset_v163.json.
With --preset-v162, checks the v162 look (one-hundred-
sixty-sixth cut C group, preview v164: bright fringe
cloud_thin_center 1.325->1.330, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.63->2.65,
sea_glitter_strength 0.00000000000000000000000000258493941422821148397319667155898059718307977294921875->0.000000000000000000000000001292469707114105741986598335779490298591539886474609375,
wide 0.000000000000000000000000000258493941422821148397319667155898059718307977294921875->0.0000000000000000000000000001292469707114105741986598335779490298591539886474609375; band span
held 1.24; metrics in advance166 m8_v164_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance166-20261227/m8_sunset_preset_v162.json.
With --preset-v161, checks the v161 look (one-hundred-
sixty-fifth cut C group, preview v163: bright fringe
cloud_thin_center 1.320->1.325, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.61->2.63,
sea_glitter_strength 0.0000000000000000000000000051698788284564229679463933431179611943661595458984375->0.00000000000000000000000000258493941422821148397319667155898059718307977294921875,
wide 0.00000000000000000000000000051698788284564229679463933431179611943661595458984375->0.000000000000000000000000000258493941422821148397319667155898059718307977294921875; band span
held 1.24; metrics in advance165 m8_v163_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance165-20261227/m8_sunset_preset_v161.json.
With --preset-v160, checks the v160 look (one-hundred-
sixty-fourth cut C group, preview v162: bright fringe
cloud_thin_center 1.315->1.320, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.59->2.61,
sea_glitter_strength 0.000000000000000000000000010339757656912845935892786686235922388732433319091796875->0.0000000000000000000000000051698788284564229679463933431179611943661595458984375,
wide 0.0000000000000000000000000010339757656912845935892786686235922388732433319091796875->0.00000000000000000000000000051698788284564229679463933431179611943661595458984375; band span
held 1.24; metrics in advance164 m8_v162_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance164-20261227/m8_sunset_preset_v160.json.
With --preset-v159, checks the v159 look (one-hundred-
sixty-third cut C group, preview v161: bright fringe
cloud_thin_center 1.310->1.315, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.57->2.59,
sea_glitter_strength 0.00000000000000000000000002067951531382569187178557337247184477746486663818359375->0.000000000000000000000000010339757656912845935892786686235922388732433319091796875,
wide 0.000000000000000000000000002067951531382569187178557337247184477746486663818359375->0.0000000000000000000000000010339757656912845935892786686235922388732433319091796875; band span
held 1.24; metrics in advance163 m8_v161_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance163-20261227/m8_sunset_preset_v159.json.
With --preset-v158, checks the v158 look (one-hundred-
sixty-second cut C group, preview v160: bright fringe
cloud_thin_center 1.305->1.310, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.55->2.57,
sea_glitter_strength 0.0000000000000000000000000413590306276513837435711467449436895549297332763671875->0.00000000000000000000000002067951531382569187178557337247184477746486663818359375,
wide 0.00000000000000000000000000413590306276513837435711467449436895549297332763671875->0.000000000000000000000000002067951531382569187178557337247184477746486663818359375; band span
held 1.24; metrics in advance162 m8_v160_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance162-20261227/m8_sunset_preset_v158.json.
With --preset-v157, checks the v157 look (one-hundred-
sixty-first cut C group, preview v159: bright fringe
cloud_thin_center 1.300->1.305, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.53->2.55,
sea_glitter_strength 0.000000000000000000000000082718061255302767487142293489887379109859466552734375->0.0000000000000000000000000413590306276513837435711467449436895549297332763671875,
wide 0.0000000000000000000000000082718061255302767487142293489887379109859466552734375->0.00000000000000000000000000413590306276513837435711467449436895549297332763671875; band span
held 1.24; metrics in advance161 m8_v159_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance161-20261227/m8_sunset_preset_v157.json.
With --preset-v156, checks the v156 look (one-hundred-
sixtieth cut C group, preview v158: bright fringe
cloud_thin_center 1.295->1.300, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.51->2.53,
sea_glitter_strength 0.00000000000000000000000016543612251060553497428458697977475821971893310546875->0.000000000000000000000000082718061255302767487142293489887379109859466552734375,
wide 0.000000000000000000000000016543612251060553497428458697977475821971893310546875->0.0000000000000000000000000082718061255302767487142293489887379109859466552734375; band span
held 1.24; metrics in advance160 m8_v158_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance160-20261227/m8_sunset_preset_v156.json.
With --preset-v155, checks the v155 look (one-hundred-
fifty-ninth cut C group, preview v157: bright fringe
cloud_thin_center 1.290->1.295, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.49->2.51,
sea_glitter_strength 0.0000000000000000000000003308722450212110699485691739595495164394378662109375->0.00000000000000000000000016543612251060553497428458697977475821971893310546875,
wide 0.00000000000000000000000003308722450212110699485691739595495164394378662109375->0.000000000000000000000000016543612251060553497428458697977475821971893310546875; band span
held 1.24; metrics in advance159 m8_v157_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance159-20261227/m8_sunset_preset_v155.json.
With --preset-v154, checks the v154 look (one-hundred-
fifty-eighth cut C group, preview v156: bright fringe
cloud_thin_center 1.285->1.290, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.47->2.49,
sea_glitter_strength 0.000000000000000000000000661744490042422139897138347919099032878875732421875->0.0000000000000000000000003308722450212110699485691739595495164394378662109375,
wide 0.0000000000000000000000000661744490042422139897138347919099032878875732421875->0.00000000000000000000000003308722450212110699485691739595495164394378662109375; band span
held 1.24; metrics in advance158 m8_v156_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance158-20261227/m8_sunset_preset_v154.json.
With --preset-v153, checks the v153 look (one-hundred-
fifty-seventh cut C group, preview v155: bright fringe
cloud_thin_center 1.280->1.285, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.45->2.47,
sea_glitter_strength 0.00000000000000000000000132348898008484427979427669583819806575775146484375->0.000000000000000000000000661744490042422139897138347919099032878875732421875,
wide 0.000000000000000000000000132348898008484427979427669583819806575775146484375->0.0000000000000000000000000661744490042422139897138347919099032878875732421875; band span
held 1.24; metrics in advance157 m8_v155_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance157-20261227/m8_sunset_preset_v153.json.
With --preset-v152, checks the v152 look (one-hundred-
fifty-sixth cut C group, preview v154: bright fringe
cloud_thin_center 1.275->1.280, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.43->2.45,
sea_glitter_strength 0.0000000000000000000000026469779601696885595885533916763961315155029296875->0.00000000000000000000000132348898008484427979427669583819806575775146484375,
wide 0.00000000000000000000000026469779601696885595885533916763961315155029296875->0.000000000000000000000000132348898008484427979427669583819806575775146484375; band span
held 1.24; metrics in advance156 m8_v154_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance156-20261227/m8_sunset_preset_v152.json.
With --preset-v151, checks the v151 look (one-hundred-
fifty-fifth cut C group, preview v153: bright fringe
cloud_thin_center 1.270->1.275, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.41->2.43,
sea_glitter_strength 0.000000000000000000000005293955920339377119177106783352792263031005859375->0.0000000000000000000000026469779601696885595885533916763961315155029296875,
wide 0.0000000000000000000000005293955920339377119177106783352792263031005859375->0.00000000000000000000000026469779601696885595885533916763961315155029296875; band span
held 1.24; metrics in advance155 m8_v153_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance155-20261227/m8_sunset_preset_v151.json.
With --preset-v150, checks the v150 look (one-hundred-
fifty-fourth cut C group, preview v152: bright fringe
cloud_thin_center 1.265->1.270, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.39->2.41,
sea_glitter_strength 0.00000000000000000000001058791184067875423835421356670558452606201171875->0.000000000000000000000005293955920339377119177106783352792263031005859375,
wide 0.000000000000000000000001058791184067875423835421356670558452606201171875->0.0000000000000000000000005293955920339377119177106783352792263031005859375; band span
held 1.24; metrics in advance154 m8_v152_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance154-20261227/m8_sunset_preset_v150.json.
With --preset-v149, checks the v149 look (one-hundred-
fifty-third cut C group, preview v151: bright fringe
cloud_thin_center 1.260->1.265, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.37->2.39,
sea_glitter_strength 0.0000000000000000000000211758236813575084767084271334111690521240234375->0.00000000000000000000001058791184067875423835421356670558452606201171875,
wide 0.00000000000000000000000211758236813575084767084271334111690521240234375->0.000000000000000000000001058791184067875423835421356670558452606201171875; band span
held 1.24; metrics in advance153 m8_v151_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance153-20261227/m8_sunset_preset_v149.json.
With --preset-v148, checks the v148 look (one-hundred-
fifty-second cut C group, preview v150: bright fringe
cloud_thin_center 1.255->1.260, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.35->2.37,
sea_glitter_strength 0.000000000000000000000042351647362715016953416854266822338104248046875->0.0000000000000000000000211758236813575084767084271334111690521240234375,
wide 0.0000000000000000000000042351647362715016953416854266822338104248046875->0.00000000000000000000000211758236813575084767084271334111690521240234375; band span
held 1.24; metrics in advance152 m8_v150_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance152-20261227/m8_sunset_preset_v148.json.
With --preset-v147, checks the v147 look (one-hundred-
fifty-first cut C group, preview v149: bright fringe
cloud_thin_center 1.250->1.255, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.33->2.35,
sea_glitter_strength 0.00000000000000000000008470329472543003390683370853364467620849609375->0.000000000000000000000042351647362715016953416854266822338104248046875,
wide 0.000000000000000000000008470329472543003390683370853364467620849609375->0.0000000000000000000000042351647362715016953416854266822338104248046875; band span
held 1.24; metrics in advance151 m8_v149_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance151-20261227/m8_sunset_preset_v147.json.
With --preset-v146, checks the v146 look (one-hundred-
fiftieth cut C group, preview v148: bright fringe
cloud_thin_center 1.245->1.250, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.31->2.33,
sea_glitter_strength 0.0000000000000000000001694065894508600678136674170672893524169921875->0.00000000000000000000008470329472543003390683370853364467620849609375,
wide 0.00000000000000000000001694065894508600678136674170672893524169921875->0.000000000000000000000008470329472543003390683370853364467620849609375; band span
held 1.24; metrics in advance150 m8_v148_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance150-20261227/m8_sunset_preset_v146.json.
With --preset-v145, checks the v145 look (one-hundred-
forty-ninth cut C group, preview v147: bright fringe
cloud_thin_center 1.240->1.245, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.29->2.31,
sea_glitter_strength 0.000000000000000000000338813178901720135627334834134578704833984375->0.0000000000000000000001694065894508600678136674170672893524169921875,
wide 0.0000000000000000000000338813178901720135627334834134578704833984375->0.00000000000000000000001694065894508600678136674170672893524169921875; band span
held 1.24; metrics in advance149 m8_v147_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance149-20261227/m8_sunset_preset_v145.json.
With --preset-v144, checks the v144 look (one-hundred-
forty-eighth cut C group, preview v146: bright fringe
cloud_thin_center 1.235->1.240, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.27->2.29,
sea_glitter_strength 0.00000000000000000000067762635780344027125466966826915740966796875->0.000000000000000000000338813178901720135627334834134578704833984375,
wide 0.000000000000000000000067762635780344027125466966826915740966796875->0.0000000000000000000000338813178901720135627334834134578704833984375; band span
held 1.24; metrics in advance148 m8_v146_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance148-20261227/m8_sunset_preset_v144.json.
With --preset-v143, checks the v143 look (one-hundred-
forty-seventh cut C group, preview v145: bright fringe
cloud_thin_center 1.230->1.235, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.25->2.27,
sea_glitter_strength 0.0000000000000000000013552527156068805425093393365383148193359375->0.00000000000000000000067762635780344027125466966826915740966796875,
wide 0.00000000000000000000013552527156068805425093393365383148193359375->0.000000000000000000000067762635780344027125466966826915740966796875; band span
held 1.24; metrics in advance147 m8_v145_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance147-20261227/m8_sunset_preset_v143.json.
With --preset-v142, checks the v142 look (one-hundred-
forty-sixth cut C group, preview v144: bright fringe
cloud_thin_center 1.225->1.230, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.23->2.25,
sea_glitter_strength 0.000000000000000000002710505431213761085018678673076629638671875->0.0000000000000000000013552527156068805425093393365383148193359375,
wide 0.0000000000000000000002710505431213761085018678673076629638671875->0.00000000000000000000013552527156068805425093393365383148193359375; band span
held 1.24; metrics in advance146 m8_v144_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance146-20261227/m8_sunset_preset_v142.json.
With --preset-v141, checks the v141 look (one-hundred-
forty-fifth cut C group, preview v143: bright fringe
cloud_thin_center 1.220->1.225, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.21->2.23,
sea_glitter_strength 0.00000000000000000000542101086242752217003735734615325927734375->0.000000000000000000002710505431213761085018678673076629638671875,
wide 0.000000000000000000000542101086242752217003735734615325927734375->0.0000000000000000000002710505431213761085018678673076629638671875; band span
held 1.24; metrics in advance145 m8_v143_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance145-20261227/m8_sunset_preset_v141.json.
With --preset-v140, checks the v140 look (one-hundred-
forty-fourth cut C group, preview v142: bright fringe
cloud_thin_center 1.215->1.220, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.19->2.21,
sea_glitter_strength 0.0000000000000000000108420217248550443400747146923065185546875->0.00000000000000000000542101086242752217003735734615325927734375,
wide 0.00000000000000000000108420217248550443400747146923065185546875->0.000000000000000000000542101086242752217003735734615325927734375; band span
held 1.24; metrics in advance144 m8_v142_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance144-20261227/m8_sunset_preset_v140.json.
With --preset-v139, checks the v139 look (one-hundred-
forty-third cut C group, preview v141: bright fringe
cloud_thin_center 1.210->1.215, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.17->2.19,
sea_glitter_strength 0.000000000000000000021684043449710088680149429384613037109375->0.0000000000000000000108420217248550443400747146923065185546875,
wide 0.0000000000000000000021684043449710088680149429384613037109375->0.00000000000000000000108420217248550443400747146923065185546875; band span
held 1.24; metrics in advance143 m8_v141_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance143-20261227/m8_sunset_preset_v139.json.
With --preset-v138, checks the v138 look (one-hundred-
forty-second cut C group, preview v140: bright fringe
cloud_thin_center 1.205->1.210, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.15->2.17,
sea_glitter_strength 0.00000000000000000004336808689942017736029885876922607421875->0.000000000000000000021684043449710088680149429384613037109375,
wide 0.000000000000000000004336808689942017736029885876922607421875->0.0000000000000000000021684043449710088680149429384613037109375; band span
held 1.24; metrics in advance142 m8_v140_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance142-20261227/m8_sunset_preset_v138.json.
With --preset-v137, checks the v137 look (one-hundred-
forty-first cut C group, preview v139: bright fringe
cloud_thin_center 1.200->1.205, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.13->2.15,
sea_glitter_strength 0.0000000000000000000867361737988403547205977175384521484375->0.00000000000000000004336808689942017736029885876922607421875,
wide 0.00000000000000000000867361737988403547205977175384521484375->0.000000000000000000004336808689942017736029885876922607421875; band span
held 1.24; metrics in advance141 m8_v139_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance141-20261227/m8_sunset_preset_v137.json.
With --preset-v136, checks the v136 look (one-hundred-
fortieth cut C group, preview v138: bright fringe
cloud_thin_center 1.195->1.200, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.11->2.13,
sea_glitter_strength 0.000000000000000000173472347597680709441195435076904296875->0.0000000000000000000867361737988403547205977175384521484375,
wide 0.0000000000000000000173472347597680709441195435076904296875->0.00000000000000000000867361737988403547205977175384521484375; band span
held 1.24; metrics in advance140 m8_v138_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance140-20261227/m8_sunset_preset_v136.json.
With --preset-v135, checks the v135 look (one-hundred-
thirty-ninth cut C group, preview v137: bright fringe
cloud_thin_center 1.190->1.195, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.09->2.11,
sea_glitter_strength 0.00000000000000000034694469519536141888239087015380859375->0.000000000000000000173472347597680709441195435076904296875,
wide 0.000000000000000000034694469519536141888239087015380859375->0.0000000000000000000173472347597680709441195435076904296875; band span
held 1.24; metrics in advance139 m8_v137_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance139-20261227/m8_sunset_preset_v135.json.
With --preset-v134, checks the v134 look (one-hundred-
thirty-eighth cut C group, preview v136: bright fringe
cloud_thin_center 1.185->1.190, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.07->2.09,
sea_glitter_strength 0.0000000000000000006938893903907228377647817403076171875->0.00000000000000000034694469519536141888239087015380859375,
wide 0.00000000000000000006938893903907228377647817403076171875->0.000000000000000000034694469519536141888239087015380859375; band span
held 1.24; metrics in advance138 m8_v136_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance138-20261227/m8_sunset_preset_v134.json.
With --preset-v133, checks the v133 look (one-hundred-
thirty-seventh cut C group, preview v135: bright fringe
cloud_thin_center 1.180->1.185, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.05->2.07,
sea_glitter_strength 0.000000000000000001387778780781445675529563480615234375->0.0000000000000000006938893903907228377647817403076171875,
wide 0.0000000000000000001387778780781445675529563480615234375->0.00000000000000000006938893903907228377647817403076171875; band span
held 1.24; metrics in advance137 m8_v135_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance137-20261227/m8_sunset_preset_v133.json.
With --preset-v132, checks the v132 look (one-hundred-
thirty-sixth cut C group, preview v134: bright fringe
cloud_thin_center 1.175->1.180, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.03->2.05,
sea_glitter_strength 0.00000000000000000277555756156289135105912696123046875->0.000000000000000001387778780781445675529563480615234375,
wide 0.000000000000000000277555756156289135105912696123046875->0.0000000000000000001387778780781445675529563480615234375; band span
held 1.24; metrics in advance136 m8_v134_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance136-20261227/m8_sunset_preset_v132.json.
With --preset-v131, checks the v131 look (one-hundred-
thirty-fifth cut C group, preview v133: bright fringe
cloud_thin_center 1.170->1.175, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 2.01->2.03,
sea_glitter_strength 0.0000000000000000055511151231257827021182539224609375->0.00000000000000000277555756156289135105912696123046875,
wide 0.00000000000000000055511151231257827021182539224609375->0.000000000000000000277555756156289135105912696123046875; band span
held 1.24; metrics in advance135 m8_v133_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance135-20261227/m8_sunset_preset_v131.json.
With --preset-v130, checks the v130 look (one-hundred-
thirty-fourth cut C group, preview v132: bright fringe
cloud_thin_center 1.165->1.170, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.99->2.01,
sea_glitter_strength 0.000000000000000011102230246251565404236507844921875->0.0000000000000000055511151231257827021182539224609375,
wide 0.0000000000000000011102230246251565404236507844921875->0.00000000000000000055511151231257827021182539224609375; band span
held 1.24; metrics in advance134 m8_v132_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance134-20261227/m8_sunset_preset_v130.json.
With --preset-v129, checks the v129 look (one-hundred-
thirty-third cut C group, preview v131: bright fringe
cloud_thin_center 1.160->1.165, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.97->1.99,
sea_glitter_strength 0.00000000000000002220446049250313080847301568984375->0.000000000000000011102230246251565404236507844921875,
wide 0.000000000000000002220446049250313080847301568984375->0.0000000000000000011102230246251565404236507844921875; band span
held 1.24; metrics in advance133 m8_v131_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance133-20261227/m8_sunset_preset_v129.json.
With --preset-v128, checks the v128 look (one-hundred-
thirty-second cut C group, preview v130: bright fringe
cloud_thin_center 1.155->1.160, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.95->1.97,
sea_glitter_strength 0.0000000000000000444089209850062616169460313796875->0.00000000000000002220446049250313080847301568984375,
wide 0.00000000000000000444089209850062616169460313796875->0.000000000000000002220446049250313080847301568984375; band span
held 1.24; metrics in advance132 m8_v130_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance132-20261227/m8_sunset_preset_v128.json.
With --preset-v127, checks the v127 look (one-hundred-
thirty-first cut C group, preview v129: bright fringe
cloud_thin_center 1.150->1.155, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.93->1.95,
sea_glitter_strength 0.000000000000000088817841970012523233892062759375->0.0000000000000000444089209850062616169460313796875,
wide 0.0000000000000000088817841970012523233892062759375->0.00000000000000000444089209850062616169460313796875; band span
held 1.24; metrics in advance131 m8_v129_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance131-20261227/m8_sunset_preset_v127.json.
With --preset-v126, checks the v126 look (one-hundred-
thirtieth cut C group, preview v128: bright fringe
cloud_thin_center 1.145->1.150, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.91->1.93,
sea_glitter_strength 0.00000000000000017763568394002504646778412551875->0.000000000000000088817841970012523233892062759375,
wide 0.000000000000000017763568394002504646778412551875->0.0000000000000000088817841970012523233892062759375; band span
held 1.24; metrics in advance130 m8_v128_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance130-20261227/m8_sunset_preset_v126.json.
With --preset-v125, checks the v125 look (one-hundred-
twenty-ninth cut C group, preview v127: bright fringe
cloud_thin_center 1.140->1.145, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.89->1.91,
sea_glitter_strength 0.0000000000000003552713678800500929355621337890625->0.00000000000000017763568394002504646778412551875,
wide 0.00000000000000003552713678800500929355621337890625->0.000000000000000017763568394002504646778412551875; band span
held 1.24; metrics in advance129 m8_v127_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance129-20261227/m8_sunset_preset_v125.json.
With --preset-v124, checks the v124 look (one-hundred-
twenty-eighth cut C group, preview v126: bright fringe
cloud_thin_center 1.135->1.140, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.87->1.89,
sea_glitter_strength 0.000000000000000710542735760100185871124267578125->0.0000000000000003552713678800500929355621337890625,
wide 0.0000000000000000710542735760100185871124267578125->0.00000000000000003552713678800500929355621337890625; band span
held 1.24; metrics in advance128 m8_v126_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance128-20261227/m8_sunset_preset_v124.json.
With --preset-v123, checks the v123 look (one-hundred-
twenty-seventh cut C group, preview v125: bright fringe
cloud_thin_center 1.130->1.135, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.85->1.87,
sea_glitter_strength 0.00000000000000142108547152020037174224853515625->0.000000000000000710542735760100185871124267578125,
wide 0.000000000000000142108547152020037174224853515625->0.0000000000000000710542735760100185871124267578125; band span
held 1.24; metrics in advance127 m8_v125_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance127-20261227/m8_sunset_preset_v123.json.
With --preset-v122, checks the v122 look (one-hundred-
twenty-sixth cut C group, preview v124: bright fringe
cloud_thin_center 1.125->1.130, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.83->1.85,
sea_glitter_strength 0.0000000000000028421709430404007434844970703125->0.00000000000000142108547152020037174224853515625,
wide 0.00000000000000028421709430404007434844970703125->0.000000000000000142108547152020037174224853515625; band span
held 1.24; metrics in advance126 m8_v124_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance126-20261227/m8_sunset_preset_v122.json.
With --preset-v121, checks the v121 look (one-hundred-
twenty-fifth cut C group, preview v123: bright fringe
cloud_thin_center 1.120->1.125, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.81->1.83,
sea_glitter_strength 0.000000000000005684341886080801486968994140625->0.0000000000000028421709430404007434844970703125,
wide 0.0000000000000005684341886080801486968994140625->0.00000000000000028421709430404007434844970703125; band span
held 1.24; metrics in advance125 m8_v123_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance125-20261227/m8_sunset_preset_v121.json.
With --preset-v120, checks the v120 look (one-hundred-
twenty-fourth cut C group, preview v122: bright fringe
cloud_thin_center 1.115->1.120, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.79->1.81,
sea_glitter_strength 0.00000000000001136868377216160297393798828125->0.000000000000005684341886080801486968994140625,
wide 0.000000000000001136868377216160297393798828125->0.0000000000000005684341886080801486968994140625; band span
held 1.24; metrics in advance124 m8_v122_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance124-20261227/m8_sunset_preset_v120.json.
With --preset-v119, checks the v119 look (one-hundred-
twenty-third cut C group, preview v121: bright fringe
cloud_thin_center 1.110->1.115, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.77->1.79,
sea_glitter_strength 0.0000000000000227373675443232059478759765625->0.00000000000001136868377216160297393798828125,
wide 0.00000000000000227373675443232059478759765625->0.000000000000001136868377216160297393798828125; band span
held 1.24; metrics in advance123 m8_v121_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance123-20261227/m8_sunset_preset_v119.json.
With --preset-v118, checks the v118 look (one-hundred-
twenty-second cut C group, preview v120: bright fringe
cloud_thin_center 1.105->1.110, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.75->1.77,
sea_glitter_strength 0.000000000000045474735088646411895751953125->0.0000000000000227373675443232059478759765625,
wide 0.0000000000000045474735088646411895751953125->0.00000000000000227373675443232059478759765625; band span
held 1.24; metrics in advance122 m8_v120_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance122-20261227/m8_sunset_preset_v118.json.
With --preset-v117, checks the v117 look (one-hundred-
twenty-first cut C group, preview v119: bright fringe
cloud_thin_center 1.100->1.105, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.73->1.75,
sea_glitter_strength 0.00000000000009094947017729282379150390625->0.000000000000045474735088646411895751953125,
wide 0.000000000000009094947017729282379150390625->0.0000000000000045474735088646411895751953125; band span
held 1.24; metrics in advance121 m8_v119_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance121-20261227/m8_sunset_preset_v117.json.
With --preset-v116, checks the v116 look (one-hundred-
twentieth cut C group, preview v118: bright fringe
cloud_thin_center 1.095->1.100, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.71->1.73,
sea_glitter_strength 0.0000000000001818989403545856475830078125->0.00000000000009094947017729282379150390625,
wide 0.00000000000001818989403545856475830078125->0.000000000000009094947017729282379150390625; band span
held 1.24; metrics in advance120 m8_v118_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance120-20261227/m8_sunset_preset_v116.json.
With --preset-v115, checks the v115 look (one-hundred-
nineteenth cut C group, preview v117: bright fringe
cloud_thin_center 1.090->1.095, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.69->1.71,
sea_glitter_strength 0.000000000000363797880709171295166015625->0.0000000000001818989403545856475830078125,
wide 0.0000000000000363797880709171295166015625->0.00000000000001818989403545856475830078125; band span
held 1.24; metrics in advance119 m8_v117_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance119-20261227/m8_sunset_preset_v115.json.
With --preset-v114, checks the v114 look (one-hundred-
eighteenth cut C group, preview v116: bright fringe
cloud_thin_center 1.085->1.090, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.67->1.69,
sea_glitter_strength 0.00000000000072759576141834259033203125->0.000000000000363797880709171295166015625,
wide 0.000000000000072759576141834259033203125->0.0000000000000363797880709171295166015625; band span
held 1.24; metrics in advance118 m8_v116_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance118-20261227/m8_sunset_preset_v114.json.
With --preset-v113, checks the v113 look (one-hundred-
seventeenth cut C group, preview v115: bright fringe
cloud_thin_center 1.080->1.085, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.65->1.67,
sea_glitter_strength 0.0000000000014551915228366851806640625->0.00000000000072759576141834259033203125,
wide 0.00000000000014551915228366851806640625->0.000000000000072759576141834259033203125; band span
held 1.24; metrics in advance117 m8_v115_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance117-20261227/m8_sunset_preset_v113.json.
With --preset-v112, checks the v112 look (one-hundred-
sixteenth cut C group, preview v114: bright fringe
cloud_thin_center 1.075->1.080, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.63->1.65,
sea_glitter_strength 0.000000000002910383045673370361328125->0.0000000000014551915228366851806640625,
wide 0.0000000000002910383045673370361328125->0.00000000000014551915228366851806640625; band span
held 1.24; metrics in advance116 m8_v114_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance116-20261227/m8_sunset_preset_v112.json.
With --preset-v111, checks the v111 look (one-hundred-
fifteenth cut C group, preview v113: bright fringe
cloud_thin_center 1.070->1.075, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.61->1.63,
sea_glitter_strength 0.00000000000582076609134674072265625->0.000000000002910383045673370361328125,
wide 0.000000000000582076609134674072265625->0.0000000000002910383045673370361328125; band span
held 1.24; metrics in advance115 m8_v113_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance115-20261227/m8_sunset_preset_v111.json.
With --preset-v110, checks the v110 look (one-hundred-
fourteenth cut C group, preview v112: bright fringe
cloud_thin_center 1.065->1.070, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.59->1.61,
sea_glitter_strength 0.0000000000116415321826934814453125->0.00000000000582076609134674072265625,
wide 0.00000000000116415321826934814453125->0.000000000000582076609134674072265625; band span
held 1.24; metrics in advance114 m8_v112_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance114-20261227/m8_sunset_preset_v110.json.
With --preset-v109, checks the v109 look (one-hundred-
thirteenth cut C group, preview v111: bright fringe
cloud_thin_center 1.060->1.065, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.57->1.59,
sea_glitter_strength 0.000000000023283064365386962890625->0.0000000000116415321826934814453125,
wide 0.0000000000023283064365386962890625->0.00000000000116415321826934814453125; band span
held 1.24; metrics in advance113 m8_v111_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance113-20261227/m8_sunset_preset_v109.json.
With --preset-v108, checks the v108 look (one-hundred-
twelfth cut C group, preview v110: bright fringe
cloud_thin_center 1.055->1.060, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.55->1.57,
sea_glitter_strength 0.00000000004656612873077392578125->0.000000000023283064365386962890625,
wide 0.000000000004656612873077392578125->0.0000000000023283064365386962890625; band span
held 1.24; metrics in advance112 m8_v110_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance112-20261227/m8_sunset_preset_v108.json.
With --preset-v107, checks the v107 look (one-hundred-
eleventh cut C group, preview v109: bright fringe
cloud_thin_center 1.050->1.055, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.53->1.55,
sea_glitter_strength 0.0000000000931322574615478515625->0.00000000004656612873077392578125,
wide 0.00000000000931322574615478515625->0.000000000004656612873077392578125; band span
held 1.24; metrics in advance111 m8_v109_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance111-20261227/m8_sunset_preset_v107.json.
With --preset-v106, checks the v106 look (one-hundred-
tenth cut C group, preview v108: bright fringe
cloud_thin_center 1.045->1.050, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.51->1.53,
sea_glitter_strength 0.000000000186264514923095703125->0.0000000000931322574615478515625,
wide 0.0000000000186264514923095703125->0.00000000000931322574615478515625; band span
held 1.24; metrics in advance110 m8_v108_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance110-20261227/m8_sunset_preset_v106.json.
With --preset-v105, checks the v105 look (one-hundred-
ninth cut C group, preview v107: bright fringe
cloud_thin_center 1.040->1.045, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.49->1.51,
sea_glitter_strength 0.00000000037252902984619140625->0.000000000186264514923095703125,
wide 0.000000000037252902984619140625->0.0000000000186264514923095703125; band span
held 1.24; metrics in advance109 m8_v107_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance109-20261227/m8_sunset_preset_v105.json.
With --preset-v104, checks the v104 look (one-hundred-
eighth cut C group, preview v106: bright fringe
cloud_thin_center 1.035->1.040, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.47->1.49,
sea_glitter_strength 0.0000000007450580596923828125->0.00000000037252902984619140625,
wide 0.00000000007450580596923828125->0.000000000037252902984619140625; band span
held 1.24; metrics in advance108 m8_v106_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance108-20261227/m8_sunset_preset_v104.json.
With --preset-v103, checks the v103 look (one-hundred-
seventh cut C group, preview v105: bright fringe
cloud_thin_center 1.030->1.035, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.45->1.47,
sea_glitter_strength 0.000000001490116119384765625->0.0000000007450580596923828125,
wide 0.0000000001490116119384765625->0.00000000007450580596923828125; band span
held 1.24; metrics in advance107 m8_v105_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance107-20261227/m8_sunset_preset_v103.json.
With --preset-v102, checks the v102 look (one-hundred-
sixth cut C group, preview v104: bright fringe
cloud_thin_center 1.025->1.030, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.43->1.45,
sea_glitter_strength 0.00000000298023223876953125->0.000000001490116119384765625,
wide 0.000000000298023223876953125->0.0000000001490116119384765625; band span
held 1.24; metrics in advance106 m8_v104_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance106-20261227/m8_sunset_preset_v102.json.
With --preset-v101, checks the v101 look (one-hundred-
fifth cut C group, preview v103: bright fringe
cloud_thin_center 1.020->1.025, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.41->1.43,
sea_glitter_strength 0.0000000059604644775390625->0.00000000298023223876953125,
wide 0.00000000059604644775390625->0.000000000298023223876953125; band span
held 1.24; metrics in advance105 m8_v103_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance105-20261227/m8_sunset_preset_v101.json.
With --preset-v100, checks the v100 look (one-hundred-
fourth cut C group, preview v102: bright fringe
cloud_thin_center 1.015->1.020, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.39->1.41,
sea_glitter_strength 0.000000011920928955078125->0.0000000059604644775390625,
wide 0.0000000011920928955078125->0.00000000059604644775390625; band span
held 1.24; metrics in advance104 m8_v102_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance104-20261227/m8_sunset_preset_v100.json.
With --preset-v99, checks the v99 look (one-hundred-
third cut C group, preview v101: bright fringe
cloud_thin_center 1.010->1.015, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.37->1.39,
sea_glitter_strength 0.00000002384185791015625->0.000000011920928955078125,
wide 0.000000002384185791015625->0.0000000011920928955078125; band span
held 1.24; metrics in advance103 m8_v101_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance103-20261227/m8_sunset_preset_v99.json.
With --preset-v98, checks the v98 look (one-hundred-
second cut C group, preview v100: bright fringe
cloud_thin_center 1.005->1.010, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.35->1.37,
sea_glitter_strength 0.0000000476837158203125->0.00000002384185791015625,
wide 0.00000000476837158203125->0.000000002384185791015625; band span
held 1.24; metrics in advance102 m8_v100_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance102-20261227/m8_sunset_preset_v98.json.
With --preset-v97, checks the v97 look (one-hundred-
first cut C group, preview v99: bright fringe
cloud_thin_center 1.000->1.005, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.33->1.35,
sea_glitter_strength 0.000000095367431640625->0.0000000476837158203125,
wide 0.0000000095367431640625->0.00000000476837158203125; band span
held 1.24; metrics in advance101 m8_v99_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance101-20261226/m8_sunset_preset_v97.json.
With --preset-v96, checks the v96 look (one-hundredth
cut C group, preview v98: bright fringe
cloud_thin_center 0.995->1.000, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.31->1.33,
sea_glitter_strength 0.00000019073486328125->0.000000095367431640625,
wide 0.000000019073486328125->0.0000000095367431640625; band span
held 1.24; metrics in advance100 m8_v98_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance100-20261226/m8_sunset_preset_v96.json.
With --preset-v95, checks the v95 look (ninety-ninth
cut C group, preview v97: bright fringe
cloud_thin_center 0.990->0.995, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.29->1.31,
sea_glitter_strength 0.0000003814697265625->0.00000019073486328125,
wide 0.00000003814697265625->0.000000019073486328125; band span
held 1.24; metrics in advance99 m8_v97_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance99-20261226/m8_sunset_preset_v95.json.
With --preset-v94, checks the v94 look (ninety-eighth
cut C group, preview v96: bright fringe
cloud_thin_center 0.985->0.990, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.27->1.29,
sea_glitter_strength 0.000000762939453125->0.0000003814697265625,
wide 0.0000000762939453125->0.00000003814697265625; band span
held 1.24; metrics in advance98 m8_v96_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance98-20261226/m8_sunset_preset_v94.json.
With --preset-v93, checks the v93 look (ninety-seventh
cut C group, preview v95: bright fringe
cloud_thin_center 0.980->0.985, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 1.00 span 0.00 held (floored, neutral);
mirror press sea_rough_floor 1.25->1.27,
sea_glitter_strength 0.00000152587890625->0.000000762939453125,
wide 0.000000152587890625->0.0000000762939453125; band span
held 1.24; metrics in advance97 m8_v95_metrics.json,
worse disclosed there; 0 new fields, 4 changed values)
in BOTH sources against docs/reports/
m8-m11-advance97-20261226/m8_sunset_preset_v93.json.
With --preset-v92, checks the v92 look (ninety-sixth
cut C group, preview v94: bright fringe
cloud_thin_center 0.975->0.980, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 0.99->1.00 span 0.02->0.00 (floored, neutral);
mirror press sea_rough_floor 1.23->1.25,
sea_glitter_strength 0.0000030517578125->0.00000152587890625,
wide 0.00000030517578125->0.000000152587890625; band span
held 1.24; metrics in advance96 m8_v94_metrics.json,
worse disclosed there; 0 new fields, 6 changed values)
in BOTH sources against docs/reports/
m8-m11-advance96-20261226/m8_sunset_preset_v92.json.
With --preset-v91, checks the v91 look (ninety-fifth
cut C group, preview v93: bright fringe
cloud_thin_center 0.970->0.975, cloud_lens_lit_center
1.005 amp 0.00 held (floored, no negative reversal),
wing lo 0.98->0.99 span 0.04->0.02; mirror press
sea_rough_floor 1.21->1.23,
sea_glitter_strength 0.000006103515625->0.0000030517578125,
wide 0.0000006103515625->0.00000030517578125; band span
held 1.24; metrics in advance95 m8_v93_metrics.json,
worse disclosed there; 0 new fields, 6 changed values)
in BOTH sources against docs/reports/
m8-m11-advance95-20261226/m8_sunset_preset_v91.json.
With --preset-v90, checks the v90 look (ninety-fourth
cut C group, preview v92: bright fringe
cloud_thin_center 0.965->0.970, cloud_lens_lit_center
1.000->1.005 amp 0.04->0.00, wing lo 0.97->0.98 span
0.06->0.04; mirror press sea_rough_floor 1.19->1.21,
sea_glitter_strength 0.00001220703125->0.000006103515625, wide
0.000001220703125->0.0000006103515625; band span held 1.24;
metrics in advance94 m8_v92_metrics.json, worse disclosed
there; 0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance94-20261226/
m8_sunset_preset_v90.json.
With --preset-v89, checks the v89 look (ninety-third
cut C group, preview v91: bright fringe
cloud_thin_center 0.960->0.965, cloud_lens_lit_center
0.995->1.000 amp 0.08->0.04, wing lo 0.96->0.97 span
0.08->0.06; mirror press sea_rough_floor 1.17->1.19,
sea_glitter_strength 0.0000244140625->0.00001220703125, wide
0.00000244140625->0.000001220703125; band span held 1.24;
metrics in advance93 m8_v91_metrics.json, worse disclosed
there; 0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance93-20261226/
m8_sunset_preset_v89.json.
With --preset-v88, checks the v88 look (ninety-second
cut C group, preview v90: bright fringe
cloud_thin_center 0.955->0.960, cloud_lens_lit_center
0.990->0.995 amp 0.12->0.08, wing lo 0.95->0.96 span
0.10->0.08; mirror press sea_rough_floor 1.15->1.17,
sea_glitter_strength 0.000048828125->0.0000244140625, wide
0.0000048828125->0.00000244140625; band span held 1.24;
metrics in advance92 m8_v90_metrics.json, worse disclosed
there; 0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance92-20261226/
m8_sunset_preset_v88.json.
With --preset-v87, checks the v87 look (ninety-first
cut C group, preview v89: bright fringe
cloud_thin_center 0.950->0.955, cloud_lens_lit_center
0.985->0.990 amp 0.16->0.12, wing lo 0.94->0.95 span
0.12->0.10; mirror press sea_rough_floor 1.13->1.15,
sea_glitter_strength 0.00009765625->0.000048828125, wide
0.000009765625->0.0000048828125; band span held 1.24;
metrics in advance91 m8_v89_metrics.json, worse disclosed
there; 0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance91-20261226/
m8_sunset_preset_v87.json.
With --preset-v86, checks the v86 look (ninetieth
cut C group, preview v88: bright fringe
cloud_thin_center 0.945->0.950, cloud_lens_lit_center
0.980->0.985 amp 0.20->0.16, wing lo 0.93->0.94 span
0.14->0.12; mirror press sea_rough_floor 1.11->1.13,
sea_glitter_strength 0.0001953125->0.00009765625, wide
0.00001953125->0.000009765625; band span held 1.24; metrics in
advance90 m8_v88_metrics.json, worse disclosed there;
0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance90-20261226/
m8_sunset_preset_v86.json.
With --preset-v85, checks the v85 look (eighty-ninth
cut C group, preview v87: bright fringe
cloud_thin_center 0.940->0.945, cloud_lens_lit_center
0.975->0.980 amp 0.24->0.20, wing lo 0.92->0.93 span
0.16->0.14; mirror press sea_rough_floor 1.09->1.11,
sea_glitter_strength 0.000390625->0.0001953125, wide
0.0000390625->0.00001953125; band span held 1.24; metrics in
advance89 m8_v87_metrics.json, worse disclosed there;
0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance89-20261226/
m8_sunset_preset_v85.json.
With --preset-v84, checks the v84 look (eighty-eighth
cut C group, preview v86: bright fringe
cloud_thin_center 0.935->0.940, cloud_lens_lit_center
0.970->0.975 amp 0.28->0.24, wing lo 0.91->0.92 span
0.18->0.16; mirror press sea_rough_floor 1.07->1.09,
sea_glitter_strength 0.00078125->0.000390625, wide
0.000078125->0.0000390625; band span held 1.24; metrics in
advance88 m8_v86_metrics.json, worse disclosed there;
0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance88-20261226/
m8_sunset_preset_v84.json.
With --preset-v83, checks the v83 look (eighty-seventh
cut C group, preview v85: bright fringe
cloud_thin_center 0.930->0.935, cloud_lens_lit_center
0.965->0.970 amp 0.32->0.28, wing lo 0.90->0.91 span
0.20->0.18; mirror press sea_rough_floor 1.05->1.07,
sea_glitter_strength 0.0015625->0.00078125, wide
0.00015625->0.000078125; band span held 1.24; metrics in
advance87 m8_v85_metrics.json, worse disclosed there;
0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance87-20261226/
m8_sunset_preset_v83.json.
With --preset-v82, checks the v82 look (eighty-sixth
cut C group, preview v84: bright fringe
cloud_thin_center 0.925->0.930, cloud_lens_lit_center
0.960->0.965 amp 0.36->0.32, wing lo 0.89->0.90 span
0.22->0.20; mirror press sea_rough_floor 1.03->1.05,
sea_glitter_strength 0.003125->0.0015625, wide
0.0003125->0.00015625; band span held 1.24; metrics in
advance86 m8_v84_metrics.json, worse disclosed there;
0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance86-20261226/
m8_sunset_preset_v82.json.
With --preset-v81, checks the v81 look (eighty-fifth
cut C group, preview v83: bright fringe
cloud_thin_center 0.920->0.925, cloud_lens_lit_center
0.955->0.960 amp 0.40->0.36, wing lo 0.88->0.89 span
0.24->0.22; mirror press sea_rough_floor 1.01->1.03,
sea_glitter_strength 0.00625->0.003125, wide
0.000625->0.0003125; band span held 1.24; metrics in
advance85 m8_v83_metrics.json, worse disclosed there;
0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance85-20261226/
m8_sunset_preset_v81.json.
With --preset-v80, checks the v80 look (eighty-fourth
cut C group, preview v82: bright fringe
cloud_thin_center 0.915->0.920, cloud_lens_lit_center
0.950->0.955 amp 0.44->0.40, wing lo 0.87->0.88 span
0.26->0.24; mirror press sea_rough_floor 0.99->1.01,
sea_glitter_strength 0.0125->0.00625, wide
0.00125->0.000625; band span held 1.24; metrics in
advance84 m8_v82_metrics.json, worse disclosed there;
0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance84-20261226/
m8_sunset_preset_v80.json.
With --preset-v79, checks the v79 look (eighty-third
cut C group, preview v81: bright fringe
cloud_thin_center 0.910->0.915, cloud_lens_lit_center
0.945->0.950 amp 0.48->0.44, wing lo 0.86->0.87 span
0.28->0.26; mirror press sea_rough_floor 0.97->0.99,
sea_glitter_strength 0.025->0.0125, wide
0.0025->0.00125; band span held 1.24; metrics in
advance83 m8_v81_metrics.json, worse disclosed there;
0 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance83-20261226/
m8_sunset_preset_v79.json.
With --preset-v78, checks the v78 look (eighty-second
cut C group, preview v80: bright fringe
cloud_thin_center 0.905->0.910, cloud_lens_lit_center
0.940->0.945 amp 0.52->0.48, wing lo 0.85->0.86 span
0.30->0.28; mirror press sea_rough_floor 0.95->0.97,
sea_glitter_strength 0.05->0.025, wide 0.005->0.0025;
band span held 1.24; metrics in advance82
m8_v80_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance82-20261226/
m8_sunset_preset_v78.json.
With --preset-v77, checks the v77 look (eighty-first
cut C group, preview v79: bright fringe
cloud_thin_center 0.900->0.905, cloud_lens_lit_center
0.935->0.940 amp 0.56->0.52, wing lo 0.84->0.85 span
0.32->0.30; mirror press sea_rough_floor 0.93->0.95,
sea_glitter_strength 0.10->0.05, wide 0.01->0.005;
band span held 1.24; metrics in advance81
m8_v79_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance81-20261226/
m8_sunset_preset_v77.json.
With --preset-v76, checks the v76 look (eightieth
cut C group, preview v78: bright fringe
cloud_thin_center 0.895->0.900, cloud_lens_lit_center
0.930->0.935 amp 0.60->0.56, wing lo 0.83->0.84 span
0.34->0.32; mirror press sea_rough_floor 0.91->0.93,
sea_glitter_strength 0.15->0.10, wide 0.02->0.01;
band span held 1.24; metrics in advance80
m8_v78_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance80-20261226/
m8_sunset_preset_v76.json.
With --preset-v75, checks the v75 look (seventy-ninth
cut C group, preview v77: bright fringe
cloud_thin_center 0.890->0.895, cloud_lens_lit_center
0.925->0.930 amp 0.64->0.60, wing lo 0.82->0.83 span
0.36->0.34; mirror press sea_rough_floor 0.89->0.91,
sea_glitter_strength 0.20->0.15, wide 0.04->0.02;
band span held 1.24; metrics in advance79
m8_v77_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance79-20261226/
m8_sunset_preset_v75.json.
With --preset-v74, checks the v74 look (seventy-eighth
cut C group, preview v76: bright fringe
cloud_thin_center 0.885->0.890, cloud_lens_lit_center
0.920->0.925 amp 0.68->0.64, wing lo 0.81->0.82 span
0.38->0.36; mirror press sea_rough_floor 0.87->0.89,
sea_glitter_strength 0.25->0.20, wide 0.06->0.04;
band span held 1.24; metrics in advance78
m8_v76_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance78-20261226/
m8_sunset_preset_v74.json.
With --preset-v73, checks the v73 look (seventy-seventh
cut C group, preview v75: bright fringe
cloud_thin_center 0.880->0.885, cloud_lens_lit_center
0.915->0.920 amp 0.72->0.68, wing lo 0.80->0.81 span
0.40->0.38; mirror press sea_rough_floor 0.85->0.87,
sea_glitter_strength 0.30->0.25, wide 0.08->0.06;
band span held 1.24; metrics in advance77
m8_v75_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance77-20261226/
m8_sunset_preset_v73.json.
With --preset-v72, checks the v72 look (seventy-sixth
cut C group, preview v74: bright fringe
cloud_thin_center 0.875->0.880, cloud_lens_lit_center
0.910->0.915 amp 0.76->0.72, wing lo 0.79->0.80 span
0.42->0.40; mirror press sea_rough_floor 0.83->0.85,
sea_glitter_strength 0.35->0.30, wide 0.10->0.08;
band span held 1.24; metrics in advance76
m8_v74_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance76-20261226/
m8_sunset_preset_v72.json.
With --preset-v71, checks the v71 look (seventy-fifth
cut C group, preview v73: bright fringe
cloud_thin_center 0.870->0.875, cloud_lens_lit_center
0.905->0.910 amp 0.80->0.76, wing lo 0.78->0.79 span
0.44->0.42; mirror press sea_rough_floor 0.81->0.83,
sea_glitter_strength 0.45->0.35, wide 0.13->0.10;
band span held 1.24; metrics in advance75
m8_v73_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance75-20261226/
m8_sunset_preset_v71.json.
With --preset-v70, checks the v70 look (seventy-fourth
cut C group, preview v72: bright fringe
cloud_thin_center 0.865->0.870, cloud_lens_lit_center
0.900->0.905 amp 0.84->0.80, wing lo 0.77->0.78 span
0.46->0.44; mirror press sea_rough_floor 0.79->0.81,
sea_glitter_strength 0.55->0.45, wide 0.16->0.13;
band span held 1.24; metrics in advance74
m8_v72_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance74-20261226/
m8_sunset_preset_v70.json.
With --preset-v69, checks the v69 look (seventy-third
cut C group, preview v71: bright fringe
cloud_thin_center 0.860->0.865, cloud_lens_lit_center
0.895->0.900 amp 0.88->0.84, wing lo 0.76->0.77 span
0.48->0.46; mirror press sea_rough_floor 0.77->0.79,
sea_glitter_strength 0.65->0.55, wide 0.19->0.16;
band span held 1.24; metrics in advance73
m8_v71_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance73-20261226/
m8_sunset_preset_v69.json.
With --preset-v68, checks the v68 look (seventy-second
cut C group, preview v70: bright fringe
cloud_thin_center 0.855->0.860, cloud_lens_lit_center
0.890->0.895 amp 0.92->0.88, wing lo 0.75->0.76 span
0.50->0.48; mirror press sea_rough_floor 0.75->0.77,
sea_glitter_strength 0.75->0.65, wide 0.22->0.19;
band span held 1.24; metrics in advance72
m8_v70_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance72-20261226/
m8_sunset_preset_v68.json.
With --preset-v67, checks the v67 look (seventy-first
cut C group, preview v69: bright fringe
cloud_thin_center 0.850->0.855, cloud_lens_lit_center
0.885->0.890 amp 0.96->0.92, wing lo 0.74->0.75 span
0.52->0.50; mirror press sea_rough_floor 0.73->0.75,
sea_glitter_strength 0.85->0.75, wide 0.25->0.22;
band span held 1.24; metrics in advance71
m8_v69_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance71-20261226/
m8_sunset_preset_v67.json.
With --preset-v66, checks the v66 look (seventieth
cut C group, preview v68: bright fringe
cloud_thin_center 0.845->0.850, cloud_lens_lit_center
0.880->0.885 amp 1.00->0.96, wing lo 0.73->0.74 span
0.54->0.52; mirror press sea_rough_floor 0.71->0.73,
sea_glitter_strength 0.95->0.85, wide 0.28->0.25;
band span held 1.24; metrics in advance70
m8_v68_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance70-20261226/
m8_sunset_preset_v66.json.
With --preset-v65, checks the v65 look (sixty-ninth
cut C group, preview v67: bright fringe
cloud_thin_center 0.840->0.845, cloud_lens_lit_center
0.875->0.880 amp 1.04->1.00, wing lo 0.72->0.73 span
0.56->0.54; mirror press sea_rough_floor 0.69->0.71,
sea_glitter_strength 1.05->0.95, wide 0.31->0.28;
band span held 1.24; metrics in advance69
m8_v67_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance69-20261226/
m8_sunset_preset_v65.json.
With --preset-v64, checks the v64 look (sixty-eighth
cut C group, preview v66: bright fringe
cloud_thin_center 0.835->0.840, cloud_lens_lit_center
0.870->0.875 amp 1.08->1.04, wing lo 0.71->0.72 span
0.58->0.56; mirror press sea_rough_floor 0.67->0.69,
sea_glitter_strength 1.15->1.05, wide 0.34->0.31;
band span held 1.24; metrics in advance68
m8_v66_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance68-20261226/
m8_sunset_preset_v64.json.
With --preset-v63, checks the v63 look (sixty-seventh
cut C group, preview v65: bright fringe
cloud_thin_center 0.830->0.835, cloud_lens_lit_center
0.865->0.870 amp 1.12->1.08, wing lo 0.70->0.71 span
0.60->0.58; mirror press sea_rough_floor 0.65->0.67,
sea_glitter_strength 1.25->1.15, wide 0.37->0.34;
band span held 1.24; metrics in advance67
m8_v65_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance67-20261226/
m8_sunset_preset_v63.json.
With --preset-v62, checks the v62 look (sixty-sixth
cut C group, preview v64: bright fringe
cloud_thin_center 0.825->0.830, cloud_lens_lit_center
0.860->0.865 amp 1.16->1.12, wing lo 0.69->0.70 span
0.62->0.60; mirror press sea_rough_floor 0.63->0.65,
sea_glitter_strength 1.35->1.25, wide 0.40->0.37;
band span held 1.24; metrics in advance66
m8_v64_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance66-20261226/
m8_sunset_preset_v62.json.
With --preset-v61, checks the v61 look (sixty-fifth
cut C group, preview v63: bright fringe
cloud_thin_center 0.820->0.825, cloud_lens_lit_center
0.855->0.860 amp 1.20->1.16, wing lo 0.68->0.69 span
0.64->0.62; mirror press sea_rough_floor 0.61->0.63,
sea_glitter_strength 1.45->1.35, wide 0.43->0.40;
band span held 1.24; metrics in advance65
m8_v63_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance65-20261226/
m8_sunset_preset_v61.json.
With --preset-v60, checks the v60 look (sixty-fourth
cut C group, preview v62: bright fringe
cloud_thin_center 0.815->0.820, cloud_lens_lit_center
0.850->0.855 amp 1.24->1.20, wing lo 0.67->0.68 span
0.66->0.64; mirror press sea_rough_floor 0.59->0.61,
sea_glitter_strength 1.55->1.45, wide 0.46->0.43;
band span held 1.24; metrics in advance64
m8_v62_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance64-20261226/
m8_sunset_preset_v60.json.
With --preset-v59, checks the v59 look (sixty-third
cut C group, preview v61: bright fringe
cloud_thin_center 0.810->0.815, cloud_lens_lit_center
0.845->0.850 amp 1.28->1.24, wing lo 0.66->0.67 span
0.68->0.66; mirror press sea_rough_floor 0.57->0.59,
sea_glitter_strength 1.65->1.55, wide 0.49->0.46;
band span held 1.24; metrics in advance63
m8_v61_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance63-20261226/
m8_sunset_preset_v59.json.
With --preset-v58, checks the v58 look (sixty-second
cut C group, preview v60: bright fringe
cloud_thin_center 0.805->0.810, cloud_lens_lit_center
0.840->0.845 amp 1.32->1.28, wing lo 0.65->0.66 span
0.70->0.68; mirror press sea_rough_floor 0.55->0.57,
sea_glitter_strength 1.75->1.65, wide 0.52->0.49;
band span held 1.24; metrics in advance62
m8_v60_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance62-20261226/
m8_sunset_preset_v58.json.
With --preset-v57, checks the v57 look (sixty-first
cut C group, preview v59: bright fringe
cloud_thin_center 0.800->0.805, cloud_lens_lit_center
0.835->0.840 amp 1.36->1.32, wing lo 0.64->0.65 span
0.72->0.70; mirror press sea_rough_floor 0.53->0.55,
sea_glitter_strength 1.85->1.75, wide 0.55->0.52;
band span held 1.24; metrics in advance61
m8_v59_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance61-20261226/
m8_sunset_preset_v57.json.
With --preset-v56, checks the v56 look (sixtieth
cut C group, preview v58: bright fringe
cloud_thin_center 0.795->0.800, cloud_lens_lit_center
0.830->0.835 amp 1.40->1.36, wing lo 0.63->0.64 span
0.74->0.72; mirror press sea_rough_floor 0.51->0.53,
sea_glitter_strength 1.95->1.85, wide 0.58->0.55;
band span held 1.24; metrics in advance60
m8_v58_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance60-20261226/
m8_sunset_preset_v56.json.
With --preset-v55, checks the v55 look (fifty-ninth
cut C group, preview v57: bright fringe
cloud_thin_center 0.790->0.795, cloud_lens_lit_center
0.825->0.830 amp 1.44->1.40, wing lo 0.62->0.63 span
0.76->0.74; mirror press sea_rough_floor 0.49->0.51,
sea_glitter_strength 2.05->1.95, wide 0.61->0.58;
band span held 1.24; metrics in advance59
m8_v57_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance59-20261226/
m8_sunset_preset_v55.json.
With --preset-v54, checks the v54 look (fifty-eighth
cut C group, preview v56: bright fringe
cloud_thin_center 0.785->0.790, cloud_lens_lit_center
0.820->0.825 amp 1.48->1.44, wing lo 0.61->0.62 span
0.78->0.76; mirror press sea_rough_floor 0.47->0.49,
sea_glitter_strength 2.15->2.05, wide 0.64->0.61;
band span held 1.24; metrics in advance58
m8_v56_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance58-20261226/
m8_sunset_preset_v54.json.
With --preset-v53, checks the v53 look (fifty-seventh
cut C group, preview v55: bright fringe
cloud_thin_center 0.780->0.785, cloud_lens_lit_center
0.815->0.820 amp 1.52->1.48, wing lo 0.60->0.61 span
0.80->0.78; mirror press sea_rough_floor 0.45->0.47,
sea_glitter_strength 2.25->2.15, wide 0.67->0.64;
band span held 1.24; metrics in advance57
m8_v55_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance57-20261226/
m8_sunset_preset_v53.json.
With --preset-v52, checks the v52 look (fifty-sixth
cut C group, preview v54: bright fringe
cloud_thin_center 0.775->0.780, cloud_lens_lit_center
0.810->0.815 amp 1.56->1.52, wing lo 0.59->0.60 span
0.82->0.80; mirror press sea_rough_floor 0.43->0.45,
sea_glitter_strength 2.35->2.25, wide 0.70->0.67;
band span held 1.24; metrics in advance56
m8_v54_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance56-20261226/
m8_sunset_preset_v52.json.
With --preset-v51, checks the v51 look (fifty-fifth
cut C group, preview v53: bright fringe
cloud_thin_center 0.770->0.775, cloud_lens_lit_center
0.805->0.810 amp 1.60->1.56, wing lo 0.58->0.59 span
0.84->0.82; mirror press sea_rough_floor 0.41->0.43,
sea_glitter_strength 2.45->2.35, wide 0.73->0.70;
band span held 1.24; metrics in advance55
m8_v53_metrics.json, worse disclosed there; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance55-20261226/
m8_sunset_preset_v51.json.
With --preset-v50, checks the v50 look (fifty-fourth
cut B group, preview v52: bright fringe
cloud_thin_center 0.765->0.770, cloud_lens_lit_center
0.800->0.805 amp 1.64->1.60, wing lo 0.57->0.58 span
0.86->0.84 (UL pale 5.95->5.94%, bright>185
2.02->2.01%, ll210 0.463->0.456%); mirror press
sea_rough_floor 0.39->0.41, sea_glitter_strength
2.55->2.45, wide 0.76->0.73 (nearshore bright>=230
4.127->3.776%); band span held 1.24 (t1 final, t2
half-step rejected pale worse); cream 6.41->6.42,
gradient 3.565->3.560, cloud-top dark 9.69->9.71
worse disclosed, lavender 0.0, teal 0/0, dark 12.04
held; 0 new fields, 8 changed values) in BOTH
sources against docs/reports/m8-m11-advance54-20261226/
m8_sunset_preset_v50.json.
With --preset-v49, checks the v49 look (fifty-third
cut B group, preview v51: bright fringe
cloud_thin_center 0.760->0.765, cloud_lens_lit_center
0.795->0.800 amp 1.68->1.64, wing lo 0.56->0.57 span
0.88->0.86 (UL pale 5.96->5.95%, lens 0.27->0.26%);
mirror press sea_rough_floor 0.37->0.39,
sea_glitter_strength 2.65->2.55, wide 0.79->0.76
(nearshore bright>=230 4.386->4.127%); band span held
1.24 (t2 span 1.26 rejected no band gain, t3
half-step fringe rejected negligible, t4 rejected
cr-edge worse, t1 final); cream 6.40->6.41,
gradient 3.572->3.565, cloud-top dark 9.66->9.69,
cr-edge within3 62.07->62.61 worse disclosed,
lavender 0.0, teal 0/0, dark 12.05->12.04; 0 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance53-20261226/
m8_sunset_preset_v49.json.
With --preset-v48, checks the v48 look (fifty-second
cut D group, preview v50: centre suspended band
cloud_base_mod_span 1.20->1.24 (t1 freq_x reshuffle
and t2 amp-up rejected: pale/lens/topdark worse,
cr-edge within3 62.93->70.69% straighter; t4 span
1.28 no gain over t3, t3 final; band dark<120
1.09 held, cr-edge within3 62.93->62.07%, std
6.68->6.69); bright fringe cloud_thin_center
0.755->0.760, cloud_lens_lit_center 0.79->0.795
amp 1.72->1.68, wing lo 0.55->0.56 span
0.90->0.88 (UL pale 6.00->5.96%, lens 0.29->0.27%);
mirror press sea_rough_floor 0.35->0.37,
sea_glitter_strength 2.75->2.65, wide 0.82->0.79
(nearshore bright>=230 4.587->4.386%); cream
6.38->6.40, lavender 0.0, gradient 3.575->3.572
worse disclosed, teal 0/0, dark 12.05 held,
cloud-top dark 9.61->9.66 worse disclosed; 0 new
fields, 9 changed values) in BOTH sources against
docs/reports/m8-m11-advance52-20261226/
m8_sunset_preset_v48.json.
With --preset-v47, checks the v47 look (fifty-first
cut M8 part, preview v49: bright fringe fragments
cloud_thin_center 0.745->0.755, cloud_lens_lit_center
0.78->0.79 amp 1.80->1.72, wing lo 0.54->0.55 span
0.92->0.90; mirror press sea_rough_floor 0.33->0.35,
sea_glitter_strength 2.9->2.75, wide 0.86->0.82;
cloud-base modulation held at v48 after trials t1-t5
rejected, t6 final; cream 6.38 held, lavender 0.0,
gradient 3.584->3.575 worse disclosed, teal 0/0,
dark 12.05 held, cloud-top dark 9.51->9.61 worse
disclosed, pale 6.05->6.00, lens 0.31->0.29,
nearshore bright>=230 4.760->4.587; 0 new fields,
8 changed values) in BOTH sources against
docs/reports/m8-m11-advance51-20261226/
m8_sunset_preset_v47.json.
With --preset-v46, checks the v46 look (fiftieth
cut M8 part, preview v48: centre suspended
detached dark band -- base heightfield spatial
modulation strengthened cloud_base_mod_span
1.10->1.20, center 0.62->0.66, amp 0.22->0.26
(t2 stronger 0.67/0.28 rejected: cr-edge within3
70.43% worse, gradient 3.565, pale 6.27, lens
0.38); cr-edge std 6.45->6.68, within3
69.17->62.93%, cols 133->116, centre-band
dark<120 1.26->1.09%, cloud-top dark<90
11.99->9.51%, UR 23.04->18.39%, base-edge
within3 30.66->32.12% worse disclosed, thinner
detached strip still hangs, slab/towers
unreadable); bright fringe fragments
cloud_thin_center 0.73->0.745, cloud_lens_lit_
center 0.765->0.78 amp 1.90->1.80, wing lo
0.51->0.54 span 0.98->0.92 (bright>185
2.11->2.06%, lens 0.34->0.31%, whitehole 9->8px,
ll210 0.521->0.490%, UL pale 5.85->6.05% worse
disclosed, fringe remains); mirror press
sea_rough_floor 0.31->0.33, sea_glitter_strength
3.1->2.9, wide 0.92->0.86 (bright>=230
4.891->4.760%, >=210 7.747->7.740%, central
dark 12.05 held, slabs still visible); cream
6.47->6.38%, lavender 0.0, gradient
3.593->3.584 worse disclosed; 0 new fields, 11
changed values) in BOTH sources against
docs/reports/m8-m11-advance50-20261226/
m8_sunset_preset_v46.json.
With --preset-v45, checks the v45 look (forty-ninth
cut M8 part, preview v47: centre-right detached
cloud-base dark band / base heightfield spatial
modulation -- NEW cloud_base_mod_freq_x/z
0.004/0.0004 (z-elongated base_mod_n so the ray
path does not average it out), cloud_base_mod_lo/
span 0.45/1.10 scaling the base_n/base_frag terms,
cloud_base_mod_center/amp 0.62/0.22 biased offset
lifting the base unevenly above the slab-bottom
clip (t1 unbiased offset-only rejected: cr-edge
within3 91.28% worse, pale 6.08; t5 gentler
rejected); cr-edge std 2.15->6.45, within3
90.79->69.17%, base-edge within3 42.96->30.66%,
cloud-top dark<90 18.48->11.99%, UR 31.30->23.04%,
band broken into undulating segments, plate still
dark slab/towers unreadable); left-lower fringe
cloud_thin_center 0.72->0.73, cloud_lens_lit_center
0.75->0.765 amp 2.00->1.90, wing lo 0.48->0.51
span 1.04->0.98 (UL pale 5.96->5.85%, bright>185
2.94->2.11%, lens frac>190 0.61->0.34%,
whitehole235 10->9px, fringe remains); mirror press
sea_rough_floor 0.29->0.31, sea_glitter_strength
3.3->3.1, wide 1.00->0.92 (bright>=230
4.931->4.891%, >=210 7.72->7.75% slightly worse
disclosed, central dark 12.05 held, slabs still
visible); cream 6.79->6.47%, lavender 0.0,
gradient 3.709->3.593 worse disclosed; 6 new
fields, 8 changed values) in BOTH sources against
docs/reports/m8-m11-advance49-20261226/
m8_sunset_preset_v45.json.
With --preset-v44, checks the v44 look (forty-eighth
cut M8 part, preview v46: cloud-base near-straight
dark band / base heightfield undulation --
cloud_base_n_amp 0.10->0.16, cloud_base_frag_amp
0.09->0.13, freqs held (lowering base_n freq
0.006->0.0045 + frag freq_x 0.030->0.024 rejected
t1/t2: UL pale 6.94/6.55%, gradient 3.724/3.693);
NEW cloud_base_flat_lo/hi -0.035/0.05 widening the
base_flat smoothstep gate from -0.01/0.025
(cloud-top dark<90 19.20->18.48%, UR 32.29->31.30%,
UR mean 102.92->103.49, base-edge std 11.95 held,
within-3px 43.41->42.96%, detached base strip still
near-straight, plate still dark slab/towers
unreadable); UL bright fringe cloud_thin_center
0.71->0.72, cloud_lens_lit_center 0.735->0.75 amp
2.15->2.00, wing lo 0.45->0.48 span 1.10->1.04
(UL pale 6.00->5.96%, bright>185 3.22->2.94%, lens
frac>190 0.77->0.61%, whitehole235 12->10px,
fringe remains); mirror press sea_rough_floor
0.27->0.29, sea_glitter_strength 3.6->3.3, wide
1.10->1.00 (bright>=230 4.998->4.931%, >=210
7.73->7.72%, central dark 12.05 held, slabs still
visible); cream 6.88->6.79%, lavender 0.0,
gradient 3.765->3.709 worse disclosed; 2 new
fields, 10 changed values) in BOTH sources against
docs/reports/m8-m11-advance48-20261226/
m8_sunset_preset_v44.json.
With --preset-v43, checks the v43 look (forty-seventh
cut M8 part, preview v45: right cloud-plate slab
structure -- cloud-base undulation cloud_base_n_amp
0.07->0.10, cloud_base_frag_amp 0.07->0.09, tower
flank carve cloud_tower_flank_center 0.42->0.40 amp
1.38->1.52 (cloud-top dark<90 19.29->19.20%, UR
32.42->32.29%, plate still dark slab/towers
unreadable); UL bright fringe cloud_thin_center
0.70->0.71, cloud_lens_lit_center 0.72->0.735 amp
2.30->2.15, wing lo 0.42->0.45 span 1.16->1.10
(UL pale 6.03->6.00%, bright>185 3.35->3.22%, lens
frac>190 0.91->0.77%, whitehole235 15->12px,
fringe remains); mirror press sea_rough_floor
0.25->0.27, sea_glitter_strength 3.9->3.6, wide
1.20->1.10 (bright>=230 5.005->4.998%, >=210
7.71->7.73% slightly worse disclosed, central dark
12.05 held, slabs still visible); cream 6.90->6.88%,
lavender 0.0, gradient 3.790->3.765 slightly worse
disclosed; 0 new fields, 12 changed values) in BOTH
sources against docs/reports/
m8-m11-advance47-20261226/m8_sunset_preset_v43.json.
With --preset-v42, checks the v42 look (forty-sixth
cut M8 part, preview v44: right cloud-plate slab /
tower readability -- tower freq_y increase rejected
(t1 0.00135 white holes lum>235 575px, t6 0.00125
32px vs v43 9px, freq_y held 0.0012); tower
structure + tower-top lighting cloud_tower_amp
1.05->1.15, cloud_tower_flank_amp 1.20->1.38,
cloud_top_lit_amp 0.44->0.54, cloud_ao_floor
0.56->0.60 (cloud-top dark<90 20.09->19.29%, UR
33.47->32.42%, plate still dark slab/towers
unreadable); UL bright broken edge cloud_thin_
center 0.69->0.70 amp 1.95->2.00, cloud_lens_lit_
center 0.705->0.72 amp 2.50->2.30, wing lo
0.38->0.42 span 1.24->1.16 (UL pale 6.02->6.03%
slightly worse disclosed, bright>185 3.42->3.35%,
lens frac>190 1.1->0.9%, fringe remains); mirror
press sea_rough_floor 0.23->0.25, sea_glitter_
strength 4.4->3.9, wide 1.35->1.20 (bright>=230
5.062->5.005%, central dark 12.05 held, slabs
still visible); cream 6.94->6.90%, lavender 0.0,
gradient 3.820->3.790 slightly worse disclosed,
whitehole235 9->15px; 0 new fields, 13 changed
values) in BOTH sources against docs/reports/
m8-m11-advance46-20261226/m8_sunset_preset_v42.json.
With --preset-v41, checks the v41 look (forty-fifth
cut M8 part, preview v43: tower-density vertical
structure -- tower/cheap_tower noise was xz-only
(constant 43.0 in y), tower column extruded
vertically into the dark plate slab; NEW
cloud_tower_freq_y 0.0012, tower=fbm(p.x*0.0019,
p.y*0.0012+43,p.z*0.0019), cheap_tower same
(cloud-top dark<90 23.39->20.09%, UR 36.54->
33.47%, UL pale 7.25->6.02%, bright>185 5.60->
3.42%, lens frac>190 5.5->1.1%; fin no longer
distinct, plate still dark slab/towers unreadable;
t1 freq_y 0.0016 white holes lum>235 1638px, t2
0.0009 pale 6.84, t3 wing freq_y 0.052 pale 7.07
all rejected, wing freq_y held 0.034); wing
contrast mean-preserving softer cloud_wing_lo
0.30->0.38, span 1.40->1.24, cloud_thin_center
0.675->0.69, amp 1.88->1.95, cloud_ao_floor
0.53->0.56; mirror press sea_rough_floor
0.21->0.23, sea_glitter_strength 5.0->4.4, wide
1.55->1.35 (bright>=230 5.144->5.062%, flat 0.33
held, central dark 12.03->12.05% disclosed, slabs
still visible); cream 7.36->6.94%, lavender 0.0,
gradient 3.820; 1 new field, 8 changed values)
in BOTH sources against docs/reports/
m8-m11-advance45-20261226/m8_sunset_preset_v41.json.
With --preset-v40, checks the v40 look (forty-fourth
cut M8 part, preview v42: pale-wing fin de-extrusion
-- wing_n was x/z-only noise extruded vertically;
NEW cloud_wing_freq_y 0.034, wing_n=fbm(p.x*0.052,
p.y*0.034+163,p.z*0.006); cloud_thin_center
0.66->0.675, amp 1.80->1.88 (UL pale 7.62->7.25%,
bright>185 5.87->5.60%, lens frac>190 5.7->5.5%,
fin still visible; t1 stronger wing contrast pale
8.17, t2 softer lens 6.0, t4 freq_y alone dark
25.17, t5 freq_y 0.027 pale 7.53, t7 thin 0.69/1.95
pale 7.01 but dark 24.75 all rejected); cloud-plate
dark callback -- cloud_ao_floor 0.46->0.53,
cloud_top_lit_amp 0.34->0.44 (cloud-top dark<90
24.62->23.39%, UR 37.48->36.54%); mirror press --
sea_rough_floor 0.18->0.21, sea_glitter_strength
6.4->5.0, wide 1.9->1.55 (bright>=230 5.203->
5.144%, bright>=210 8.33->7.96%, flat 0.33 held,
slabs still visible); cream 7.51->7.36%, lavender
0.0, gradient 3.816; 1 new field, 7 changed values)
in BOTH sources against docs/reports/
m8-m11-advance44-20261226/m8_sunset_preset_v40.json.
With --preset-v39, checks the v39 look (forty-third
cut M8 part, preview v41: pale-wing density-field
restructure -- NEW wing density contrast in
cloud_density wing_band=smoothstep(-0.05,0.08,dens)*
(1-smoothstep(0.30,0.58,dens)), wing_n=fbm(p.x*
0.052,163,p.z*0.006), dens*=mix(1.0,0.30+1.40*
wing_n,wing_band*(1-smoothstep(0.35,0.70,hf)));
cloud_thin_center 0.615->0.66, amp 1.58->1.80
(UL pale 7.49->7.62% slightly worse disclosed,
bright>185/lens frac>190 held, wing still visible;
t1 carve pale 9.24, t2 fill UR dark 49.88, t5
lens_lit carve dark 27.7, t6 top-gate, t7 low-freq
wing, t9/t10 haze/top-lift pale 7.99-8.22 all
rejected); cloud-top dark callback --
cloud_ao_floor 0.38->0.46, cloud_top_ambient_lift
0.55->0.75, cloud_haze_color (0.410,0.408,0.412)->
(0.395,0.395,0.398) (cloud-top dark<90 24.97->
24.62%, UR 38.07->37.48%); mirror press --
sea_rough_floor 0.17->0.18, sea_glitter_strength
7.6->6.4, wide 2.3->1.9 (bright>=230 5.389->
5.203%, flat 0.33 held, slabs still visible);
cream 7.58->7.51%, lavender 0.0, gradient 3.788;
10 new fields, 8 changed values) in BOTH sources
against docs/reports/m8-m11-advance43-20261226/
m8_sunset_preset_v39.json.
With --preset-v38, checks the v38 look (forty-second
cut M8 part, preview v40: deep-blue spot artifact
killed by lit=max(lit,0) clamp after cloud_temp_tint
in march_clouds (stacked thin/lens/mottle multipliers
could go negative; blue-spot px rows0-400 152->0;
t1/t2 warm cirrus/cool-tint/ambient edits worse
562/168 reverted); pale wing further fragmentation
-- cloud_thin_freq 0.026->0.028, center 0.60->0.615,
amp 1.50->1.58, cloud_lens_lit_freq_x 0.045->0.048,
center 0.69->0.705, amp 2.40->2.50 (UL pale 8.21->
7.49%, lens frac>190 6.1->5.7%, wing still visible);
dark wave band mirror press -- sea_rough_floor
0.15->0.17, sea_glitter_strength 8.5->7.6,
sea_glitter_wide_strength 2.6->2.3 (bright>=230
5.544->5.389%, flat 0.33 held, dark 12.02% held,
mirror slabs still visible); cream 7.64->7.58%,
lavender 0.03->0.0%, gradient 3.683->3.662 and
cloud-top/UR dark<90 worse disclosed; 0 new fields,
9 changed values + 1 clamp code line tri+Metal)
in BOTH sources against docs/reports/
m8-m11-advance42-20261226/m8_sunset_preset_v38.json.
With --preset-v37, checks the v37 look (forty-first
cut M8 part, preview v39: UL pale thin wing carve --
cloud_thin_center 0.52->0.60, cloud_thin_amp 1.15->
1.50, cloud_thin_freq 0.02->0.026 (UL pale 9.56->
8.21%, lens frac>190 6.4->6.1%, wing still visible);
lavender press-back 0.37->0.03% -- sky_zenith
(0.215,0.205,0.280)->(0.222,0.208,0.258),
cloud_ambient_top (0.375,0.360,0.375)->(0.382,0.362,
0.366), cloud_haze_color (0.40,0.405,0.42)->(0.410,
0.408,0.412); dark wave-face band -- sea_face_lum_
floor 0.27->0.285, sea_rough_floor 0.13->0.15
(central dark 12.40->12.02%, teal-grey near 0.83->
0.38%, flat 0.33 held; t1/t2 face floor 0.30 flat
0.56 rejected); cream 7.21->7.64% worse disclosed,
gradient 3.683; 0 new fields, 13 changed values)
in BOTH sources against docs/reports/
m8-m11-advance41-20261226/m8_sunset_preset_v37.json.
With --preset-v36, checks the v36 look (fortieth
cut M8 part, preview v38: cloud-plate dark rollback
-- cloud_ao_floor 0.18->0.38 dense-selective ambient
lift, cloud_base_dark_factor 0.62->0.70,
cloud_ambient_top (0.365,0.355,0.385)->(0.375,
0.360,0.375), cloud_haze_color (0.39,0.405,0.43)->
(0.40,0.405,0.42); cloud-top dark<90 30.08->22.16%
(v36-preview 22.71); almond left-edge further
fragmentation -- cloud_shape_frag freq_x 0.024->
0.042 center 0.50->0.54 amp 0.10->0.14, cloud_lens
freq_x 0.028->0.036 center 0.52->0.55 amp 0.90->
1.10, cloud_base_frag center 0.50->0.52 amp 0.05->
0.07, cloud_lens_lit freq_x 0.035->0.045 center
0.62->0.69 amp 1.90->2.40 (t4 fill-biased frag lens
frac>190 10.6, t5 carve centres 0.58 lavender 0.66
FAIL, t7 lens_lit 0.66/2.40 lavender 0.59 FAIL
recovered by warm ambient-top/haze); lens frac>190
6.8->6.4%, UL pale 11.80->9.56%, almond still
visible; lavender 0.17->0.37% worse disclosed,
cream 7.35->7.21%, gradient 3.035->3.645;
between-rocks dark teal-grey wave face --
sea_deep_color (0.008,0.04,0.06)->(0.016,0.038,
0.045), sea_trough_color (0.028,0.042,0.050)->
(0.040,0.045,0.045), sea_sss_near_scale 0.55->0.42,
sea_face_sky_zenith (0.315,0.34,0.368)->(0.335,
0.345,0.355), sea_near_face_chroma_cut 0.42->0.52,
sea_face_lum_floor 0.24->0.27, sea_shallow_near_
color (0.142,0.126,0.100)->(0.155,0.135,0.105);
nearshore teal-grey 15.46->0.83%, strong 1.43->0.0,
central 15.99->2.43%, central dark 14.33->12.40%;
0 new fields, 22 changed values) in BOTH sources
against docs/reports/m8-m11-advance40-20261226/
m8_sunset_preset_v36.json.
With --preset-v35, checks the v35 look (thirty-ninth
cut M8 part, preview v37: lens almond edge
fragmentation -- NEW shape contour frag shape +=
(shape_frag_n-cloud_shape_frag_center 0.50)*
cloud_shape_frag_amp 0.10, shape_frag_n=fbm(p.x*
cloud_shape_frag_freq_x 0.024,151,p.z*0.004) x-fast/
z-slow coherent; NEW lens edge band lens_band=
smoothstep(cloud_lens_band_rise_lo -0.35,rise_hi
-0.05,dens)*(1-smoothstep(fall_lo 0.05,fall_hi
0.35,dens)), dens += lens_band*(lens_n-cloud_lens_
center 0.52)*cloud_lens_amp 0.90*(1-smoothstep(
cloud_lens_hf_lo 0.40,hf_hi 0.75,hf)), lens_n=
fbm(p.x*0.028,141,p.z*0.004); NEW base contour frag
base_frag_n=fbm(p.x*cloud_base_frag_freq_x 0.030,
139,p.z*0.004), base_flat += (base_frag_n-0.50)*
cloud_base_frag_amp 0.05; NEW cheap lens shadow
dens += cheap_hole*(cheap_lens_n-cloud_cheap_lens_
center 0.30)*cloud_cheap_lens_amp 0.65*smoothstep(
0.08,0.55,hf); NEW lens lit frag lens_lit_w=
smoothstep(cloud_lens_lit_rise_lo 0.02,rise_hi
0.10,dens)*(1-smoothstep(fall_lo 0.55,fall_hi
1.05,dens)), lit *= 1+(lens_lit_n-cloud_lens_lit_
center 0.62)*cloud_lens_lit_amp 1.90*lens_lit_w,
lens_lit_n=fbm(p.x*cloud_lens_lit_freq_x 0.035,
p.y*0.007,137) (t1 isotropic dens frag frac>190
13.3 brightened, t2 centre 0.64 lavender 2.05
FAIL); lens frac>190 8.3->6.8%, UL pale
16.58->11.80%, almond notched still visible;
lavender 0.33->0.17% (edge fill covers zenith
gaps, no zenith change), cream 6.97->7.35% and
cloud-top dark<90 22.71->30.08% worse disclosed,
gradient 3.035; nearshore teal-grey -- NEW sss *=
mix(1,sea_sss_near_scale 0.55,sea_near_w), NEW
shallow=mix(shallow,sea_shallow_near_color
(0.142,0.126,0.100),sea_near_w*sea_shallow_near_
mix 0.85), sea_face_sky_zenith (0.29,0.335,0.385)
->(0.315,0.34,0.368), sea_near_face_chroma_cut
0.30->0.42 (t10 dark shallow central dark 17.26
FAIL); teal-grey 22.61->15.46%, teal px 0.0/0.0,
central dark 14.33%; pre-v35 defaults below name
older drift by value, frag/lens amps and band
edges 0 held, sss near scale 1.0 neutral, shallow
near mix 0 held) in BOTH sources against docs/
reports/m8-m11-advance39-20261226/
m8_sunset_preset_v35.json.
With --preset-v34, checks the v34 look (thirty-eighth
cut M8 part, preview v36: pale lens cheap/full
consistency -- cheap_tower=fbm(p.xz*cloud_tower_freq
0.0019,seed 43), cheap_tower_core=smoothstep(0.60,
0.74,cheap_tower), dens += cheap_hole*((cheap_tower
-0.50)*cloud_cheap_tower_amp 0.52+cheap_tower_core*
cloud_cheap_tower_core_amp 0.35)*smoothstep(0.08,
0.55,hf) band-gated only (t2 global 0.55/0.38 lens
frac>190 4.3% but central dark 15.38 FAIL), NEW
density floor dens=max(dens-cloud_dens_floor 0.05,
0)*cloud_dens_floor_scale 1.06 (t7 floor 0.10
lavender 0.57 FAIL), NEW base contour noise base_n
=fbm(p.xz*cloud_base_n_freq 0.006,seed 127),
base_flat += (base_n-0.50)*cloud_base_n_amp 0.07,
NEW thin-sheet lit thin_w=smoothstep(cloud_thin_
rise_lo 0.02,rise_hi 0.10,dens)*(1-smoothstep(
fall_lo 0.30,fall_hi 0.65,dens)), lit *= 1+(thin_n
-cloud_thin_center 0.52)*cloud_thin_amp 1.15*
thin_w, thin_n=fbm(p*cloud_thin_freq 0.02,seed
103); lens frac>190 9.6->8.3%, UL bright>185
14.65->12.98%, almond shape still visible; tower
alpha saturation -- NEW soft cap return cloud_dens_
cap 2.20*tanh(dens_out/2.20), cloud_alpha_coeff
0.011->0.0116, cloud_vert_grad_hi 0.71->0.67, NEW
column lit cloud_col=fbm(p.xz*cloud_col_freq
0.005,seed 97), lit *= 1+(cloud_col-0.50)*
cloud_col_amp 0.80*cloud_inner_w (t1 cap 1.05
gradient 2.745 detrend 2.64 washed, t17 no cap
dark<90 24.80); dark<90 22.73->22.71%, gradient
2.990->2.963, detrended column std 3.50->3.03
worse disclosed, towers still not readable;
nearshore mirror -- sea_rough_floor 0.09->0.13,
sea_spec_norm_gain 0.80->0.72, bright>=230
5.657->5.534% flat 0.33 held, slabs remain; cream
7.02->6.97, lavender 0.08->0.33 disclosed, central
dark 14.79->14.68; pre-v34 defaults below name
older drift by value, floor/base/col/thin/cheap-
tower amps and band edges 0 held, floor scale 1.0
neutral) in BOTH sources against docs/reports/
m8-m11-advance38-20261226/m8_sunset_preset_v34.json.
With --preset-v33, checks the v33 look (thirty-seventh
cut M8 part, preview v35: cloud-plate pale hole --
thin-sheet hole_band=smoothstep(cloud_hole_band_
rise_lo -0.30,rise_hi 0.05,dens)*(1-smoothstep(
fall_lo 0.30,fall_hi 0.75,dens)), dens += hole_band*
cloud_hole_amp 1.30*(hole_n-cloud_hole_center 0.42)*
(cloud_hole_hf_floor 0.35+cloud_hole_hf_amp 0.65*hf),
hole_n=fbm(p*cloud_hole_freq 0.045,seed 61) noise-
centred fill/breakup (positive-only fill brightened
the lens, t1 frac lum>190 9.5->16.5%), cheap-density
shadow fill dens_raw=(shape-thr)*8, cheap_hole=
smoothstep(cloud_cheap_hole_rise_lo -0.30,rise_hi
-0.05,dens_raw)*(1-smoothstep(fall_lo 0.05,fall_hi
0.30,dens_raw)), dens += cheap_hole*cloud_cheap_
hole_amp 0.17*(cloud_cheap_hole_hf_floor 0.15+
cloud_cheap_hole_hf_amp 0.85*hf) (t2 amp 0.85 wide:
dark<90 87.06 central dark 17.67 FAIL, t3 amp 0.30
dark<90 43.53 -- narrow/weak/hf-gated only); UL pale
18.01->16.60%, bright>185 15.76->14.65%, cloud-top
cream 8.29->7.58% dark<90 24.48->22.73%, lens shape
still visible; cumulus-tower contrast/flank erosion
-- cloud_tower_amp 0.90->1.05, core 0.58/0.76->
0.60/0.74, lift 0.65->0.76, NEW gap carve dens -=
(1-tower_core)*cloud_tower_gap_amp 0.42*smoothstep(
0.08,0.55,hf)*smoothstep(cloud_tower_gap_dens_lo
0.10,dens_hi 0.60,dens), NEW flank erosion dens -=
4*core*(1-core)*max(flank_n-cloud_tower_flank_
center 0.42,0)*cloud_tower_flank_amp 1.20*
smoothstep(0.08,0.55,hf), flank_n=fbm(p*cloud_
tower_flank_freq 0.017,seed 71), cloud_vert_grad_hi
0.74->0.71 (t8/t9 tower freq 0.0038/0.0028 dark<90
27.37/29.62 rejected); gradient 2.850->2.990 but
detrended column-mean std 3.68->3.50, towers still
not readable from below; horizon peach line --
sky_horizon (0.88,0.42,0.27)->(0.79,0.43,0.32),
sky_haze_add_strength 0.14->0.09, sky_band_desat_
amp 0.085->0.14; row-mean R-B max |dy| 25.87->
13.17, horizon band cream 28.50->15.10%, cream
8.94->7.02, lavender 0.00->0.08 disclosed, central
dark 14.70->14.79 margin 0.21; pre-v33 defaults
below name older drift by value, hole/cheap/gap/
flank amps and band edges 0 held) in BOTH sources
against docs/reports/m8-m11-advance37-20261226/
m8_sunset_preset_v33.json.
With --preset-v32, checks the v32 look (thirty-sixth
cut M8 part, preview v34: nearshore mirror geometry
-- NEW ridge domain warp ridge_p=p.xz+vec2(fbm(p*
sea_ridge_warp_freq 0.13,seed 83)-0.5,fbm(0.13,
seed 89)-0.5)*sea_ridge_warp_amp_m 2.0*sea_near_w
feeds slope-detail taps only (low-freq slope layer
unwarped: t3 both-layer warp dark<110 15.65 FAIL),
detail_freq *= mix(1,sea_near_detail_freq_mult
1.18,sea_near_w), slope_amp *= mix(1,
sea_near_slope_amp_scale 0.82,sea_near_w);
flat-bright blocks 0.56->0.33%, teal 0.10/0.06->
0.03/0.01, nearshore grad_dx 8.513->9.042,
bright>=230 5.647->5.704% slightly worse, dark
14.56->14.70; cloud cumulus-tower prototype --
NEW tower_core=smoothstep(cloud_tower_core_lo
0.58,cloud_tower_core_hi 0.76,tower), dens +=
tower_core*cloud_tower_lift_amp 0.65*smoothstep(
cloud_tower_hf_lo 0.08,cloud_tower_hf_hi 0.55,hf),
density vertical gradient dens *= mix(
cloud_vert_grad_lo 0.88,cloud_vert_grad_hi 0.74,
hf), tower-top erosion dens -= max(top_ero-
cloud_top_ero_center 0.40,0)*cloud_top_ero_amp
1.40*smoothstep(cloud_top_ero_hf_lo 0.45,
cloud_top_ero_hf_hi 0.85,hf)*(1-
cloud_top_ero_core_keep 0.65*tower_core),
top_ero=fbm(p*cloud_top_ero_freq 0.009,seed 41);
rows0-179 dark<90 35.59->24.48%, mean lum
118.27->125.04, gradient 2.584->2.850, cream
rows0-179 7.74->8.29% worse disclosed, slab
still a dark plate right / pale lens left, no
readable cumulus towers; horizon thin bright
orange line softened -- sky_horizon (1.10,0.415,
0.205)->(0.88,0.42,0.27), sky_horizon_band_hi
0.011->0.014, sky_haze_add_strength 0.24->0.14,
sky_band_desat_rise 0.008->0.004; off-sun row-
mean R-B max |dy| rows455-514 45.20->25.87,
horizon band cream 41.21->28.50%, total cream
9.89->8.94; pre-v32 defaults below name older
drift by value, warp/lift/erosion 0 and freq
mult/amp scale/vert grad 1.0 neutral held) in
BOTH sources against docs/reports/
m8-m11-advance36-20261226/m8_sunset_preset_v32.json.
With --preset-v31, checks the v31 look (thirty-fifth
cut M8 part, preview v33: nearshore white mirror
patches -- specular energy normalization: NEW rough
floor sea_rough_floor 0.09, narrow-lobe band-pass
norm sea_spec_norm=pow(rough/sea_spec_norm_ref 0.21,
sea_spec_norm_exp_lo 1.6)*pow(0.21/max(rough,0.21),
sea_spec_norm_exp_hi 2.0)*sea_spec_norm_gain 0.80,
wide-lobe norm sea_spec_wide_norm=pow(
sea_spec_wide_norm_ref 0.16/max(rough,0.16),
sea_spec_wide_norm_exp 1.0); bright>=230 6.364->
5.647%, flat-bright blocks 0.56 held, nearshore
grad_dx 8.707->8.513, teal 0.10/0.06, dark 14.56;
cloud cream lower edge -- NEW sun_tint *= mix(1,
cloud_base_cool_tint (0.88,0.98,1.14),
cloud_base_cool_amp 0.35*(1-cloud_vert_w)); cream
rows0-179 9.42->7.74%, top-third 10.39->8.18, sky
cream 7.14->6.85, gradient 2.584, lavender 0.00,
cloud-top dark<90 35.42->35.59 slightly worse
disclosed; pale horizon saturation small step --
sky_horizon_sat_floor 0.85->0.87, sky_band_desat_amp
0.092->0.085, horizon band R-B 31.84->32.28, band
cream 35.93->41.21 threshold cliff disclosed; total
cream 10.22->9.89; pre-v31 defaults below name older
drift by value, norm exps/amp 0 and gain/tint 1
neutral held) in BOTH sources against docs/reports/
m8-m11-advance35-20261226/m8_sunset_preset_v31.json.
With --preset-v30, checks the v30 look (thirty-fourth
cut M8 part, preview v32: nearshore flat-bright
mirror-block callback -- patch roughness asymmetric
NEW sea_near_patch_rough_lo_amp 0.22 low side /
sea_near_patch_rough_amp 0.55 high side,
sea_near_patch_normal_amp 0.85->0.40, face
0.95/1.02, sea_near_slope_boost 0.70->0.42;
flat-bright blocks 0.89->0.56%, nearshore grad_dx
9.282->8.707, teal 0.10/0.06, dark 14.56,
bright>=230 5.623->6.364% worse disclosed; sand
ripple spatial envelope -- NEW sand_ripple_env_n=
fbm(p.x*sand_ripple_env_freq_x 0.35,71,p.z*
sand_ripple_env_freq_z 0.05), sand_ripple_env=mix(
sand_ripple_env_lo 0.55,sand_ripple_env_hi 1.82,
env_n) on both ripple normals, wind streak albedo
*mix(sand_wind_env_floor 0.35,1,env_n); col-mean
variance ratio 0.1902->0.1870, row-mean ratio
0.0173->0.0182 slightly worse disclosed; cloud
base-dark/top-light continuity -- NEW cloud_vert_w=
smoothstep(cloud_vert_lo 0.04,cloud_base_dark_height
0.80,hf) drives ambient mix(cloud_base_dark_factor
0.62,1,cloud_vert_w) and hf gradient 0.34*
(cloud_vert_w-0.32), cloud_top gate 0.38/0.88,
cloud_mottle_amp 1.38; rows0-179 dark<90
35.86->35.42, gradient 2.587, lavender 0.00;
pre-v30 defaults below name older drift by value,
rough_lo inherits the symmetric rough_amp) in BOTH
sources against docs/reports/
m8-m11-advance34-20261226/m8_sunset_preset_v30.json.
With --preset-v29, checks the v29 look (thirty-third
cut M8 part, preview v31: top cloud soft-slab
flat-dark interior -- NEW cloud_lt_sharp=pow(lt,
cloud_lt_sharp_pow 1.08) feeds direct/top-lit/
bounce/ambient shadow mix (self-shadow depth),
NEW cloud_mottle=fbm(xz*cloud_mottle_freq 0.018,
y*cloud_mottle_freq_y 0.008,seed 53),
cloud_inner_w=clamp(dens*cloud_inner_dens_scale
0.85)*(cloud_inner_base_w 0.45+0.55*cloud_top_w),
lit *= 1+(cloud_mottle-cloud_mottle_center 0.39)*
cloud_mottle_amp 1.30*cloud_inner_w, NEW hf
gradient lit *= 1+cloud_hf_grad_amp 0.30*(hf-
cloud_hf_grad_center 0.18)*cloud_inner_w*(
cloud_hf_grad_lt_floor 0.35+0.65*cloud_lt_sharp);
rows0-179 dark<90 36.40->35.86, grad dx
2.035->2.084, gradient 2.511->2.598, lavender
0.00; nearshore mirror blocks -- NEW near_patch=
fbm(p.x*sea_near_patch_freq_x 0.38,59,p.z*
sea_near_patch_freq_z 0.60), gradient taps
sea_near_patch_tap_m 0.35, normal tilt
sea_near_patch_normal_amp 0.85*sea_near_w,
refl_desat += sea_near_patch_desat_amp 0.18*
sea_near_w*near_patch, face_lift *= mix(1,mix(
sea_near_patch_face_lo 0.92,sea_near_patch_face_hi
1.04,near_patch),sea_near_w), rough *= mix(1,
mix(1-sea_near_patch_rough_amp 0.55,1+0.55,
near_patch),sea_near_w), sea_near_slope_boost
0.45->0.70; nearshore grad_dx 8.770->9.282,
bright>=230 6.237->5.623%, flat-bright blocks
0.56->0.89% worse disclosed, teal 0.19/0.09,
dark 14.59->14.49; sand ripple regularity -- NEW
direction-field warp sand_q=p.xz+vec2(fbm(p.xz*
sand_dir_warp_freq 0.13,seed 63)-0.5,fbm(p.xz*
0.13,seed 67)-0.5)*sand_dir_warp_amp_m 3.0 feeds
wind streak coords + both ripple phases; sand
row-mean variance ratio 0.0297->0.0173; pre-v29
defaults below name older drift by value) in BOTH
sources against docs/reports/
m8-m11-advance33-20261226/m8_sunset_preset_v29.json.
With --preset-v28, checks the v28 look (thirty-second
cut M8 part, preview v30: sun coin sticker -- disc
feather edge_lo 0.99993->0.99991, rim feather
strength/exp 0.30/0.60->0.55/0.45 (limb dissolves
toward sky/aureole colour), NEW atmospheric edge
scatter sun_edge_scatter_w=exp(-max(0.99995-sd_disc,
0)/sun_edge_scatter_width_sd 0.000032)*(1-sun_disc),
col += sun_edge_scatter_color (1.0,0.42,0.18)*
sun_edge_scatter_amp 0.09*w, disc strength
5.15->5.70, disc glow (1.0,0.45,0.17)/1.55, moat
fill amp 0.82->0.76, aureole wide/mid/inner/core
0.055/0.044/0.040/0.055; annuli r8-15 plateau ~220,
moat +0.11->+0.31 near 0, ring-core -7.19->-5.04,
core sat 0.459->0.526; cloud soft-slab structure --
density vertical anisotropy inverted: billow freq_y
0.0054->0.0030, erosion freq_y 0.031->0.021, edge
freq_y 0.084->0.058, inner freq_y 0.048->0.034, NEW
tower column tower=fbm(xz*cloud_tower_freq 0.0019,
seed 43) dens += (tower-cloud_tower_center 0.50)*
cloud_tower_amp 0.90*smoothstep(cloud_tower_hf_lo
0.08,cloud_tower_hf_hi 0.55,hf) full density only;
base-shape aniso y 0.0038 kept (lowering it
reshuffled cheap-density cloud shadow, t1/t2 FAIL);
rows0-179 dark<90 40.70->36.40%, gradient
2.572->2.511, lavender 0.00; nearshore glitter
harsh -- sea_near_rough_boost 0.72->1.35, narrow
glitter strength 13.5->8.5, wide lobe rough mult
3.0->4.4 strength 2.8->2.6; nearshore bright>=230
7.175->6.237%, grad_dx 8.769->8.770 held, sea cream
1.42->1.70; pre-v28 defaults below name older drift
by value) in BOTH sources against docs/reports/
m8-m11-advance32-20261226/m8_sunset_preset_v28.json.
With --preset-v27, checks the v27 look (thirty-first
cut M8 part, preview v29: nearshore glass mauve --
NEW sea_near_w=1-smoothstep(sea_near_gate_lo_m 35,
sea_near_gate_hi_m 90,t) gates slope detail amp
*(1+sea_near_slope_boost 0.45*w), face normal soften
*(1-sea_near_soften_cut 0.45*w), refl_desat +=
sea_near_desat_boost 0.16*w, face chroma
*(1-sea_near_face_chroma_cut 0.30*w), glitter rough
*(1+sea_near_rough_boost 0.72*w); nearshore sat
0.086->0.078, grad_dx 6.09->8.77, teal 0.02->0.10;
sun moat ring -- disc feather edge_lo 0.99983->
0.99993 (dark limb colour no longer spreads to
r~21px), NEW moat fill sun_moat_w=1-smoothstep(
sun_moat_fall_lo 0.62,sun_moat_fall_hi 0.92,sun_mu),
disc += sun_moat_fill_color (1.0,0.55,0.24)*
sun_moat_fill_amp 0.82*w, disc strength 3.60->5.15,
limb floor 0.44->0.76, edge colour (0.97,0.13,0.03),
disc glow 1.60/exp3.60, vgrad 0.32->0.24, lower
extinct 0.22->0.13, rim feather 0.38->0.30, aureole
wide/mid/inner/core 0.050/0.040/0.038/0.06; annuli
r0-4..r45-80 monotone bar +0.11 plateau, ring-core
+7.7->-7.19, moat +11.48->+0.11; cloud soft-slab
black top -- frame-top slab seen from below, NEW
cloud_top_w=smoothstep(cloud_top_gate_lo 0.45,
cloud_top_gate_hi 0.85,hf), ambient
*(1+cloud_top_ambient_lift 0.55*w*(1-ao)), NEW
cloud_top_lit=sun_tint*cloud_top_lit_amp 0.34*w*
(cloud_top_lit_lt_floor 0.35+0.65*lt)*powder-mix,
NEW shadow bounce cloud_bounce=cloud_bounce_color
(0.55,0.42,0.34)*cloud_bounce_amp 0.06*(1-lt)*(1-w),
ambient base (0.065,0.062,0.075), ambient top
(0.365,0.355,0.385), base dark 0.40->0.48; rows0-179
dark<90 53.39->40.70%, gradient 2.776->2.572,
lavender 0.09->0.00; pre-v27 defaults below name
older drift by value) in BOTH sources against docs/
reports/m8-m11-advance31-20261226/
m8_sunset_preset_v27.json.
With --preset-v26, checks the v26 look (thirtieth
cut, preview v28: horizon band cream callback --
NEW sky_band_w window smoothstep(0,sky_band_desat_rise
0.008,h)*(1-smoothstep(sky_band_desat_lo 0.055,
sky_band_desat_hi 0.11,h)) after the saturation mix,
col desaturated toward its lum by sky_band_desat_amp
0.092 and darkened by sky_band_dark_amp 0.085 inside
the window (true horizon line h<0.008 kept saturated,
lum gradient above the band untouched); sun disc
depth -- NEW refraction squash sun_refr_squash 1.18
(disc/mu from sd_disc on a vertically stretched dir,
oblate disc, glow stays circular), limb lift/exp/
floor 0.14/0.85/0.48->0.08/1.15/0.44, disc glow
colour (1.0,0.50,0.20) strength 0.55->0.95 exp
3.40->5.00 (hot centre), vgrad extinction
0.26->0.32, NEW lower-limb extinction
sun_lower=clamp((SUN_DIR.y-dir.y)*
sun_lower_extinct_scale 55.0,0,1), disc *=
(1-sun_lower_extinct_amp 0.22*sun_lower^2) reddened
toward fixed (1.0,0.72,0.55) ratios, glow mid/inner/
core strengths 0.13/0.20/0.28->0.10/0.13/0.17 (ring
r15-25 excess over core 16.4->7.7 lum, still brighter
than the disc); mauve sea anisotropy -- detail_patch
freq split sea_detail_patch_freq_x/z 0.07/0.26 (was
isotropic sea_detail_patch_freq 0.16, patches
x-elongated), detail freq var 0.45->0.62, amp var
0.28->0.34, NEW slope detail freq mults
sea_detail_freq_x_mult 1.55 / sea_detail_freq_z_mult
0.58 on all three slope taps, face_patch freq split
sea_face_patch_freq_x/z 0.18/0.38 (was isotropic
sea_face_patch_freq 0.30), face normal soften
0.46->0.42; pre-v26 defaults below name older drift
by value, split-freq defaults inherit the old
isotropic field) in BOTH sources against docs/reports/
m8-m11-advance30-20261226/m8_sunset_preset_v26.json.
With --preset-v25, checks the v25 look (twenty-ninth
cut, preview v27: flat rose-grey sky vertical gradient
-- zenith blend smoothstep(0.07,0.38)->NEW
sky_zenith_blend_lo/hi 0.065/0.34, NEW luminance
gradient col*=1-sky_grad_dark_amp 0.12*smoothstep(
sky_grad_dark_lo 0.03,sky_grad_dark_hi 0.30,h) after
the saturation mix, sky_mid darkened (0.488,0.346,
0.312), band colour (0.537,0.368,0.320), sky_zenith
warmed (0.215,0.205,0.280) lavender guard, sat floor
0.84->0.85; cloud shadow colour temperature -- NEW
lit*=mix(cloud_shadow_tint (0.995,1.0,1.008),
cloud_lit_tint (1.010,1.0,0.990),lt) in march_clouds
(shadow cool / lit warm, subtle: strong tint and
zenith blend hi<=0.30 both blew lavender via
semi-transparent cloud over darker blue sky), cirrus
shadow/lit temp spread widened; small flat gold-coin
sun -- disc enlarged sun_disc_edge_lo 0.99991->
0.99983 / edge_hi 0.99998->0.99995 (sun_mu ref
follows edge_hi, wider atmospheric soft edge), rim
feather strength 0.26->0.38 exp 0.35->0.60, limb
lift/floor 0.22/0.58->0.14/0.48, edge/disc colours
deepened, disc strength 3.45->3.60, disc glow
0.55/exp3.40, vgrad extinction 0.18->0.26, glow
mid/inner/core strengths 0.15/0.24/0.34->
0.13/0.20/0.28; mauve smooth sea -- NEW
detail_patch=fbm(p.xz*sea_detail_patch_freq 0.16,
27.0), detail_freq=2.30*mix(1-sea_detail_freq_var
0.45,1+0.45,detail_patch) drives slope detail fbm
frequency, slope_amp*=mix(1-sea_detail_amp_var 0.28,
1+0.28,detail_patch), face normal soften 0.50->0.46,
face lum floor/gain 0.22/1.20->0.24/1.26; pre-v25
defaults below name older drift by value) in BOTH
sources against docs/reports/
m8-m11-advance29-20261226/m8_sunset_preset_v25.json.
With --preset-v24, checks the v24 look (twenty-eighth
cut, preview v26: horizon pale rose-cream band narrowed
+ saturation gradient -- sky_horizon_band_hi 0.016->
0.011, sky_horizon_band_lo 0.055->0.034,
sky_horizon_band_mid_hi 0.10->0.070, band colour
sky_horizon_band_color (0.53,0.36,0.32)->(0.53,0.365,
0.325), sky_mid (0.50,0.35,0.31)->(0.495,0.35,0.315),
sky_zenith warmed (0.175,0.185,0.295) lavender guard,
haze add sky_haze_add_strength 0.26->0.24, NEW
saturation gradient col=mix(vec3(sky_lum),col,mix(1,
sky_horizon_sat_floor 0.84,smoothstep(
sky_horizon_sat_lo 0.010,sky_horizon_sat_hi 0.080,h)))
after the haze add (full saturation only at the true
horizon, lum preserved); sun aureole ring r15-25
brighter than the disc -- glow radial curve steepened
NEW sun_glow_wide/mid/inner/core_exp 6/24/110/420->
10/200/1100/4200 with strengths 0.085/0.17/0.26/0.34->
0.085/0.15/0.24/0.34, HG forward lobe concentrated
sun_fwd_g 0.88->0.98 sun_fwd_strength 0.0038->
0.00010 (centre value held, radial decay far faster),
disc lum lifted sun_disc_strength 3.10->3.45,
sun_disc_color G 0.135->0.170, disc glow colour
(1.0,0.48,0.14) strength 0.40->0.48; slate wave face
roughness spatial variation -- NEW rough_patch=
fbm(p.xz*sea_rough_patch_freq 0.55,19.0) drives
glitter rough *=mix(1-sea_rough_patch_amp 0.55,
1+0.55,rough_patch), reflection desat *=mix(1-
sea_rough_desat_var 0.22,1+0.22,rough_patch) and
face_grad+= (0.5-rough_patch)*
sea_face_rough_grad_shift 0.24 (rough patches reflect
warm horizon, smooth patches cool zenith), face lum
floor/gain sea_face_lum_floor 0.20->0.22 /
sea_face_refl_gain 1.12->1.20 (dark<110 callback); pre-v24
defaults below name older drift by value) in BOTH
sources against docs/reports/
m8-m11-advance28-20261226/m8_sunset_preset_v24.json.
With --preset-v23, checks the v23 look (twenty-seventh
cut, preview v25: pale flat yellow-coin sun governance --
disc brightness/saturation hierarchy sun_disc_strength
2.22->3.10, sun_disc_color (1.0,0.135,0.024), edge colour
sun_disc_edge_color (0.98,0.105,0.020), limb
sun_limb_lift 0.28->0.22 / sun_limb_floor 0.66->0.58,
disc warm core sun_disc_glow_color (1.0,0.40,0.13)
strength 0.40 exp 2.60, rim feather strength 0.45->0.26
gain 0.88->0.92, disc edge sun_disc_edge_lo
0.99988->0.99991; cream aureole feather tightened --
glow lobes sun_glow_wide/mid/inner/core_strength
0.085/0.17/0.26/0.34, HG forward-scattering warm core
sun_fwd_g 0.84->0.88 sun_fwd_strength 0.0060->0.0038;
slate grey-violet wave face -- reflection sky sampling
segmented three-stop face_sky=mix(sea_face_sky_horizon
(0.54,0.37,0.36), sea_face_sky_mid (0.44,0.37,0.355),
smoothstep(0,sea_face_grad_mid 0.45,face_grad)) then
->sea_face_sky_zenith (0.29,0.335,0.385) by
smoothstep(0.45,1,face_grad), mid G lifted against the
mauve dip, B held up, sea_face_chroma 1.12->1.10,
sea_refl_mauve_g_lift 0.28->0.40, sea_refl_desat_near/
far 0.14/0.39, sea_refl_rb_cap 0.40->0.37, sea_sss_color
(0.024,0.068,0.056), sea_face_lum_floor 0.20 /
sea_face_refl_gain 1.12; pre-v23 defaults below name
older drift by value) in BOTH sources against
docs/reports/m8-m11-advance27-20261226/
m8_sunset_preset_v23.json.
With --preset-v22, checks the v22 look (twenty-sixth
cut, preview v24: sun sticker-outline governance --
rim feather hue bridge sun_disc_col=mix(col*
sun_rim_feather_gain 0.88, sun_disc_col, 1-
sun_rim_feather_strength 0.45*(1-pow(sun_mu,
sun_rim_feather_exp 0.35))) so the rim colour
converges to the aureole colour, disc feather
widened sun_disc_edge_lo 0.99992->0.99988, limb
sun_limb_lift 0.24->0.28 / sun_limb_floor
0.62->0.66, edge colour sun_disc_edge_color
(0.95,0.135,0.030), disc glow strength/exp
0.42/2.2->0.38/1.9, aureole glow inner/core
0.44/0.85->0.38/0.66, sun_fwd_strength
0.0065->0.0060; horizon cream sky band --
segmented gradient sky_horizon -> rose-grey
stratum sky_horizon_band_color (0.53,0.36,0.32)
by smoothstep(0,sky_horizon_band_hi 0.016,h),
plateau, -> sky_mid by smoothstep(
sky_horizon_band_lo 0.055,sky_horizon_band_mid_hi
0.10,h) completing below the top third, sky_zenith
warmed (0.165,0.18,0.298) as lavender guard,
horizon haze add sky_haze_add_strength 0.30->0.26;
slate reflection de-grey, B-preserving --
face_sky=mix(vec3(face_lum),face_sky,
sea_face_chroma 1.12), sea_face_sky_horizon
(0.54,0.36,0.335) (R up G down B held),
sea_face_sky_zenith (0.305,0.335,0.39),
sea_refl_desat_far 0.42->0.40, sea_refl_rb_cap
0.44->0.40; pre-v22 defaults below name older
drift by value) in BOTH sources against
docs/reports/m8-m11-advance26-20261226/
m8_sunset_preset_v22.json.
With --preset-v21, checks the v21 look (twenty-fifth
cut, preview v23: flat orange coin sun governance --
disc-internal glow gradient sun_disc_col +=
sun_disc_glow_color (1.0,0.58,0.26)*
sun_disc_glow_strength 0.42*pow(sun_mu,
sun_disc_glow_exp 2.2), limb curve steepened
sun_limb_lift 0.30->0.24 / sun_limb_exp 0.50->0.85,
sun_disc_strength 2.18->2.22, brightness floor
sun_limb_floor 0.64->0.62, vertical atmospheric
extinction sun_vgrad=clamp(0.5+(dir.y-SUN_DIR.y)*
sun_disc_vgrad_scale 79.0,0,1), disc *= (1-
sun_disc_vgrad_strength 0.18*(1-sun_vgrad)) *
mix((1.0,0.68,0.48),(1,1,1),sun_vgrad) (fixed
channel ratios, lower limb dimmer/redder); cream
halo narrowed -- broad glow lobes sun_glow_wide/
mid/inner/core_strength 0.12/0.28/0.55/1.10 ->
0.09/0.20/0.44/0.85, energy moved into an HG
atmospheric forward-scattering lobe sun_fwd=
sun_fwd_strength 0.0065*(1-sun_fwd_g 0.84^2)/
(1+0.84^2-2*0.84*sd)^1.5 added as SUN_COL*sun_fwd;
central slate wave face -- reflection colour follows
the view-angle fresnel curve face_fcurve=
pow(clamp(fres,0,1),sea_face_fres_exp 0.60):
face_grad=clamp(face_grad*(1-sea_face_fres_grad_mix
0.38)+(1-face_fcurve)*0.38,0,1) (grazing facets
reflect warm horizon, steep faces cool zenith),
face_lift*=mix(sea_face_fres_floor 0.78,1,
face_fcurve) (was mix(0.90,1,fres)), compensated by
sea_face_refl_floor 0.72->0.82, sea_face_lum_floor
0.17->0.19 and sea_face_refl_gain 1.04->1.10;
pre-v21 defaults
below name older drift by value) in BOTH sources
against docs/reports/m8-m11-advance25-20261226/
m8_sunset_preset_v21.json.
With --preset-v20, checks the v20 look (twenty-fourth
cut, preview v22: sun egg-yolk ring governance --
limb curve lifted/smoothed sun_limb=sun_limb_lift 0.30
+(1-0.30)*pow(sun_mu,sun_limb_exp 0.50) (was
pow(mu,0.85) to zero at the limb), edge colour
sun_disc_edge_color (0.93,0.115,0.024) pulled toward
the core sun_disc_color (1.0,0.150,0.030) (was deep
orange-red (0.78,0.07,0.012) ring around a yellow-
orange (1.0,0.17,0.032) core), sun_disc_strength
2.25->2.18, brightness floor sun_limb_floor
0.50->0.64, so the disc gradient is continuous
(core-r4-8 hue gap 6.71->1.85deg, lum drop
15.55->4.05); foreground wide sand-dune bands --
wind-streak wavelength scales with distance:
wind_dist_scale=clamp(pow(sand_wind_dist_ref_m 11.0/
max(t,2.0),sand_wind_dist_exp 0.55),1.0,
sand_wind_dist_max 2.40) multiplies the near streak
and near ripple phase, coarse/fine streaks and the
coarse ripple phase scale by wind_coarse_scale=
mix(1,wind_dist_scale,sand_wind_coarse_dist_mix
0.85*wind_near_gate); coarse near weight
sand_wind_coarse_near_weight 0.30->0.10, near weight
sand_wind_near_weight 0.48->0.58, coarse ripple
sand_ripple_coarse_near_scale 0.35->0.14, near
ripple sand_ripple_near_amp 0.55->0.72 (near row-
profile std 4.69->4.17, FFT HF<12px share
0.055->0.073); central dark<110 callback -- wave-
face reflection brightness up: face_lift base
sea_face_refl_floor 0.62->0.72, face_col=
face_sky*(max(refl_lum,sea_face_lum_floor 0.17)/
face_lum)*sea_face_refl_gain 1.04 (was refl_lum*
0.94, no floor), face_lift modulation
mix(sea_face_fres_floor 0.90,1,fres)*(1+(slope_n0-
0.5)*sea_face_slope_var 0.48) (was 0.85/0.72);
central dark<110 18.04->15.34% (<=17), cream
20.70->20.07% (<=22); pre-v20 defaults below name
older drift by value) in BOTH sources against
docs/reports/m8-m11-advance24-20261225/
m8_sunset_preset_v20.json.
With --preset-v19, checks the v19 look (twenty-third
cut, preview v21: sun disc core orange + limb darkening
-- disc no longer additive over the cream sky/glow
(which ACES-clipped to pale cream) but blended
col=mix(col,sun_disc_col,sun_disc*sun_disc_blend 0.96),
sun_disc_col=mix(sun_disc_edge_color (0.78,0.07,0.012)
deep orange-red, sun_disc_color (1.0,0.17,0.032) bright
orange, sun_limb)*sun_disc_strength 2.25 (was additive
(1.0,0.42,0.16)*5.5), sun_limb=pow(sun_mu,
sun_limb_exp 0.85) with sun_mu=sqrt(1-(1-sd)/(1-
sun_disc_edge_hi)) the disc-normalised limb cosine,
brightness mix(sun_limb_floor 0.50,1,sun_limb) (was
0.72 over the feather); foreground sand scale down --
near wind-streak layer sand_wind_near_freq 9.50 (z
coeff, x coeff fixed -1.90, bend offset fixed multiple
2.40 of sand_wind_bend_amp) gated by wind_near_gate=
exp(-max(t-sand_wind_near_start_m 11.0,0)*
sand_wind_near_decay 0.14), streak mix coarse weight
0.72->sand_wind_coarse_near_weight 0.30 in the gate
plus (wind_near-0.5)*sand_wind_near_weight 0.48*gate,
near ripple phase sand_ripple_near_freq 7.20 (x coeff
fixed 0.90) at sand_ripple_near_amp 0.55*gate with the
coarse ripple scaled by mix(1,
sand_ripple_coarse_near_scale 0.35,gate); central
slate wave-face -- face-lift target no longer neutral
refl_lum grey but a sky-gradient reflection
face_sky=mix(sea_face_sky_horizon (0.47,0.385,0.335),
sea_face_sky_zenith (0.325,0.335,0.37), face_grad=
smoothstep(sea_face_grad_lo 0.02,sea_face_grad_hi
0.42,refl.y)) plus dispersion offset (0.145,0,0.035)*
face_disp (fixed horizon-zenith channel differences,
R sampled lower/warmer, B higher/cooler), face_disp=
sea_face_dispersion 0.18*(0.5+0.5*face_patch),
face_col=face_sky*(refl_lum/face_lum)*
sea_face_refl_gain 0.94 (brightness preserved, hue
from incidence), face_lift modulated by
mix(sea_face_fres_floor 0.85,1,fres)*(1+(slope_n0-
0.5)*sea_face_slope_var 0.72); pre-v19 defaults below
name older drift by value) in BOTH sources against
docs/reports/m8-m11-advance23-20261225/
m8_sunset_preset_v19.json.
With --preset-v18, checks the v18 look (twenty-second
cut, preview v20: left-reef flat-white foam / paste --
foam thickness noise foam_thick_freq 3.20, gate
foam_thick_lo/hi 0.32/0.72 over foam_thick*
foam_thick_noise_weight 0.55 + foam_tex*(1-0.55),
alpha scaled by mix(foam_thin_alpha_floor 0.58,1,gate),
thin foam tinted toward wet-sand foam_wet_tint
(0.52,0.40,0.30) via mix(foam_wet_tint_floor 0.52,1,
gate); wind-streak corduroy -- direction bend
sand_wind_bend_freq 0.22 / sand_wind_bend_amp 0.80
(x/fine/ripple offsets fixed multiples 0.42/0.54/1.62/
1.80 of the amp), frequency jitter sand_wind_fjit_freq
0.16 / sand_wind_freq_jitter 0.70; washed sun -- glow
lobes sun_glow_wide/mid/inner/core_strength 0.12/0.28/
0.55/1.10 (was 0.14/0.30/1.5/2.8), disc edge
sun_disc_edge_lo/hi 0.99992/0.99998 (was 0.99988/
0.99997), sun_disc_color (1.0,0.42,0.16) (was
(1.0,0.70,0.42)), sun_disc_strength 5.5 (was 16.0),
limb mix(sun_limb_floor 0.72,1,sun_disc); pre-v18
defaults below name older drift by value) in BOTH
sources against docs/reports/
m8-m11-advance22-20261225/m8_sunset_preset_v18.json.
With --preset-v17, checks the v17 look (twenty-first
cut, preview v19: waterline flat-white foam breakup --
foam_chip fbm foam_chip_freq 24.0 jittering every foam
threshold by (foam_chip-0.5)*foam_chip_amp 0.80 and
desaturating foam_tex (chip*0.65, offset -0.88/-0.58),
foam_alpha_max 0.74->0.68; mid/far sand wind streaks --
anisotropic warped streak noise sand_wind_freq 2.40 /
sand_wind_fine_freq 6.50, albedo amp
sand_wind_albedo_amp 0.30, normal amp
sand_wind_normal_amp 0.50, ripple floor
sand_ripple_floor 0.25->0.40; central slate wave-face
hard edge -- normal blended back toward the base water
normal by sea_face_normal_soften 0.50*smoothstep(0.25,
0.75,face_patch), face patch gate sea_face_patch_lo/hi
0.32/0.68->0.22/0.78, trough gate sea_trough_gate_lo/hi
-0.08/0.16->-0.16/0.26; pre-v17 defaults below name
older drift by value) in BOTH sources against
docs/reports/m8-m11-advance21-20261225/
m8_sunset_preset_v17.json.
With --preset-v16, checks the v16 look (twentieth cut,
preview v18: foam chunky-slab refinement -- fine foam
layer foam_fine_freq 13.0 weight foam_fine_weight 0.30
added to every foam threshold with widened feather
edges, internal foam shading foam_shade_floor 0.55 +
foam_shade_amp 0.45*foam_tex, foam/wash alpha cap
foam_alpha_max 0.74, crest edge 0.60/1.10; near-sand
pebble fix -- sand_grain_scale_m 0.052->0.027 (footprint
fade numerator tied to it), sand_grain_normal_amp
1.15->0.72, sand_grain_tilt 0.8->0.38, crevice/dome
sand_edge_floor/amp 0.70/0.30 sand_dome_base/amp
0.90/0.18, sand_fine_amp 0.24->0.17, normal distance
curve grain_norm=grain_fade*exp(-max(t-sand_normal_
start_m 5.0,0)*sand_normal_decay 0.05), sand_hf_start_m
7.0->5.5 sand_hf_decay 0.055->0.070 sand_palette_floor
0.35->0.38 sand_ripple_floor 0.12->0.25; central dark spot -- glitter path widened
again: sea_slope_detail_freq 1.90->2.30 amp 2.0->2.3,
sea_slope_low_amp 1.1->1.25, sea_slope_aniso_x
1.35->1.65, sea_glitter_rough_near/far 0.075/0.30,
sea_glitter_strength 13.5 plus wide GGX lobe
sea_glitter_wide_strength 2.8 at rough*
sea_glitter_wide_rough_mult 3.0, sea_face_refl_floor
0.62 over sea_face_patch_lo/hi 0.32/0.68,
sea_sss_patch_floor 0.32 sea_sss_strength 0.60;
pre-v16 defaults below name older drift by value) in
BOTH sources against docs/reports/
m8-m11-advance20-20261225/m8_sunset_preset_v16.json.
With --preset-v15, checks the v15 look (nineteenth cut:
central dark wave-face band -- slope-detail octaves
sea_slope_detail_freq/amp/decay 1.90/2.0/0.016 +
sea_slope_low_freq/amp/decay 0.45/1.1/0.010, x-aniso
sea_slope_aniso_x 1.35, glitter sea_glitter_rough_
near/far 0.055/0.24 sea_glitter_strength 12.0,
face-lift sea_face_refl_floor 0.50 sea_face_patch_freq
0.30, SSS patch gate sea_sss_patch_floor 0.40 +
sea_sss_strength 0.66; rock grounding -- xz-extruded
base disp rock_base_disp_freq/amp 1.35/0.62, disp gate
rock_disp_gate_lo -1.10, hit floor rock_hit_floor_y
-0.55, base AO wobble rock_base_ao_wobble 0.55 +
rock_base_ao_floor 0.74, ground shadow
rock_ground_shadow_strength 0.22, foam break
foam_break_floor/lo/hi/freq 0.10/0.42/0.78/0.62,
foam_bubble_freq 6.0; sand grain HF decay
sand_hf_start_m 7.0 sand_hf_decay 0.055
sand_palette_floor 0.35 sand_ripple_floor 0.12;
pre-v15 defaults below name older drift by value) in
BOTH sources against docs/reports/
m8-m11-advance19-20261225/m8_sunset_preset_v15.json.
With --preset-v14, checks the v14 look (eighteenth cut:
dark teal trough strip -- deep mixed toward neutral
slate sea_trough_color (0.028,0.042,0.050) by
sea_trough_mix 0.80*(1-smoothstep(sea_trough_gate_lo
-0.08,_hi 0.16,wave_h)), SSS desaturated
sea_sss_color (0.020,0.072,0.066) strength 0.78;
grey-mauve reflection -- roughness-layered desat
mix(sea_refl_desat_near 0.16,sea_refl_desat_far 0.42,
clamp(t/900)) toward lum*sea_refl_cool_tint
(0.99,1.00,1.01) + mauve G-lift
sea_refl_mauve_g_lift 0.28 (pre-v14 none, defaulted
0.0 so older drift is named by value); rock grounding
-- two-layer contact AO core rock_contact_core_floor
0.45 smoothstep(-0.25,0.50,rd) * skirt
rock_contact_skirt_floor 0.80 smoothstep(0.10,1.70,rd)
(pre-v14 single mix(0.76,1,smoothstep(-0.2,0.75,rd)),
defaulted core 0.76/-0.2/0.75 skirt floor 1.0) + rock
base AO rock_base_ao_floor 0.62 smoothstep(-0.10,0.60,
p.y) (pre-v14 none, defaulted floor 1.0)) in BOTH
sources against docs/reports/
m8-m11-advance18-20261225/m8_sunset_preset_v14.json.
With --preset-v13, checks the v13 look (seventeenth cut:
central teal crest-band governance -- SSS intensity
gated by wave height, new fields sea_sss_gate_lo/_hi
0.06/0.32, sea_sss_gate_floor 0.10, sea_sss_strength
0.90 (pre-v13 linear crest factor at strength 1.0 tri /
1.1 Metal, defaulted gate -0.16/0.47 floor 0.0 strength
1.0 so older drift is named by value); cream callback
-- sea reflection warm suppression, new fields
sea_refl_cloud_tint_mix 0.36 (was 0.50),
sea_refl_rb_cap 0.44, sea_refl_warm_soft_lo/_hi
-0.10/0.15, sea_refl_warm_g_cut 0.35 (pre-v13 no cap,
defaulted cap 9.0 soft 0.0/0.0 g_cut 0.0); rock albedo
crack network -- new fields rock_crack_freq_lo/_hi
1.15/3.4, rock_crack_width_lo/_hi 0.016/0.011,
rock_crack_hi_weight 0.55, rock_crack_albedo_strength
0.32, rock_crack_ao_strength 0.30 (pre-v13 single
fbm(p*1.35) contour width 0.014 strength 0.38 no crack
AO, defaulted freq_hi/width_hi/hi_weight/ao 0.0)) in
BOTH sources against docs/reports/
m8-m11-advance17-20261225/m8_sunset_preset_v13.json.
With --preset-v12, checks the v12 look (sixteenth cut:
silver-lining softening -- HG dual-lobe forward weight
0.72->0.66, forward g 0.72->0.64, back g -0.32->-0.28,
phase scale 3.4->2.9, new fields cloud_hg_forward_
weight/_g, cloud_hg_back_weight/_g, cloud_phase_scale;
nearshore teal-band governance -- shallow colour
(0.04,0.09,0.095)->(0.065,0.085,0.068), new field
shallow_curve_exp 2.0 (pow on the band smoothstep,
pre-v12 implicit 1.0), shallow mix 0.18+0.22 lace,
crest-foam edge new fields foam_crest_edge_lo/_hi
0.48/0.95 (pre-v12 0.55/0.85), sea_deep_color
(0.008,0.04,0.06) + sea_sss_color (0.012,0.085,
0.075) desaturated from (0.006,0.045,0.075)/
(0.01,0.11,0.10) (Metal sss was (0.01,0.13,0.11),
unified); rock normal detail --
layered bump new fields rock_bump_freq_lo/_mid/_hi
0.90/3.5/11.0 and rock_bump_weight_lo/_mid/_hi
1.10/0.65/0.40 (pre-v12 single 3.5 layer at 0.5, so
older presets default lo/hi freq+weight to 0.0, mid
freq 3.5, mid weight 0.5 and their drift is named by
value)) in BOTH sources against docs/reports/
m8-m11-advance16-20261225/m8_sunset_preset_v12.json.
With --preset-v11, checks the v11 look (fifteenth cut:
cloud colour-temperature separation / de-brown -- new
field cloud_ambient_shadow_floor 0.50 (pre-v11 implicit
0.25, defaulted when checking older presets so their
drift is named by value), ambient base/top blue-grey,
haze/cirrus-shadow cooled, sun tint + cirrus lit
desaturated toward warm white) in BOTH sources against
docs/reports/m8-m11-advance15-20261225/
m8_sunset_preset_v11.json.
With --preset-v10, checks the v10 look (fourteenth cut:
darkness rolled back about half from v9 toward v8,
uneven by design -- exact-half measured cream 38.25%
over cap; sky_horizon 1.10/0.415/0.205, sky_mid
0.50/0.35/0.31 cooler, thr 1.05, ambient_top full
rollback, direct 2.02, sun-tint/cirrus half) in BOTH
sources against docs/reports/m8-m11-advance14-20261225/
m8_sunset_preset_v10.json.
With --preset-v9, checks the v9 look (thirteenth cut:
cream-sky governance sky_horizon/sky_mid darkened,
cloud_shape_thr_offset 1.03, ambient/sun-tint top and
direct/cirrus pressed; cream -8.39pp) in BOTH sources
against docs/reports/m8-m11-advance13-20261225/
m8_sunset_preset_v9.json.
With --preset-v8, checks the v8 look (twelfth cut:
cloud gradient recovery inner coeff 1.35, edge erosion
0.056/0.078 coeff 1.50, inner fbm xz rotation new field
cloud_inner_rot) in BOTH sources against docs/reports/
m8-m11-advance12-20261225/m8_sunset_preset_v8.json. When
checking v3-v7 cloud_inner_rot defaults to 0.0.
With --preset-v7, checks the v7 look (eleventh cut:
lavender rebound fix sky/cirrus/ambient-top/haze warmed,
cloud interior billow detail new fields cloud_inner_freq/
_freq_y/_coeff/_band_lo/_band_hi, edge erosion softened
freq 0.050/0.070 coeff 1.25) in BOTH sources against
docs/reports/m8-m11-advance11-20261225/
m8_sunset_preset_v7.json. When checking v3-v6 the inner
fields default to 0.0 (no such layer).
With --preset-v6, checks the v6 look (tenth cut:
high-frequency density-band-gated edge erosion, new
fields cloud_edge_erosion_freq/_freq_y/_coeff/_center
and cloud_edge_band_rise_lo/_hi/_fall_lo/_hi, plus
aces_shoulder_coeff 2.43->2.58 with aces_exposure
pinned at 1.02) in BOTH sources against
docs/reports/m8-m11-advance10-20261225/
m8_sunset_preset_v6.json. When checking v3/v4/v5 the
edge fields default to 0.0 (no such layer) and the
ACES fields to 2.43/1.02, so drift of the superseded
presets against current sources is named by value
(exit 1, no crash).
Composition fields are unchanged from v1 in both
presets, so the v1 checks still apply. MSL is checked
as text only here; it is not compiled on this VM.

Exit 0 = zero drift; exit 1 = drift list printed as
PRESET_DRIFT:<source>:<field> preset=<v> actual=<v>.
Fix drift by editing the source to the preset value and
regenerating (tri_backend_gen_v2.py, then beach_video_gen.py).
"""
import json
import math
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PRESET = ROOT / "docs/reports/m8-m11-advance3-20261225/m8_sunset_preset.json"
TOL = 1e-4


def sun_dir(el_deg, az_deg):
    el, az = math.radians(el_deg), math.radians(az_deg)
    return (math.sin(az) * math.cos(el), math.sin(el),
            -math.cos(az) * math.cos(el))


def main():
    preset = json.loads(PRESET.read_text())
    drift = []

    def check(source, field, want, got, tol=TOL):
        if got is None or abs(want - got) > tol:
            drift.append(f"PRESET_DRIFT:{source}:{field} "
                         f"preset={want} actual={got}")

    def check_dir(source, got):
        want = sun_dir(preset["sun_elevation_deg"],
                       preset["sun_azimuth_deg"])
        if got is None or any(abs(a - b) > 2e-6
                              for a, b in zip(want, got)):
            drift.append(f"PRESET_DRIFT:{source}:sun_dir "
                         f"preset={tuple(round(x,6) for x in want)} "
                         f"actual={got}")

    # 1. tri-backend v2 generator params
    gen = (ROOT / "tools/tri_backend_gen_v2.py").read_text()
    m = re.search(
        r"sun_elev_deg=([\d.]+), sun_az_deg=(-?[\d.]+),\s*"
        r"coverage=([\d.]+), slab_lo=([\d.]+), slab_hi=([\d.]+),\s*"
        r"march_steps=(\d+), light_steps=(\d+)", gen)
    if not m:
        drift.append("PRESET_DRIFT:tri_gen_v2:params_block actual=NOT_FOUND")
    else:
        el, az, cov, lo, hi, march, light = m.groups()
        check("tri_gen_v2", "sun_elevation_deg",
              preset["sun_elevation_deg"], float(el))
        check("tri_gen_v2", "sun_azimuth_deg",
              preset["sun_azimuth_deg"], float(az))
        check("tri_gen_v2", "coverage", preset["coverage"], float(cov))
        check("tri_gen_v2", "cloud_base_m", preset["cloud_base_m"],
              float(lo))
        check("tri_gen_v2", "cloud_top_m", preset["cloud_top_m"],
              float(hi))
        check("tri_gen_v2", "march_steps", preset["march_steps"],
              int(march), tol=0)
        check("tri_gen_v2", "light_steps", preset["light_steps"],
              int(light), tol=0)

    # 2. generated beach video shader constants
    frag = (ROOT / "docs/reports/beach-video-20261225/"
            "beach_scene_opengl.frag").read_text()

    def const_float(text, name):
        mm = re.search(rf"{name} = (-?[\d.]+);", text)
        return float(mm.group(1)) if mm else None

    def const_int(text, name):
        mm = re.search(rf"{name} = (\d+);", text)
        return int(mm.group(1)) if mm else None

    def const_vec3(text, name):
        mm = re.search(
            rf"{name} = \w+\((-?[\d.]+), (-?[\d.]+), (-?[\d.]+)\)", text)
        return tuple(float(x) for x in mm.groups()) if mm else None

    check_dir("beach_frag", const_vec3(frag, "SUN_DIR"))
    check("beach_frag", "coverage", preset["coverage"],
          const_float(frag, "COVERAGE"))
    check("beach_frag", "cloud_base_m", preset["cloud_base_m"],
          const_float(frag, "SLAB_LO"))
    check("beach_frag", "cloud_top_m", preset["cloud_top_m"],
          const_float(frag, "SLAB_HI"))
    check("beach_frag", "march_steps", preset["march_steps"],
          const_int(frag, "MARCH_STEPS"), tol=0)
    check("beach_frag", "light_steps", preset["light_steps"],
          const_int(frag, "LIGHT_STEPS"), tol=0)

    # 3. native Metal app constants
    metal = (ROOT / "native/macos-beach-loop/Sources/"
             "Shader.metal").read_text()
    check_dir("shader_metal", const_vec3(metal, "SUN_DIR"))
    check("shader_metal", "coverage", preset["coverage"],
          const_float(metal, "COVERAGE"))
    check("shader_metal", "cloud_base_m", preset["cloud_base_m"],
          const_float(metal, "SLAB_LO"))
    check("shader_metal", "cloud_top_m", preset["cloud_top_m"],
          const_float(metal, "SLAB_HI"))
    swift = (ROOT / "native/macos-beach-loop/Sources/"
             "main.swift").read_text()
    mm = re.search(r"u\.marchSteps = topQuality \? (\d+)", swift)
    check("main_swift", "march_steps", preset["march_steps"],
          int(mm.group(1)) if mm else None, tol=0)
    mm = re.search(r"u\.lightSteps = topQuality \? (\d+)", swift)
    check("main_swift", "light_steps", preset["light_steps"],
          int(mm.group(1)) if mm else None, tol=0)

    # 4. preset look parameters. --preset-v2: generator only
    #    (sixth cut, superseded). --preset-v3: generator AND
    #    native Metal Shader.metal against preset v3 (seventh
    #    cut: cloud shape field + dark base + de-pink, shallow
    #    and rock carried from v2). Composition fields are
    #    unchanged from v1 in both, so the v1 checks still apply.
    look_ver = 191 if "--preset-v191" in sys.argv else \
        190 if "--preset-v190" in sys.argv else \
        189 if "--preset-v189" in sys.argv else \
        188 if "--preset-v188" in sys.argv else \
        187 if "--preset-v187" in sys.argv else \
        186 if "--preset-v186" in sys.argv else \
        185 if "--preset-v185" in sys.argv else \
        184 if "--preset-v184" in sys.argv else \
        183 if "--preset-v183" in sys.argv else \
        182 if "--preset-v182" in sys.argv else \
        181 if "--preset-v181" in sys.argv else \
        180 if "--preset-v180" in sys.argv else \
        179 if "--preset-v179" in sys.argv else \
        178 if "--preset-v178" in sys.argv else \
        177 if "--preset-v177" in sys.argv else \
        176 if "--preset-v176" in sys.argv else \
        175 if "--preset-v175" in sys.argv else \
        174 if "--preset-v174" in sys.argv else \
        173 if "--preset-v173" in sys.argv else \
        172 if "--preset-v172" in sys.argv else \
        171 if "--preset-v171" in sys.argv else \
        170 if "--preset-v170" in sys.argv else \
        169 if "--preset-v169" in sys.argv else \
        168 if "--preset-v168" in sys.argv else \
        167 if "--preset-v167" in sys.argv else \
        166 if "--preset-v166" in sys.argv else \
        165 if "--preset-v165" in sys.argv else \
        164 if "--preset-v164" in sys.argv else \
        163 if "--preset-v163" in sys.argv else \
        162 if "--preset-v162" in sys.argv else \
        161 if "--preset-v161" in sys.argv else \
        160 if "--preset-v160" in sys.argv else \
        159 if "--preset-v159" in sys.argv else \
        158 if "--preset-v158" in sys.argv else \
        157 if "--preset-v157" in sys.argv else \
        156 if "--preset-v156" in sys.argv else \
        155 if "--preset-v155" in sys.argv else \
        154 if "--preset-v154" in sys.argv else \
        153 if "--preset-v153" in sys.argv else \
        152 if "--preset-v152" in sys.argv else \
        151 if "--preset-v151" in sys.argv else \
        150 if "--preset-v150" in sys.argv else \
        149 if "--preset-v149" in sys.argv else \
        148 if "--preset-v148" in sys.argv else \
        147 if "--preset-v147" in sys.argv else \
        146 if "--preset-v146" in sys.argv else \
        145 if "--preset-v145" in sys.argv else \
        144 if "--preset-v144" in sys.argv else \
        143 if "--preset-v143" in sys.argv else \
        142 if "--preset-v142" in sys.argv else \
        141 if "--preset-v141" in sys.argv else \
        140 if "--preset-v140" in sys.argv else \
        139 if "--preset-v139" in sys.argv else \
        138 if "--preset-v138" in sys.argv else \
        137 if "--preset-v137" in sys.argv else \
        136 if "--preset-v136" in sys.argv else \
        135 if "--preset-v135" in sys.argv else \
        134 if "--preset-v134" in sys.argv else \
        133 if "--preset-v133" in sys.argv else \
        132 if "--preset-v132" in sys.argv else \
        131 if "--preset-v131" in sys.argv else \
        130 if "--preset-v130" in sys.argv else \
        129 if "--preset-v129" in sys.argv else \
        128 if "--preset-v128" in sys.argv else \
        127 if "--preset-v127" in sys.argv else \
        126 if "--preset-v126" in sys.argv else \
        125 if "--preset-v125" in sys.argv else \
        124 if "--preset-v124" in sys.argv else \
        123 if "--preset-v123" in sys.argv else \
        122 if "--preset-v122" in sys.argv else \
        121 if "--preset-v121" in sys.argv else \
        120 if "--preset-v120" in sys.argv else \
        119 if "--preset-v119" in sys.argv else \
        118 if "--preset-v118" in sys.argv else \
        117 if "--preset-v117" in sys.argv else \
        116 if "--preset-v116" in sys.argv else \
        115 if "--preset-v115" in sys.argv else \
        114 if "--preset-v114" in sys.argv else \
        113 if "--preset-v113" in sys.argv else \
        112 if "--preset-v112" in sys.argv else \
        111 if "--preset-v111" in sys.argv else \
        110 if "--preset-v110" in sys.argv else \
        109 if "--preset-v109" in sys.argv else \
        108 if "--preset-v108" in sys.argv else \
        107 if "--preset-v107" in sys.argv else \
        106 if "--preset-v106" in sys.argv else \
        105 if "--preset-v105" in sys.argv else \
        104 if "--preset-v104" in sys.argv else \
        103 if "--preset-v103" in sys.argv else \
        102 if "--preset-v102" in sys.argv else \
        101 if "--preset-v101" in sys.argv else \
        100 if "--preset-v100" in sys.argv else \
        99 if "--preset-v99" in sys.argv else \
        98 if "--preset-v98" in sys.argv else \
        97 if "--preset-v97" in sys.argv else \
        96 if "--preset-v96" in sys.argv else \
        95 if "--preset-v95" in sys.argv else \
        94 if "--preset-v94" in sys.argv else \
        93 if "--preset-v93" in sys.argv else \
        92 if "--preset-v92" in sys.argv else \
        91 if "--preset-v91" in sys.argv else \
        90 if "--preset-v90" in sys.argv else \
        89 if "--preset-v89" in sys.argv else \
        88 if "--preset-v88" in sys.argv else \
        87 if "--preset-v87" in sys.argv else \
        86 if "--preset-v86" in sys.argv else \
        85 if "--preset-v85" in sys.argv else \
        84 if "--preset-v84" in sys.argv else \
        83 if "--preset-v83" in sys.argv else \
        82 if "--preset-v82" in sys.argv else \
        81 if "--preset-v81" in sys.argv else \
        80 if "--preset-v80" in sys.argv else \
        79 if "--preset-v79" in sys.argv else \
        78 if "--preset-v78" in sys.argv else \
        77 if "--preset-v77" in sys.argv else \
        76 if "--preset-v76" in sys.argv else \
        75 if "--preset-v75" in sys.argv else \
        74 if "--preset-v74" in sys.argv else \
        73 if "--preset-v73" in sys.argv else \
        72 if "--preset-v72" in sys.argv else \
        71 if "--preset-v71" in sys.argv else \
        70 if "--preset-v70" in sys.argv else \
        69 if "--preset-v69" in sys.argv else \
        68 if "--preset-v68" in sys.argv else \
        67 if "--preset-v67" in sys.argv else \
        66 if "--preset-v66" in sys.argv else \
        65 if "--preset-v65" in sys.argv else \
        64 if "--preset-v64" in sys.argv else \
        63 if "--preset-v63" in sys.argv else \
        62 if "--preset-v62" in sys.argv else \
        61 if "--preset-v61" in sys.argv else \
        60 if "--preset-v60" in sys.argv else \
        59 if "--preset-v59" in sys.argv else \
        58 if "--preset-v58" in sys.argv else \
        57 if "--preset-v57" in sys.argv else \
        56 if "--preset-v56" in sys.argv else \
        55 if "--preset-v55" in sys.argv else \
        54 if "--preset-v54" in sys.argv else \
        53 if "--preset-v53" in sys.argv else \
        52 if "--preset-v52" in sys.argv else \
        51 if "--preset-v51" in sys.argv else \
        50 if "--preset-v50" in sys.argv else \
        49 if "--preset-v49" in sys.argv else \
        48 if "--preset-v48" in sys.argv else \
        47 if "--preset-v47" in sys.argv else \
        46 if "--preset-v46" in sys.argv else \
        45 if "--preset-v45" in sys.argv else \
        44 if "--preset-v44" in sys.argv else \
        43 if "--preset-v43" in sys.argv else \
        42 if "--preset-v42" in sys.argv else \
        41 if "--preset-v41" in sys.argv else \
        40 if "--preset-v40" in sys.argv else \
        39 if "--preset-v39" in sys.argv else \
        38 if "--preset-v38" in sys.argv else \
        37 if "--preset-v37" in sys.argv else \
        36 if "--preset-v36" in sys.argv else \
        35 if "--preset-v35" in sys.argv else \
        34 if "--preset-v34" in sys.argv else \
        33 if "--preset-v33" in sys.argv else \
        32 if "--preset-v32" in sys.argv else \
        31 if "--preset-v31" in sys.argv else \
        30 if "--preset-v30" in sys.argv else \
        29 if "--preset-v29" in sys.argv else \
        28 if "--preset-v28" in sys.argv else \
        27 if "--preset-v27" in sys.argv else \
        26 if "--preset-v26" in sys.argv else \
        25 if "--preset-v25" in sys.argv else \
        24 if "--preset-v24" in sys.argv else \
        23 if "--preset-v23" in sys.argv else \
        22 if "--preset-v22" in sys.argv else \
        21 if "--preset-v21" in sys.argv else \
        20 if "--preset-v20" in sys.argv else \
        19 if "--preset-v19" in sys.argv else \
        18 if "--preset-v18" in sys.argv else \
        17 if "--preset-v17" in sys.argv else \
        16 if "--preset-v16" in sys.argv else \
        15 if "--preset-v15" in sys.argv else \
        14 if "--preset-v14" in sys.argv else \
        13 if "--preset-v13" in sys.argv else \
        12 if "--preset-v12" in sys.argv else \
        11 if "--preset-v11" in sys.argv else \
        10 if "--preset-v10" in sys.argv else \
        9 if "--preset-v9" in sys.argv else \
        8 if "--preset-v8" in sys.argv else \
        7 if "--preset-v7" in sys.argv else \
        6 if "--preset-v6" in sys.argv else \
        5 if "--preset-v5" in sys.argv else \
        4 if "--preset-v4" in sys.argv else \
        3 if "--preset-v3" in sys.argv else \
        2 if "--preset-v2" in sys.argv else 0
    if look_ver:
        if look_ver >= 4:
            adv = {4: 8, 5: 9, 6: 10, 7: 11, 8: 12, 9: 13, 10: 14, 11: 15, 12: 16, 13: 17, 14: 18, 15: 19, 16: 20, 17: 21, 18: 22, 19: 23, 20: 24, 21: 25, 22: 26, 23: 27, 24: 28, 25: 29, 26: 30, 27: 31, 28: 32, 29: 33, 30: 34, 31: 35, 32: 36, 33: 37, 34: 38, 35: 39, 36: 40, 37: 41, 38: 42, 39: 43, 40: 44, 41: 45, 42: 46, 43: 47, 44: 48, 45: 49, 46: 50, 47: 51, 48: 52, 49: 53, 50: 54, 51: 55, 52: 56, 53: 57, 54: 58, 55: 59, 56: 60, 57: 61, 58: 62, 59: 63, 60: 64, 61: 65, 62: 66, 63: 67, 64: 68, 65: 69, 66: 70, 67: 71, 68: 72, 69: 73, 70: 74, 71: 75, 72: 76, 73: 77, 74: 78, 75: 79, 76: 80, 77: 81, 78: 82, 79: 83, 80: 84, 81: 85, 82: 86, 83: 87, 84: 88, 85: 89, 86: 90, 87: 91, 88: 92, 89: 93, 90: 94, 91: 95, 92: 96, 93: 97, 94: 98, 95: 99, 96: 100, 97: 101, 98: 102, 99: 103, 100: 104, 101: 105, 102: 106, 103: 107, 104: 108, 105: 109, 106: 110, 107: 111, 108: 112, 109: 113, 110: 114, 111: 115, 112: 116, 113: 117, 114: 118, 115: 119, 116: 120, 117: 121, 118: 122, 119: 123, 120: 124, 121: 125, 122: 126, 123: 127, 124: 128, 125: 129, 126: 130, 127: 131, 128: 132, 129: 133, 130: 134, 131: 135, 132: 136, 133: 137, 134: 138, 135: 139, 136: 140, 137: 141, 138: 142, 139: 143, 140: 144, 141: 145, 142: 146, 143: 147, 144: 148, 145: 149, 146: 150, 147: 151, 148: 152, 149: 153, 150: 154, 151: 155, 152: 156, 153: 157, 154: 158, 155: 159, 156: 160, 157: 161, 158: 162, 159: 163, 160: 164, 161: 165, 162: 166, 163: 167, 164: 168, 165: 169, 166: 170, 167: 171, 168: 172, 169: 173, 170: 174, 171: 175, 172: 176, 173: 177, 174: 178, 175: 179, 176: 180, 177: 181, 178: 182, 179: 183, 180: 184, 181: 185, 182: 186, 183: 187, 184: 188, 185: 189, 186: 190, 187: 191, 188: 192, 189: 193, 190: 194, 191: 195}[look_ver]
            look = json.loads((ROOT / "docs/reports/"
                               f"m8-m11-advance{adv}-"
                               f"{20261228 if adv >= 178 else 20261227 if adv >= 102 else 20261226 if adv >= 25 else 20261225}/"
                               f"m8_sunset_preset_v{look_ver}.json"
                               ).read_text())
            look_sources = (("tri_gen_v2", gen, "vec3"),
                            ("shader_metal", metal, "float3"))
        elif look_ver == 3:
            look = json.loads((ROOT / "docs/reports/"
                               "m8-m11-advance7-20261225/"
                               "m8_sunset_preset_v3.json").read_text())
            look_sources = (("tri_gen_v2", gen, "vec3"),
                            ("shader_metal", metal, "float3"))
        else:
            look = json.loads((ROOT / "docs/reports/"
                               "m8-m11-advance6-20261225/"
                               "m8_sunset_preset_v2.json").read_text())
            look_sources = (("tri_gen_v2", gen, "vec3"),)
        for _f, _d in (("cloud_billow_freq", 0.0026),
                       ("cloud_billow_freq_y", 0.0042),
                       ("cloud_billow2_freq_mult", 2.7),
                       ("cloud_erosion_freq", 0.016),
                       ("cloud_erosion_freq_y", 0.024),
                       # pre-v6: no edge layer, stock ACES
                       ("cloud_edge_erosion_freq", 0.0),
                       ("cloud_edge_erosion_freq_y", 0.0),
                       ("cloud_edge_erosion_coeff", 0.0),
                       ("cloud_edge_erosion_center", 0.0),
                       ("cloud_edge_band_rise_lo", 0.0),
                       ("cloud_edge_band_rise_hi", 0.0),
                       ("cloud_edge_band_fall_lo", 0.0),
                       ("cloud_edge_band_fall_hi", 0.0),
                       ("cloud_inner_freq", 0.0),
                       ("cloud_inner_freq_y", 0.0),
                       ("cloud_inner_coeff", 0.0),
                       ("cloud_inner_band_lo", 0.0),
                       ("cloud_inner_band_hi", 0.0),
                       ("cloud_inner_rot", 0.0),
                       # pre-v11: implicit shadow floor
                       ("cloud_ambient_shadow_floor", 0.25),
                       # pre-v12: stock HG lobes, linear
                       # shallow band, stock foam edge,
                       # single-layer rock bump
                       ("cloud_hg_forward_weight", 0.72),
                       ("cloud_hg_forward_g", 0.72),
                       ("cloud_hg_back_weight", 0.28),
                       ("cloud_hg_back_g", -0.32),
                       ("cloud_phase_scale", 3.4),
                       ("shallow_curve_exp", 1.0),
                       ("foam_crest_edge_lo", 0.55),
                       ("foam_crest_edge_hi", 0.85),
                       ("rock_bump_freq_lo", 0.0),
                       ("rock_bump_freq_mid", 3.5),
                       ("rock_bump_freq_hi", 0.0),
                       ("rock_bump_weight_lo", 0.0),
                       ("rock_bump_weight_mid", 0.5),
                       ("rock_bump_weight_hi", 0.0),
                       # pre-v13: linear crest SSS, uncapped
                       # warm reflection, single-contour
                       # rock crack without crack AO
                       ("sea_sss_gate_lo", -0.16),
                       ("sea_sss_gate_hi", 0.47),
                       ("sea_sss_gate_floor", 0.0),
                       ("sea_sss_strength", 1.0),
                       ("sea_refl_cloud_tint_mix", 0.50),
                       ("sea_refl_rb_cap", 9.0),
                       ("sea_refl_warm_soft_lo", 0.0),
                       ("sea_refl_warm_soft_hi", 0.0),
                       ("sea_refl_warm_g_cut", 0.0),
                       ("rock_crack_freq_lo", 1.35),
                       ("rock_crack_freq_hi", 0.0),
                       ("rock_crack_width_lo", 0.014),
                       ("rock_crack_width_hi", 0.0),
                       ("rock_crack_hi_weight", 0.0),
                       ("rock_crack_albedo_strength", 0.38),
                       ("rock_crack_ao_strength", 0.0),
                       # pre-v14: no trough mix / reflection
                       # desat+mauve lift, single-layer
                       # contact AO, no rock base AO
                       ("sea_trough_color", (0.008, 0.04, 0.06)),
                       ("sea_trough_mix", 0.0),
                       ("sea_trough_gate_lo", 0.0),
                       ("sea_trough_gate_hi", 0.0),
                       ("sea_refl_desat_near", 0.0),
                       ("sea_refl_desat_far", 0.0),
                       ("sea_refl_cool_tint", (1.0, 1.0, 1.0)),
                       ("sea_refl_mauve_g_lift", 0.0),
                       ("rock_contact_core_floor", 0.76),
                       ("rock_contact_core_lo", -0.2),
                       ("rock_contact_core_hi", 0.75),
                       ("rock_contact_skirt_floor", 1.0),
                       ("rock_contact_skirt_lo", 0.0),
                       ("rock_contact_skirt_hi", 0.0),
                       ("rock_base_ao_floor", 1.0),
                       ("rock_base_ao_lo", 0.0),
                       ("rock_base_ao_hi", 0.0),
                       # pre-v15: no slope detail / face
                       # lift / foam break / sand HF decay,
                       # stock glitter, flat rock base
                       ("sea_slope_detail_freq", 0.0),
                       ("sea_slope_detail_amp", 0.0),
                       ("sea_slope_detail_decay", 0.0),
                       ("sea_slope_low_freq", 0.0),
                       ("sea_slope_low_amp", 0.0),
                       ("sea_slope_low_decay", 0.0),
                       ("sea_slope_aniso_x", 1.0),
                       ("sea_face_patch_freq", 0.0),
                       ("sea_face_refl_floor", 0.0),
                       ("sea_sss_patch_floor", 1.0),
                       ("sea_glitter_rough_near", 0.028),
                       ("sea_glitter_rough_far", 0.20),
                       ("sea_glitter_strength", 10.0),
                       ("rock_base_disp_freq", 0.0),
                       ("rock_base_disp_amp", 0.0),
                       ("rock_disp_gate_lo", -0.6),
                       ("rock_base_ao_wobble", 0.0),
                       ("rock_ground_shadow_strength", 0.12),
                       ("rock_hit_floor_y", -0.08),
                       ("foam_break_floor", 1.0),
                       ("foam_break_lo", 0.0),
                       ("foam_break_hi", 0.0),
                       ("foam_break_freq", 0.0),
                       ("foam_bubble_freq", 11.0),
                       ("sand_hf_start_m", 0.0),
                       ("sand_hf_decay", 0.0),
                       ("sand_palette_floor", 1.0),
                       ("sand_ripple_floor", 1.0),
                       # pre-v16: no fine foam layer / foam
                       # internal shade / alpha cap, pebble
                       # sand grain, no normal distance
                       # curve, single-lobe glitter
                       ("foam_fine_freq", 0.0),
                       ("foam_fine_weight", 0.0),
                       ("foam_shade_floor", 1.0),
                       ("foam_shade_amp", 0.0),
                       ("foam_alpha_max", 0.82),
                       ("sand_grain_scale_m", 0.052),
                       ("sand_grain_normal_amp", 1.15),
                       ("sand_grain_tilt", 0.8),
                       ("sand_edge_floor", 0.58),
                       ("sand_edge_amp", 0.42),
                       ("sand_dome_base", 0.82),
                       ("sand_dome_amp", 0.30),
                       ("sand_fine_amp", 0.24),
                       ("sand_normal_start_m", 0.0),
                       ("sand_normal_decay", 0.0),
                       ("sea_glitter_wide_strength", 0.0),
                       ("sea_glitter_wide_rough_mult", 0.0),
                       ("sea_face_patch_lo", 0.38),
                       ("sea_face_patch_hi", 0.72),
                       # pre-v17: no foam chip breakup /
                       # sand wind streaks / face normal
                       # softening
                       ("foam_chip_freq", 0.0),
                       ("foam_chip_amp", 0.0),
                       ("sand_wind_freq", 0.0),
                       ("sand_wind_fine_freq", 0.0),
                       ("sand_wind_albedo_amp", 0.0),
                       ("sand_wind_normal_amp", 0.0),
                       ("sea_face_normal_soften", 0.0),
                       # pre-v18: opaque paste foam (no
                       # thickness gate / wet tint), straight
                       # corduroy wind streaks, washed sun
                       # (stock glow lobes + clipped disc)
                       ("foam_thick_freq", 0.0),
                       ("foam_thick_lo", 0.0),
                       ("foam_thick_hi", 0.0),
                       ("foam_thick_noise_weight", 0.0),
                       ("foam_thin_alpha_floor", 1.0),
                       ("foam_wet_tint", (0.93, 0.90, 0.87)),
                       ("foam_wet_tint_floor", 1.0),
                       ("sand_wind_bend_freq", 0.0),
                       ("sand_wind_bend_amp", 0.0),
                       ("sand_wind_fjit_freq", 0.0),
                       ("sand_wind_freq_jitter", 0.0),
                       ("sun_glow_wide_strength", 0.14),
                       ("sun_glow_mid_strength", 0.30),
                       ("sun_glow_inner_strength", 1.5),
                       ("sun_glow_core_strength", 2.8),
                       ("sun_disc_edge_lo", 0.99988),
                       ("sun_disc_edge_hi", 0.99997),
                       ("sun_disc_color", (1.0, 0.70, 0.42)),
                       ("sun_disc_strength", 16.0),
                       ("sun_limb_floor", 1.0),
                       # pre-v19: additive uniform disc (no
                       # edge colour / mu limb / blend
                       # replacement), no near sand streak
                       # or ripple layer (coarse weight
                       # 0.72 / ripple scale 1.0 held), slate
                       # face-lift to neutral refl_lum grey
                       # (horizon=zenith=(0.99,1,1.01), no
                       # gradient/dispersion/fres/slope
                       # modulation, gain 1.0)
                       ("sun_disc_edge_color", (1.0, 0.42, 0.16)),
                       ("sun_limb_exp", 0.0),
                       ("sun_disc_blend", 0.0),
                       ("sand_wind_near_freq", 0.0),
                       ("sand_wind_near_weight", 0.0),
                       ("sand_wind_coarse_near_weight", 0.72),
                       ("sand_wind_near_start_m", 0.0),
                       ("sand_wind_near_decay", 0.0),
                       ("sand_ripple_near_freq", 0.0),
                       ("sand_ripple_near_amp", 0.0),
                       ("sand_ripple_coarse_near_scale", 1.0),
                       ("sea_face_sky_horizon", (0.99, 1.0, 1.01)),
                       ("sea_face_sky_zenith", (0.99, 1.0, 1.01)),
                       ("sea_face_grad_lo", 0.0),
                       ("sea_face_grad_hi", 0.0),
                       ("sea_face_dispersion", 0.0),
                       ("sea_face_fres_floor", 1.0),
                       ("sea_face_slope_var", 0.0),
                       ("sea_face_refl_gain", 1.0),
                       # pre-v20: limb curve to zero at
                       # the edge (no lift), no distance
                       # scaling of wind-streak wavelength
                       # (scale 1.0 held), no face
                       # reflection luminance floor
                       ("sun_limb_lift", 0.0),
                       ("sand_wind_dist_ref_m", 0.0),
                       ("sand_wind_dist_exp", 0.0),
                       ("sand_wind_dist_max", 1.0),
                       ("sand_wind_coarse_dist_mix", 0.0),
                       ("sea_face_lum_floor", 0.0),
                       # pre-v21: no HG forward lobe / disc
                       # internal glow / vertical extinction
                       # (strengths 0 held), face gradient by
                       # refl.y only (grad_mix 0) and lift by
                       # raw fres (fres_exp 1.0)
                       ("sun_fwd_strength", 0.0),
                       ("sun_fwd_g", 0.0),
                       ("sun_disc_glow_color", (0.0, 0.0, 0.0)),
                       ("sun_disc_glow_strength", 0.0),
                       ("sun_disc_glow_exp", 0.0),
                       ("sun_disc_vgrad_scale", 0.0),
                       ("sun_disc_vgrad_strength", 0.0),
                       ("sea_face_fres_exp", 1.0),
                       ("sea_face_fres_grad_mix", 0.0),
                       # pre-v22: no horizon band stratum
                       # (band=old sky_mid, horizon->mid
                       # direct ss(0,0.060)), stock haze
                       # add, no rim feather (strength 0),
                       # no face chroma expansion (1.0)
                       ("sky_horizon_band_color",
                        (0.50, 0.35, 0.31)),
                       ("sky_horizon_band_hi", 0.060),
                       ("sky_horizon_band_lo", 0.0),
                       ("sky_horizon_band_mid_hi", 0.060),
                       ("sky_haze_add_strength", 0.30),
                       ("sun_rim_feather_gain", 1.0),
                       ("sun_rim_feather_strength", 0.0),
                       ("sun_rim_feather_exp", 1.0),
                       ("sea_face_chroma", 1.0),
                       # pre-v23: two-point face-sky mix
                       # (mid = old horizon/zenith midpoint,
                       # grad split implicit 0.5)
                       ("sea_face_sky_mid",
                        (0.4225, 0.3475, 0.3625)),
                       ("sea_face_grad_mid", 0.5),
                       ("sea_deep_color", (0.006, 0.045, 0.075)),
                       ("sea_sss_color", (0.01, 0.11, 0.10)),
                       # pre-v24: no horizon saturation
                       # gradient (floor 1.0 held), stock
                       # glow exponents, uniform roughness
                       # (patch freq/amp/shift/var 0 held)
                       ("sky_horizon_sat_floor", 1.0),
                       ("sky_horizon_sat_lo", 0.0),
                       ("sky_horizon_sat_hi", 0.0),
                       ("sun_glow_wide_exp", 6.0),
                       ("sun_glow_mid_exp", 24.0),
                       ("sun_glow_inner_exp", 110.0),
                       ("sun_glow_core_exp", 420.0),
                       ("sea_rough_patch_freq", 0.0),
                       ("sea_rough_patch_amp", 0.0),
                       ("sea_rough_desat_var", 0.0),
                       ("sea_face_rough_grad_shift", 0.0),
                       # pre-v25: stock zenith blend
                       # 0.07/0.38, no sky luminance
                       # gradient (amp/lo/hi 0 held), no
                       # cloud temp tint (1,1,1 held),
                       # fixed slope detail frequency
                       # (patch freq/var/amp var 0 held)
                       ("sky_zenith_blend_lo", 0.07),
                       ("sky_zenith_blend_hi", 0.38),
                       ("sky_grad_dark_amp", 0.0),
                       ("sky_grad_dark_lo", 0.0),
                       ("sky_grad_dark_hi", 0.0),
                       ("cloud_shadow_tint", (1.0, 1.0, 1.0)),
                       ("cloud_lit_tint", (1.0, 1.0, 1.0)),
                       ("sea_detail_patch_freq", 0.0),
                       ("sea_detail_freq_var", 0.0),
                       ("sea_detail_amp_var", 0.0),
                       # pre-v26: no horizon band desat/
                       # dark window (amps/rise/lo/hi 0
                       # held), circular disc (squash 1.0),
                       # no lower-limb extinction (amp/
                       # scale 0), isotropic slope detail
                       # (freq mults 1.0); split patch
                       # freqs inherit the old isotropic
                       # field below
                       ("sky_band_desat_rise", 0.0),
                       ("sky_band_desat_lo", 0.0),
                       ("sky_band_desat_hi", 0.0),
                       ("sky_band_desat_amp", 0.0),
                       ("sky_band_dark_amp", 0.0),
                       ("sun_refr_squash", 1.0),
                       ("sun_lower_extinct_amp", 0.0),
                       ("sun_lower_extinct_scale", 0.0),
                       ("sea_detail_freq_x_mult", 1.0),
                       ("sea_detail_freq_z_mult", 1.0),
                       # pre-v27: no nearshore gate/boosts
                       # (gate/boost/cut 0 held), no sun
                       # moat fill (fall/amp 0, colour
                       # black), no cloud top gate/lift/
                       # lit/bounce (0/black held)
                       ("sea_near_gate_lo_m", 0.0),
                       ("sea_near_gate_hi_m", 0.0),
                       ("sea_near_slope_boost", 0.0),
                       ("sea_near_soften_cut", 0.0),
                       ("sea_near_desat_boost", 0.0),
                       ("sea_near_face_chroma_cut", 0.0),
                       ("sea_near_rough_boost", 0.0),
                       ("sun_moat_fall_lo", 0.0),
                       ("sun_moat_fall_hi", 0.0),
                       ("sun_moat_fill_amp", 0.0),
                       ("sun_moat_fill_color", (0.0, 0.0, 0.0)),
                       ("cloud_top_gate_lo", 0.0),
                       ("cloud_top_gate_hi", 0.0),
                       ("cloud_top_ambient_lift", 0.0),
                       ("cloud_top_lit_amp", 0.0),
                       ("cloud_top_lit_lt_floor", 0.0),
                       ("cloud_bounce_color", (0.0, 0.0, 0.0)),
                       ("cloud_bounce_amp", 0.0),
                       # pre-v28: no sun edge scatter
                       # (amp/width 0, colour black), no
                       # cloud tower column (freq/center/
                       # amp/hf 0 held)
                       ("sun_edge_scatter_color", (0.0, 0.0, 0.0)),
                       ("sun_edge_scatter_amp", 0.0),
                       ("sun_edge_scatter_width_sd", 0.0),
                       ("cloud_tower_freq", 0.0),
                       ("cloud_tower_center", 0.0),
                       ("cloud_tower_amp", 0.0),
                       ("cloud_tower_hf_lo", 0.0),
                       ("cloud_tower_hf_hi", 0.0),
                       # pre-v29: no cloud inner mottle/
                       # hf gradient (freq/amp/center/
                       # scale/base 0 held, lt pow 1.0 =
                       # raw lt), no nearshore roughness
                       # patch (freq/tap/amp 0, face
                       # lo/hi 1.0 held), no sand
                       # direction-field warp (0 held)
                       ("cloud_lt_sharp_pow", 1.0),
                       ("cloud_mottle_freq", 0.0),
                       ("cloud_mottle_freq_y", 0.0),
                       ("cloud_mottle_center", 0.0),
                       ("cloud_mottle_amp", 0.0),
                       ("cloud_inner_dens_scale", 0.0),
                       ("cloud_inner_base_w", 0.0),
                       ("cloud_hf_grad_amp", 0.0),
                       ("cloud_hf_grad_center", 0.0),
                       ("cloud_hf_grad_lt_floor", 0.0),
                       ("sea_near_patch_freq_x", 0.0),
                       ("sea_near_patch_freq_z", 0.0),
                       ("sea_near_patch_tap_m", 0.0),
                       ("sea_near_patch_normal_amp", 0.0),
                       ("sea_near_patch_desat_amp", 0.0),
                       ("sea_near_patch_face_lo", 1.0),
                       ("sea_near_patch_face_hi", 1.0),
                       ("sea_near_patch_rough_amp", 0.0),
                       ("sand_dir_warp_freq", 0.0),
                       ("sand_dir_warp_amp_m", 0.0),
                       # pre-v30: no cloud vertical
                       # coordinate (lo 0 held, base-dark
                       # height was the old ramp end), no
                       # sand ripple envelope (freq 0,
                       # lo/hi/floor 1.0 neutral held);
                       # rough_lo inherits symmetric
                       # rough_amp below
                       # pre-v31: no specular energy
                       # norm (floor/ref/exp 0, gain 1
                       # neutral held), no cloud base
                       # cool tint (amp 0, tint 1 held)
                       ("sea_rough_floor", 0.0),
                       ("sea_spec_norm_ref", 0.0),
                       ("sea_spec_norm_exp_lo", 0.0),
                       ("sea_spec_norm_exp_hi", 0.0),
                       ("sea_spec_norm_gain", 1.0),
                       ("sea_spec_wide_norm_ref", 0.0),
                       ("sea_spec_wide_norm_exp", 0.0),
                       ("cloud_base_cool_amp", 0.0),
                       ("cloud_base_cool_tint", [1.0, 1.0, 1.0]),
                       # pre-v32: no ridge warp (freq/amp
                       # 0, mult/scale 1.0 neutral), no
                       # tower core/lift/top erosion
                       # (0 held), no density vertical
                       # gradient (1.0/1.0 neutral held)
                       ("sea_ridge_warp_freq", 0.0),
                       ("sea_ridge_warp_amp_m", 0.0),
                       ("sea_near_detail_freq_mult", 1.0),
                       ("sea_near_slope_amp_scale", 1.0),
                       ("cloud_tower_core_lo", 0.0),
                       ("cloud_tower_core_hi", 0.0),
                       ("cloud_tower_lift_amp", 0.0),
                       ("cloud_vert_grad_lo", 1.0),
                       ("cloud_vert_grad_hi", 1.0),
                       ("cloud_top_ero_freq", 0.0),
                       ("cloud_top_ero_center", 0.0),
                       ("cloud_top_ero_amp", 0.0),
                       ("cloud_top_ero_hf_lo", 0.0),
                       ("cloud_top_ero_hf_hi", 0.0),
                       ("cloud_top_ero_core_keep", 0.0),
                       # pre-v33: no hole fill/breakup,
                       # no cheap shadow fill, no tower
                       # gap carve / flank erosion (amps
                       # and band edges 0 held)
                       ("cloud_hole_band_rise_lo", 0.0),
                       ("cloud_hole_band_rise_hi", 0.0),
                       ("cloud_hole_band_fall_lo", 0.0),
                       ("cloud_hole_band_fall_hi", 0.0),
                       ("cloud_hole_freq", 0.0),
                       ("cloud_hole_amp", 0.0),
                       ("cloud_hole_center", 0.0),
                       ("cloud_hole_hf_floor", 0.0),
                       ("cloud_hole_hf_amp", 0.0),
                       ("cloud_cheap_hole_rise_lo", 0.0),
                       ("cloud_cheap_hole_rise_hi", 0.0),
                       ("cloud_cheap_hole_fall_lo", 0.0),
                       ("cloud_cheap_hole_fall_hi", 0.0),
                       ("cloud_cheap_hole_amp", 0.0),
                       ("cloud_cheap_hole_hf_floor", 0.0),
                       ("cloud_cheap_hole_hf_amp", 0.0),
                       ("cloud_tower_gap_amp", 0.0),
                       ("cloud_tower_gap_dens_lo", 0.0),
                       ("cloud_tower_gap_dens_hi", 0.0),
                       ("cloud_tower_flank_freq", 0.0),
                       ("cloud_tower_flank_center", 0.0),
                       ("cloud_tower_flank_amp", 0.0),
                       # pre-v34: no density floor, no
                       # base contour noise, no cheap
                       # tower band fill, no column/thin
                       # lit modulation, no density cap
                       # (amps/band edges 0 held, floor
                       # scale 1.0 neutral)
                       ("cloud_dens_floor", 0.0),
                       ("cloud_dens_floor_scale", 1.0),
                       ("cloud_base_n_freq", 0.0),
                       ("cloud_base_n_amp", 0.0),
                       ("cloud_dens_cap", 0.0),
                       ("cloud_cheap_tower_amp", 0.0),
                       ("cloud_cheap_tower_core_amp", 0.0),
                       ("cloud_col_freq", 0.0),
                       ("cloud_col_amp", 0.0),
                       ("cloud_thin_rise_lo", 0.0),
                       ("cloud_thin_rise_hi", 0.0),
                       ("cloud_thin_fall_lo", 0.0),
                       ("cloud_thin_fall_hi", 0.0),
                       ("cloud_thin_freq", 0.0),
                       ("cloud_thin_center", 0.0),
                       ("cloud_thin_amp", 0.0),
                       # pre-v35: no shape/lens/base
                       # fragmentation, no cheap lens
                       # shadow, no lens lit frag, no
                       # nearshore sss/shallow warm
                       # (amps/band edges/freqs 0 held,
                       # sss near scale 1.0 neutral,
                       # shallow near mix 0 held)
                       ("cloud_shape_frag_freq_x", 0.0),
                       ("cloud_shape_frag_freq_z", 0.0),
                       ("cloud_shape_frag_center", 0.0),
                       ("cloud_shape_frag_amp", 0.0),
                       ("cloud_lens_band_rise_lo", 0.0),
                       ("cloud_lens_band_rise_hi", 0.0),
                       ("cloud_lens_band_fall_lo", 0.0),
                       ("cloud_lens_band_fall_hi", 0.0),
                       ("cloud_lens_freq_x", 0.0),
                       ("cloud_lens_freq_z", 0.0),
                       ("cloud_lens_center", 0.0),
                       ("cloud_lens_amp", 0.0),
                       ("cloud_lens_hf_lo", 0.0),
                       ("cloud_lens_hf_hi", 0.0),
                       ("cloud_base_frag_freq_x", 0.0),
                       ("cloud_base_frag_freq_z", 0.0),
                       ("cloud_base_frag_center", 0.0),
                       ("cloud_base_frag_amp", 0.0),
                       ("cloud_cheap_lens_freq_x", 0.0),
                       ("cloud_cheap_lens_freq_z", 0.0),
                       ("cloud_cheap_lens_center", 0.0),
                       ("cloud_cheap_lens_amp", 0.0),
                       ("cloud_lens_lit_rise_lo", 0.0),
                       ("cloud_lens_lit_rise_hi", 0.0),
                       ("cloud_lens_lit_fall_lo", 0.0),
                       ("cloud_lens_lit_fall_hi", 0.0),
                       ("cloud_lens_lit_freq_x", 0.0),
                       ("cloud_lens_lit_freq_y", 0.0),
                       ("cloud_lens_lit_center", 0.0),
                       ("cloud_lens_lit_amp", 0.0),
                       ("sea_sss_near_scale", 1.0),
                       ("sea_shallow_near_color",
                        (0.0, 0.0, 0.0)),
                       ("sea_shallow_near_mix", 0.0),
                       ("cloud_vert_lo", 0.0),
                       ("sand_ripple_env_freq_x", 0.0),
                       ("sand_ripple_env_freq_z", 0.0),
                       ("sand_ripple_env_lo", 1.0),
                       ("sand_ripple_env_hi", 1.0),
                       ("sand_wind_env_floor", 1.0),
                       # pre-v39: no wing density
                       # contrast (band/freq/lo/span/
                       # hf 0 held, drift named)
                       ("cloud_wing_band_rise_lo", 0.0),
                       ("cloud_wing_band_rise_hi", 0.0),
                       ("cloud_wing_band_fall_lo", 0.0),
                       ("cloud_wing_band_fall_hi", 0.0),
                       ("cloud_wing_freq_x", 0.0),
                       # pre-v40: wing noise
                       # y-extruded (freq_y 0)
                       ("cloud_wing_freq_y", 0.0),
                       # pre-v41: tower noise
                       # y-extruded (freq_y 0)
                       ("cloud_tower_freq_y", 0.0),
                       # pre-v44: base_flat gate
                       # -0.01/0.025 hard-coded
                       ("cloud_base_flat_lo", -0.01),
                       ("cloud_base_flat_hi", 0.025),
                       # pre-v45: no base heightfield
                       # spatial modulation (freqs/lo/
                       # span/centre/amp 0 held)
                       ("cloud_base_mod_freq_x", 0.0),
                       ("cloud_base_mod_freq_z", 0.0),
                       ("cloud_base_mod_lo", 0.0),
                       ("cloud_base_mod_span", 0.0),
                       ("cloud_base_mod_center", 0.0),
                       ("cloud_base_mod_amp", 0.0),
                       ("cloud_wing_freq_z", 0.0),
                       ("cloud_wing_lo", 0.0),
                       ("cloud_wing_span", 0.0),
                       ("cloud_wing_hf_lo", 0.0),
                       ("cloud_wing_hf_hi", 0.0),
                       ("aces_shoulder_coeff", 2.43),
                       ("aces_exposure", 1.02)):
            look.setdefault(_f, _d)
        # v26 split patch freqs: pre-v26 presets carry
        # the isotropic field, inherit it for both axes
        look.setdefault("sea_detail_patch_freq_x",
                        look.get("sea_detail_patch_freq", 0.0))
        look.setdefault("sea_detail_patch_freq_z",
                        look.get("sea_detail_patch_freq", 0.0))
        look.setdefault("sea_face_patch_freq_x",
                        look.get("sea_face_patch_freq", 0.0))
        look.setdefault("sea_face_patch_freq_z",
                        look.get("sea_face_patch_freq", 0.0))
        # v30 asymmetric patch roughness: pre-v30
        # presets carry the symmetric rough_amp for
        # both sides
        look.setdefault("sea_near_patch_rough_lo_amp",
                        look.get("sea_near_patch_rough_amp",
                                 0.0))
        for field in ("cloud_base_m", "cloud_top_m", "coverage",
                      "sun_elevation_deg", "sun_azimuth_deg",
                      "march_steps", "light_steps"):
            check(f"preset_v{look_ver}_composition", field,
                  preset[field], look[field], tol=0)

        def check_vec3(source, field, pattern, text):
            mm = re.search(pattern, text)
            got = tuple(float(x) for x in mm.groups()) \
                if mm else None
            want = tuple(look[field])
            if got is None or any(abs(a - b) > 1e-6
                                  for a, b in zip(want, got)):
                drift.append(
                    f"PRESET_DRIFT:{source}:{field} "
                    f"preset={want} actual={got}")

        def check_lit(source, field, pattern, text):
            mm = re.search(pattern, text)
            check(source, field, look[field],
                  float(mm.group(1)) if mm else None, tol=1e-6)

        def check_all(source, fields, pattern, text, min_count=1):
            rows = [r if isinstance(r, tuple) else (r,)
                    for r in re.findall(pattern, text)]
            if len(rows) < min_count:
                drift.append(
                    f"PRESET_DRIFT:{source}:{'+'.join(fields)} "
                    f"preset={tuple(look[f] for f in fields)} "
                    f"actual=FOUND_{len(rows)}_NEED_{min_count}")
                return
            for row in rows:
                for field, got in zip(fields, row):
                    check(source, field, look[field],
                          float(got), tol=1e-6)

        def check_list(source, field, got):
            want = look[field]
            if len(got) != len(want) or any(
                    abs(a - b) > 1e-6 for a, b in zip(want, got)):
                drift.append(
                    f"PRESET_DRIFT:{source}:{field} "
                    f"preset={want} actual={got}")

        for source, text, vec in look_sources:
            check_vec3(source, "cloud_ambient_base",
                       rf"ambient = mix\({vec}\(([\d.]+), "
                       rf"([\d.]+), ([\d.]+)\), {vec}\(", text)
            check_vec3(source, "cloud_ambient_top",
                       rf"ambient = mix\({vec}\([\d.]+, [\d.]+, "
                       rf"[\d.]+\), {vec}\(([\d.]+), ([\d.]+), "
                       r"([\d.]+)\), hf\)", text)
            check_vec3(source, "cloud_haze_color",
                       rf"lit = mix\(lit, {vec}\(([\d.]+), "
                       r"([\d.]+), ([\d.]+)\), haze", text)
            check_vec3(source, "shallow_color",
                       rf"shallow = {vec}\(([\d.]+), ([\d.]+), "
                       r"([\d.]+)\)", text)
            check_vec3(source, "cloud_sun_tint_base",
                       rf"sun_tint = mix\({vec}\(([\d.]+), "
                       rf"([\d.]+), ([\d.]+)\), {vec}\(", text)
            check_vec3(source, "cloud_sun_tint_top",
                       rf"sun_tint = mix\({vec}\([\d.]+, [\d.]+, "
                       rf"[\d.]+\), {vec}\(([\d.]+), ([\d.]+), "
                       r"([\d.]+)\), hf\)", text)
            # density gamma on both density paths (full + cheap)
            check_all(source, ("cloud_density_contrast_exp",),
                      r"pow\(clamp\(dens / 1\.3, 0\.0, 1\.0\), "
                      r"([\d.]+)\)", text, min_count=2)
            check_lit(source, "cloud_ao_strength",
                      r"ao = exp\(-dens \* ([\d.]+)\)", text)
            mm = re.search(
                r"ambient \* \(([\d.]+) \+ ([\d.]+) \* ao\)", text)
            check(source, "cloud_ao_floor", look["cloud_ao_floor"],
                  float(mm.group(1)) if mm else None, tol=1e-6)
            check(source, "cloud_ao_complement",
                  1.0 - look["cloud_ao_floor"],
                  float(mm.group(2)) if mm else None, tol=1e-6)
            check_lit(source, "cloud_haze_mix",
                      r"haze \* ([\d.]+)\)", text)
            check_lit(source, "shallow_sun_add",
                      r"SUN_COL \* ([\d.]+) \* shadow;", text)
            check_lit(source, "shallow_mix_base",
                      r"shallow_mix = pow\(smoothstep\(-[\d.]+, "
                      r"-[\d.]+, d\), [\d.]+\) \* "
                      r"\(([\d.]+) \+", text)
            check_lit(source, "shallow_mix_lace",
                      r"shallow_mix = pow\(smoothstep\(-[\d.]+, "
                      r"-[\d.]+, d\), [\d.]+\) \* "
                      r"\([\d.]+ \+ ([\d.]+) \* lace\)", text)
            mm = re.search(
                r"shallow_mix = pow\(smoothstep\((-[\d.]+), "
                r"(-[\d.]+), d\), ([\d.]+)\)", text)
            check(source, "shallow_band_lo_m",
                  look["shallow_band_lo_m"],
                  float(mm.group(1)) if mm else None, tol=1e-6)
            check(source, "shallow_band_hi_m",
                  look["shallow_band_hi_m"],
                  float(mm.group(2)) if mm else None, tol=1e-6)
            check(source, "shallow_curve_exp",
                  look["shallow_curve_exp"],
                  float(mm.group(3)) if mm else None, tol=1e-6)
            check_lit(source, "cloud_direct_strength",
                      r"direct = sun_tint \* ([\d.]+) \* (?:lt|cloud_lt_sharp)", text)
            # v11 ambient shadow floor (default above makes
            # pre-v11 checks name this drift by value)
            mm = re.search(
                r"ambient \* \(([\d.]+) \+ ([\d.]+) \* (?:lt|cloud_lt_sharp)\)", text)
            check(source, "cloud_ambient_shadow_floor",
                  look["cloud_ambient_shadow_floor"],
                  float(mm.group(1)) if mm else None, tol=1e-6)
            check(source, "cloud_ambient_shadow_complement",
                  1.0 - look["cloud_ambient_shadow_floor"],
                  float(mm.group(2)) if mm else None, tol=1e-6)
            check_lit(source, "cloud_alpha_coeff",
                      r"alpha = 1\.0 - exp\(-dens \* dt \* "
                      r"([\d.]+)\)", text)
            check_list(source, "rock_centers_y",
                       [float(x) for x in re.findall(
                           rf"return {vec}\(-?[\d.]+, "
                           r"(-?[\d.]+), -[\d.]+\)", text)][:5])
            check_list(source, "rock_radii_y",
                       [float(x) for x in re.findall(
                           rf"return {vec}\([\d.]+, ([\d.]+), "
                           r"[\d.]+\)", text)][:5])
            # v12 HG dual-lobe phase (defaults above make
            # pre-v12 checks name this drift by value)
            check_all(
                source,
                ("cloud_hg_forward_weight", "cloud_hg_forward_g",
                 "cloud_hg_back_weight", "cloud_hg_back_g"),
                r"phase = \(([\d.]+) \* hg_phase\(mu, "
                r"([\d.]+)(?:, U)?\) \+ ([\d.]+) \* "
                r"hg_phase\(mu, (-[\d.]+)(?:, U)?\)\);", text)
            check_lit(source, "cloud_phase_scale",
                      r"phase = phase / \(4\.0 \* "
                      r"3\.14159265\) \* ([\d.]+);", text)
            # v12 sea deep/sss colours (teal-band governance;
            # pre-v12 Metal sss was (0.01,0.13,0.11), unified
            # to the tri value family in v12)
            check_vec3(source, "sea_deep_color",
                       rf"{vec} deep = {vec}\(([\d.]+), ([\d.]+), "
                       r"([\d.]+)\);", text)
            check_vec3(source, "sea_sss_color",
                       rf"{vec} sss = {vec}\(([\d.]+), ([\d.]+), "
                       r"([\d.]+)\) \* sss_gate", text)
            # v12 crest-foam edge thresholds
            check_all(
                source,
                ("foam_crest_edge_lo", "foam_crest_edge_hi"),
                r"crest_foam = smoothstep\(0\.72, 0\.95, "
                r"crest\) \*\s*smoothstep\(([\d.]+), "
                r"([\d.]+), lace \+ bubble \* [\d.]+"
                r"(?: \+ foam_fine \* [\d.]+"
                r"(?: \+ \(foam_chip - 0\.5\) \* [\d.]+)?)?\)",
                text)
            # v12 layered rock bump (freq per layer x3 axes,
            # weights on the combine line)
            check_all(
                source, ("rock_bump_freq_lo",),
                rf"bump_lo = {vec}\(fbm\(p \* ([\d.]+) "
                rf"\+ {vec}\(3\.0\), 2", text)
            check_all(
                source, ("rock_bump_freq_lo",),
                rf"fbm\(p \* ([\d.]+) \+ {vec}\("
                r"(?:12|21)\.0\), 2", text, min_count=2)
            check_all(
                source, ("rock_bump_freq_mid",),
                rf"bump_mid = {vec}\(fbm\(p \* ([\d.]+), 2",
                text)
            check_all(
                source, ("rock_bump_freq_mid",),
                rf"fbm\(p \* ([\d.]+) \+ {vec}\("
                r"(?:9|18)\.0\), 2", text, min_count=2)
            check_all(
                source, ("rock_bump_freq_hi",),
                rf"fbm\(p \* ([\d.]+) \+ {vec}\("
                r"(?:6|15|24)\.0\), 2", text, min_count=3)
            check_all(
                source,
                ("rock_bump_weight_lo", "rock_bump_weight_mid",
                 "rock_bump_weight_hi"),
                r"bump = bump_lo \* ([\d.]+) \+ bump_mid "
                r"\* ([\d.]+) \+ bump_hi \* ([\d.]+);",
                text)
            # v13 SSS wave-height gate + strength (defaults
            # above make pre-v13 checks name drift by value)
            mm = re.search(
                r"sss_gate = ([\d.]+) \+ ([\d.]+) \* "
                r"smoothstep\((-?[\d.]+), ([\d.]+), wave_h\);",
                text)
            check(source, "sea_sss_gate_floor",
                  look["sea_sss_gate_floor"],
                  float(mm.group(1)) if mm else None, tol=1e-6)
            check(source, "sea_sss_gate_complement",
                  1.0 - look["sea_sss_gate_floor"],
                  float(mm.group(2)) if mm else None, tol=1e-6)
            check(source, "sea_sss_gate_lo",
                  look["sea_sss_gate_lo"],
                  float(mm.group(3)) if mm else None, tol=1e-6)
            check(source, "sea_sss_gate_hi",
                  look["sea_sss_gate_hi"],
                  float(mm.group(4)) if mm else None, tol=1e-6)
            check_lit(source, "sea_sss_strength",
                      r"sss_gate \* ([\d.]+) \*", text)
            # v13 sea-reflection warm suppression (cream
            # callback): cloud-tint mix cap, soft R-B cap
            check_lit(
                source, "sea_refl_cloud_tint_mix",
                rf"sky_refl = mix\(sky_refl, {vec}\(0\.80, "
                r"0\.48, 0\.36\),\s*clamp\(\(cloud_tint "
                r"- 0\.42\) \* 1\.6, 0\.0, ([\d.]+)\) "
                r"\* fres\)", text)
            check_lit(source, "sea_refl_rb_cap",
                      r"refl_excess = sky_refl\.x - "
                      r"sky_refl\.z - ([\d.]+);", text)
            check_all(
                source,
                ("sea_refl_warm_soft_lo",
                 "sea_refl_warm_soft_hi"),
                r"smoothstep\((-?[\d.]+), ([\d.]+), "
                r"refl_excess\)", text)
            check_lit(
                source, "sea_refl_warm_g_cut",
                rf"sky_refl = sky_refl - {vec}\(refl_warm, "
                r"refl_warm \* ([\d.]+), 0\.0\);", text)
            # v13 rock albedo crack network + crack AO
            check_all(
                source,
                ("rock_crack_width_lo", "rock_crack_freq_lo"),
                rf"crack_lo = 1\.0 - smoothstep\(0\.0, "
                rf"([\d.]+), abs\(fbm\(p \* ([\d.]+) \+ "
                rf"{vec}\(9\.0\), 3", text)
            check_all(
                source,
                ("rock_crack_width_hi", "rock_crack_freq_hi"),
                rf"crack_hi = 1\.0 - smoothstep\(0\.0, "
                rf"([\d.]+), abs\(fbm\(p \* ([\d.]+) \+ "
                rf"{vec}\(19\.0\), 3", text)
            check_lit(source, "rock_crack_hi_weight",
                      r"crack = clamp\(crack_lo \+ "
                      r"([\d.]+) \* crack_hi", text)
            check_lit(source, "rock_crack_albedo_strength",
                      r"albedo = albedo \* \(1\.0 - "
                      r"([\d.]+) \* crack\);", text)
            check_lit(source, "rock_crack_ao_strength",
                      r"clamp\(p\.y \* 0\.8 \+ 0\.5, 0\.0, "
                      r"1\.0\)\) \* \(1\.0 - ([\d.]+) \* "
                      r"crack\)", text)
            # v14 trough / reflection hue+roughness /
            # rock grounding (defaults above name pre-v14
            # drift by value)
            check_all(
                source,
                ("sea_refl_desat_near", "sea_refl_desat_far"),
                r"refl_desat = mix\(([\d.]+), ([\d.]+), "
                r"clamp\(t / 900\.0", text)
            check_vec3(
                source, "sea_refl_cool_tint",
                rf"vec3?\(refl_lum\) \* {vec}\(([\d.]+), "
                r"([\d.]+), ([\d.]+)\)"
                if vec == "vec3" else
                rf"float3\(refl_lum\) \* {vec}\(([\d.]+), "
                r"([\d.]+), ([\d.]+)\)", text)
            check_lit(source, "sea_refl_mauve_g_lift",
                      r"sky_refl\.y = sky_refl\.y \+ "
                      r"refl_mauve \* ([\d.]+);", text)
            check_all(
                source,
                ("sea_trough_gate_lo", "sea_trough_gate_hi"),
                r"trough = 1\.0 - smoothstep\((-?[\d.]+), "
                r"([\d.]+), wave_h\);", text)
            check_vec3(
                source, "sea_trough_color",
                rf"deep = mix\(deep, {vec}\(([\d.]+), "
                r"([\d.]+), ([\d.]+)\), trough \*", text)
            check_lit(source, "sea_trough_mix",
                      r"trough \* ([\d.]+)\);", text)
            check_all(
                source,
                ("rock_contact_core_floor",
                 "rock_contact_core_lo",
                 "rock_contact_core_hi"),
                r"contact_core = mix\(([\d.]+), 1\.0, "
                r"smoothstep\((-?[\d.]+), ([\d.]+), "
                r"rd2\)\);", text)
            check_all(
                source,
                ("rock_contact_skirt_floor",
                 "rock_contact_skirt_lo",
                 "rock_contact_skirt_hi"),
                r"contact_skirt = mix\(([\d.]+), 1\.0, "
                r"smoothstep\((-?[\d.]+), ([\d.]+), "
                r"rd2\)\);", text)
            check_all(
                source,
                ("rock_base_ao_floor", "rock_base_ao_lo",
                 "rock_base_ao_hi"),
                r"mix\(([\d.]+), 1\.0, "
                r"smoothstep\((-?[\d.]+), ([\d.]+), "
                r"p\.y \+ base_wob\)\);", text)
            # v15 wave-face / rock base / foam break /
            # sand HF decay (defaults above name pre-v15
            # drift by value)
            # v25 slope detail frequency spatial
            # modulation (defaults above name pre-v25
            # drift by value; detail_freq base literal
            # carries sea_slope_detail_freq)
            check_all(
                source,
                ("sea_detail_patch_freq_x",
                 "sea_detail_patch_freq_z"),
                rf"detail_patch = fbm\({vec}\(p\.x \* "
                r"([\d.]+), 27\.0, p\.z \* ([\d.]+)\)",
                text)
            # v26 slope detail frequency anisotropy
            # (defaults above name pre-v26 drift)
            check_all(
                source, ("sea_detail_freq_x_mult",),
                r"detail_freq \* ([\d.]+), 13\.0",
                text, min_count=3)
            check_all(
                source, ("sea_detail_freq_z_mult",),
                r"detail_freq \* ([\d.]+)\)",
                text, min_count=3)
            check_all(
                source,
                ("sea_slope_detail_freq",
                 "sea_detail_freq_var",
                 "sea_detail_freq_var"),
                r"detail_freq = ([\d.]+) \* mix\(1\.0 - "
                r"([\d.]+), 1\.0 \+ ([\d.]+), "
                r"detail_patch\);", text)
            check_all(
                source,
                ("sea_detail_amp_var", "sea_detail_amp_var"),
                r"slope_amp = slope_amp \* mix\(1\.0 - "
                r"([\d.]+), 1\.0 \+ ([\d.]+), "
                r"detail_patch\);", text)
            check_all(
                source,
                ("sea_slope_detail_amp", "sea_slope_detail_decay"),
                r"slope_amp = ([\d.]+) \* exp\(-t \* "
                r"([\d.]+)\);", text)
            check_all(
                source,
                ("sea_slope_low_freq", "sea_slope_low_freq"),
                rf"slope_l0 = fbm\({vec}\(p\.x \* ([\d.]+), "
                r"23\.0, p\.z \* ([\d.]+)\)", text)
            check_all(
                source,
                ("sea_slope_low_amp", "sea_slope_low_decay"),
                r"slope_lamp = ([\d.]+) \* exp\(-t \* "
                r"([\d.]+)\);", text)
            check_all(
                source, ("sea_slope_aniso_x",),
                r"\(slope_[nl]0 - slope_[nl]x\) \* "
                r"slope_l?amp \* ([\d.]+),", text,
                min_count=2)
            check_all(
                source,
                ("sea_face_patch_freq_x",
                 "sea_face_patch_freq_z"),
                rf"face_patch = fbm\({vec}\(p\.x \* "
                r"([\d.]+), 17\.0, p\.z \* ([\d.]+)\)",
                text)
            check_lit(
                source, "sea_sss_patch_floor",
                r"sss_gate = sss_gate \* mix\(([\d.]+), "
                r"1\.0, smoothstep\(0\.35, 0\.70, "
                r"face_patch\)\);", text)
            check_lit(source, "sea_face_refl_floor",
                      r"face_lift = ([\d.]+) \* trough", text)
            check_all(
                source,
                ("sea_glitter_rough_near",
                 "sea_glitter_rough_far"),
                r"float rough = mix\(([\d.]+), ([\d.]+), "
                r"clamp\(t / 900\.0", text)
            # v24 wave-face roughness spatial variation
            # (defaults above name pre-v24 drift by value)
            check_all(
                source,
                ("sea_rough_patch_freq",
                 "sea_rough_patch_freq"),
                rf"rough_patch = fbm\({vec}\(p\.x \* "
                r"([\d.]+), 19\.0, p\.z \* ([\d.]+)\)",
                text)
            check_all(
                source,
                ("sea_rough_desat_var",
                 "sea_rough_desat_var"),
                r"refl_desat = refl_desat \* mix\(1\.0 - "
                r"([\d.]+), 1\.0 \+ ([\d.]+), "
                r"rough_patch\);", text)
            check_all(
                source, ("sea_face_rough_grad_shift",),
                r"face_grad = clamp\(face_grad \+ \(0\.5 - "
                r"rough_patch\) \* ([\d.]+), 0\.0, 1\.0\);",
                text)
            check_all(
                source,
                ("sea_rough_patch_amp",
                 "sea_rough_patch_amp"),
                r"float rough = mix\([\d.]+, [\d.]+, "
                r"clamp\(t / 900\.0, 0\.0, 1\.0\)\) \* "
                r"mix\(1\.0 - ([\d.]+), 1\.0 \+ ([\d.]+), "
                r"rough_patch\)", text)
            check_lit(
                source, "sea_glitter_strength",
                r"clamp\(t / 900\.0, 0\.0, 1\.0\)\)"
                r"(?: \* mix\(1\.0 - [\d.]+, 1\.0 \+ "
                r"[\d.]+, rough_patch\))?"
                r"(?: \* \(1\.0 \+ [\d.]+ \* "
                r"sea_near_w\))?"
                r"(?: \*\s*\(0\.75 \+ 0\.50 \* gust\(U\)\))?;"
                r"(?:\s*rough = rough \* mix\(1\.0, "
                r"mix\(1\.0 - [\d.]+, 1\.0 \+ [\d.]+, "
                r"near_patch\), sea_near_w\);)?"
                r"(?:\s*rough = max\(rough, [\d.]+\);)?"
                r"(?:\s*float sea_spec_norm = [^;]+;)?"
                r"(?:\s*float sea_spec_wide_norm = [^;]+;)?"
                r"\s*col = col \+ SUN_COL \* ([\d.]+) "
                r"(?:\* sea_spec_norm )?"
                r"\* ggx\(n, v, SUN_DIR, rough", text)
            check_all(
                source,
                ("rock_base_disp_freq", "rock_base_disp_freq",
                 "rock_base_disp_amp"),
                rf"base_disp = \(fbm\({vec}\(p\.x \* "
                r"([\d.]+), c\.y \* 7\.0 \+ 3\.0, "
                r"p\.z \* ([\d.]+)\)(?:, 2, U|, 2)\) "
                r"- 0\.5\) \* ([\d.]+) \*", text)
            check_lit(
                source, "rock_disp_gate_lo",
                r"return d \+ disp \* "
                r"smoothstep\((-?[\d.]+), 0\.35, p\.y\) "
                r"\+ base_disp;", text)
            check_lit(
                source, "rock_base_ao_wobble",
                rf"base_wob = \(fbm\({vec}\(p\.x \* "
                r"[\d.]+, 3\.0, p\.z \* [\d.]+\)"
                r"(?:, 2, U|, 2)\) - 0\.5\) \* "
                r"([\d.]+);", text)
            check_lit(
                source, "rock_ground_shadow_strength",
                r"shade = min\(shade, 1\.0 - ([\d.]+) "
                r"\* s\);", text)
            check_lit(source, "rock_hit_floor_y",
                      r"dist < 0\.012 && p\.y > "
                      r"(-?[\d.]+)", text)
            check_all(
                source,
                ("foam_break_floor", "foam_break_lo",
                 "foam_break_hi", "foam_break_freq",
                 "foam_break_freq"),
                rf"foam_break = mix\(([\d.]+), 1\.0, "
                rf"smoothstep\(([\d.]+), ([\d.]+), "
                rf"fbm\({vec}\(p\.x \* ([\d.]+), 9\.0, "
                r"p\.z \* ([\d.]+)\)", text, min_count=3)
            if vec == "vec3":
                check_all(
                    source,
                    ("foam_bubble_freq", "foam_bubble_freq"),
                    r"bubble = fbm\(vec3\(p\.x \* "
                    r"([\d.]+), 5\.0, p\.z \* ([\d.]+)\), "
                    r"2\);", text, min_count=2)
            else:
                check_all(
                    source, ("foam_bubble_freq",),
                    r"bubble = foam_bubbles\(p\.xz, "
                    r"([\d.]+), U\);", text, min_count=2)
            check_all(
                source, ("sand_hf_start_m", "sand_hf_decay"),
                r"grain_fade = fade \* exp\(-max\(t - "
                r"([\d.]+), 0\.0\) \* ([\d.]+)\);", text)
            check_lit(
                source, "sand_palette_floor",
                rf"albedo = mix\({vec}\(0\.62, 0\.50, "
                r"0\.36\), albedo, mix\(([\d.]+), 1\.0, "
                r"grain_fade\)\);", text)
            check_lit(
                source, "sand_ripple_floor",
                r"\(1\.0 - wet\) \* mix\(([\d.]+), "
                r"1\.0, grain_fade\)", text)
            # v16 foam fine layer / internal shade / alpha
            # cap, sand grain scale+normal curve, glitter
            # wide lobe (defaults above name pre-v16 drift)
            check_all(
                source,
                ("foam_fine_freq", "foam_fine_freq"),
                rf"foam_fine = fbm\({vec}\(p\.x \* "
                r"([\d.]+), 7\.0, p\.z \* ([\d.]+)\)",
                text, min_count=3)
            check_all(
                source, ("foam_fine_weight",),
                r"\+ foam_fine \* ([\d.]+)"
                r"(?: \+ 0\.18 \* sin| \+ \(foam_chip|\))",
                text, min_count=5)
            check_all(
                source,
                ("foam_shade_floor", "foam_shade_amp"),
                r"foam_shade = ([\d.]+) \+ ([\d.]+) "
                r"\* foam_tex;", text, min_count=3)
            check_all(
                source, ("foam_alpha_max",),
                r"(?:foam|wash) = (?:foam|wash) \* "
                r"([\d.]+);", text, min_count=2)
            check_all(
                source, ("sand_grain_scale_m",),
                r"float scale = ([\d.]+) \* \(0\.72",
                text)
            check_all(
                source, ("sand_grain_scale_m",),
                r"fade = clamp\(([\d.]+) / \(fp \* "
                r"2\.4\)", text)
            check_all(
                source,
                ("sand_grain_normal_amp",
                 "sand_grain_normal_amp"),
                rf"gn = normalize\({vec}\(off\.x \* "
                r"([\d.]+) \+ tilt\.x, 1\.05, off\.y "
                r"\* ([\d.]+) \+ tilt\.y\)\)", text)
            check_all(
                source, ("sand_grain_tilt",),
                r"hash21\(idcell, 39\.0(?:, U)?\) - "
                r"0\.5\) \* ([\d.]+);", text)
            check_all(
                source,
                ("sand_edge_floor", "sand_edge_amp",
                 "sand_dome_base", "sand_dome_amp"),
                r"mix\(1\.0, \(([\d.]+) \+ ([\d.]+) "
                r"\* edge\) \* \(([\d.]+) \+ "
                r"([\d.]+) \* dome\), grain_fade\)",
                text)
            check_all(
                source, ("sand_fine_amp",),
                r"albedo = albedo \* \(0\.9[\d]* \+ "
                r"([\d.]+) \* fine \* grain_fade", text)
            check_all(
                source,
                ("sand_normal_start_m", "sand_normal_decay"),
                r"grain_norm = grain_fade \* "
                r"exp\(-max\(t - ([\d.]+), 0\.0\) \* "
                r"([\d.]+)\);", text)
            check_all(
                source,
                ("sea_glitter_wide_strength",
                 "sea_glitter_wide_rough_mult"),
                r"col = col \+ SUN_COL \* ([\d.]+) "
                r"(?:\* sea_spec_wide_norm )?"
                r"\* ggx\(n, v, SUN_DIR, rough \* "
                r"([\d.]+)", text)
            check_all(
                source,
                ("sea_face_patch_lo", "sea_face_patch_hi"),
                r"face_lift = [\d.]+ \* trough \* "
                r"smoothstep\(([\d.]+), ([\d.]+), "
                r"face_patch\)", text)
            # v17 foam chip breakup / sand wind streaks /
            # face normal softening (defaults above name
            # pre-v17 drift by value)
            check_all(
                source,
                ("foam_chip_freq", "foam_chip_freq"),
                rf"foam_chip = fbm\({vec}\(p\.x \* "
                r"([\d.]+), 11\.0, p\.z \* ([\d.]+)\)",
                text, min_count=3)
            check_all(
                source, ("foam_chip_amp",),
                r"\(foam_chip - 0\.5\) \* ([\d.]+)\)",
                text, min_count=5)
            check_all(
                source, ("sand_wind_freq",),
                rf"wind = fbm\({vec}\((?:p\.x|sand_q\.x) \* 0\.22 "
                r"\+ (?:p\.z|sand_q\.y) \* 0\.10 \+ wind_bend \* "
                r"[\d.]+ \* [\d.]+, 31\.0, \((?:p\.z|sand_q\.y) \* "
                r"([\d.]+) - (?:p\.x|sand_q\.x) \* 0\.55\) \* wind_fjit " r"\* wind_coarse_scale",
                text)
            check_all(
                source, ("sand_wind_fine_freq",),
                rf"wind_fine = fbm\({vec}\((?:p\.x|sand_q\.x) \* "
                r"0\.85 \+ (?:p\.z|sand_q\.y) \* 0\.35 \+ wind_bend \* "
                r"[\d.]+ \* [\d.]+, 37\.0, \((?:p\.z|sand_q\.y) \* "
                r"([\d.]+) - (?:p\.x|sand_q\.x) \* 1\.45\) \* wind_fjit " r"\* wind_coarse_scale",
                text)
            check_all(
                source, ("sand_wind_albedo_amp",),
                r"albedo = albedo \* \(1\.0 \+ "
                r"wind_streak \* (?:mix\([\d.]+, 1\.0, "
                r"sand_ripple_env_n\) \* )?([\d.]+) \* "
                r"wind_fade\);", text)
            check_all(
                source, ("sand_wind_normal_amp",),
                rf"rn = rn \+ {vec}\(wind_streak \* "
                r"0\.10, 0\.0, wind_streak \* "
                r"([\d.]+)\) \* wind_fade;", text)
            # v27 nearshore soften cut rides on the
            # soften literal (default above names
            # pre-v27 drift by value)
            check_all(
                source, ("sea_face_normal_soften",
                         "sea_near_soften_cut"),
                r"n = normalize\(mix\(n, n_base, "
                r"([\d.]+) \* \(1\.0 - ([\d.]+) "
                r"\* sea_near_w\) \* "
                r"smoothstep\(0\.25, 0\.75, "
                r"face_patch\)\)\);", text)
            # v18 foam thickness / wind bend+jitter / sun
            # disc+glow layering (defaults above name
            # pre-v18 drift by value)
            check_all(
                source,
                ("foam_thick_freq", "foam_thick_freq"),
                rf"foam_thick = fbm\({vec}\(p\.x \* "
                r"([\d.]+), 15\.0, p\.z \* ([\d.]+)\)",
                text, min_count=3)
            check_all(
                source,
                ("foam_thick_lo", "foam_thick_hi",
                 "foam_thick_noise_weight",
                 "foam_thick_noise_weight"),
                r"foam_thick_gate = smoothstep\(([\d.]+), "
                r"([\d.]+), foam_thick \* ([\d.]+) \+ "
                r"foam_tex \* \(1\.0 - ([\d.]+)\)\);",
                text, min_count=3)
            check_vec3(
                source, "foam_wet_tint",
                rf"foam_col = mix\({vec}\(([\d.]+), "
                rf"([\d.]+), ([\d.]+)\), {vec}\(0\.93, "
                r"0\.90, 0\.87\), mix\([\d.]+, 1\.0, "
                r"foam_thick_gate\)\);", text)
            check_all(
                source, ("foam_wet_tint_floor",),
                r"0\.87\), mix\(([\d.]+), 1\.0, "
                r"foam_thick_gate\)", text, min_count=3)
            check_all(
                source, ("foam_thin_alpha_floor",),
                r"\* mix\(([\d.]+), 1\.0, "
                r"foam_thick_gate\)", text, min_count=3)
            check_all(
                source,
                ("sand_wind_bend_freq",
                 "sand_wind_bend_freq"),
                rf"wind_bend = fbm\({vec}\(p\.x \* "
                r"([\d.]+), 41\.0, p\.z \* ([\d.]+)\)",
                text)
            check_all(
                source,
                ("sand_wind_fjit_freq",
                 "sand_wind_fjit_freq",
                 "sand_wind_freq_jitter"),
                rf"wind_fjit = 1\.0 \+ \(fbm\({vec}"
                r"\(p\.x \* ([\d.]+), 43\.0, p\.z \* "
                r"([\d.]+)\)(?:, 2, U|, 2)\) - 0\.5\) "
                r"\* ([\d.]+);", text)
            check_all(
                source, ("sand_wind_bend_amp",),
                r"wind_bend \* ([\d.]+)", text,
                min_count=5)
            check_all(
                source,
                ("sun_glow_wide_exp",
                 "sun_glow_wide_strength",
                 "sun_glow_mid_exp",
                 "sun_glow_mid_strength",
                 "sun_glow_inner_exp",
                 "sun_glow_inner_strength",
                 "sun_glow_core_exp",
                 "sun_glow_core_strength"),
                r"pow\(sd, ([\d.]+)\) \* ([\d.]+) \+ "
                r"pow\(sd, ([\d.]+)\) \* ([\d.]+) \+ "
                r"pow\(sd, ([\d.]+)\) \* ([\d.]+) \+ "
                r"pow\(sd, ([\d.]+)\) \* ([\d.]+)\)",
                text)
            check_all(
                source,
                ("sun_disc_edge_lo", "sun_disc_edge_hi"),
                r"sun_disc = smoothstep\(([\d.]+), "
                r"([\d.]+), sd_disc\);", text)
            # v26 refraction squash + lower-limb
            # extinction (defaults above name pre-v26
            # drift by value)
            check_all(
                source, ("sun_refr_squash",),
                rf"sun_refr_dir = normalize\({vec}\(dir\.x, "
                r"SUN_DIR\.y \+ \(dir\.y - SUN_DIR\.y\) "
                r"\* ([\d.]+), dir\.z\)\);", text)
            check_all(
                source, ("sun_lower_extinct_scale",),
                r"sun_lower = clamp\(\(SUN_DIR\.y - "
                r"dir\.y\) \* ([\d.]+), 0\.0, 1\.0\);",
                text)
            check_all(
                source,
                ("sun_lower_extinct_amp",
                 "sun_lower_extinct_amp"),
                rf"sun_disc_col = sun_disc_col \* "
                rf"\(1\.0 - ([\d.]+) \* sun_lower \* "
                rf"sun_lower\) \* mix\({vec}\(1\.0, 1\.0, "
                rf"1\.0\), {vec}\(1\.0, 0\.72, 0\.55\), "
                r"([\d.]+) \* sun_lower\);", text)
            # v25 sun_mu normalisation ref = edge_hi
            check_all(
                source, ("sun_disc_edge_hi",),
                r"sun_mu = sqrt\(clamp\(1\.0 - "
                r"\(1\.0 - sd_disc\) / \(1\.0 - ([\d.]+)\),",
                text)
            check_vec3(
                source, "sun_disc_edge_color",
                rf"sun_disc_col = mix\({vec}\(([\d.]+), "
                rf"([\d.]+), ([\d.]+)\), {vec}\(",
                text)
            check_vec3(
                source, "sun_disc_color",
                rf"sun_disc_col = mix\({vec}\([\d.]+, "
                rf"[\d.]+, [\d.]+\), {vec}\(([\d.]+), "
                r"([\d.]+), ([\d.]+)\), sun_limb\)",
                text)
            check_all(
                source,
                ("sun_disc_strength", "sun_limb_floor"),
                r"sun_limb\) \* ([\d.]+) \* "
                r"mix\(([\d.]+), 1\.0, sun_limb\);",
                text)
            # v19 sun limb/blend, near sand, face sky
            # gradient+dispersion (defaults above name
            # pre-v19 drift by value)
            mm = re.search(
                r"sun_limb = ([\d.]+) \+ ([\d.]+) \* "
                r"pow\(sun_mu, ([\d.]+)\);", text)
            check(source, "sun_limb_lift", look["sun_limb_lift"],
                  float(mm.group(1)) if mm else None, tol=1e-6)
            check(source, "sun_limb_lift_complement",
                  1.0 - look["sun_limb_lift"],
                  float(mm.group(2)) if mm else None, tol=1e-6)
            check(source, "sun_limb_exp", look["sun_limb_exp"],
                  float(mm.group(3)) if mm else None, tol=1e-6)
            # v20 distance-scaled wind wavelength
            check_all(
                source,
                ("sand_wind_dist_ref_m", "sand_wind_dist_exp",
                 "sand_wind_dist_max"),
                r"wind_dist_scale = clamp\(pow\(([\d.]+) / "
                r"max\(t, 2\.0\), ([\d.]+)\), 1\.0, "
                r"([\d.]+)\);", text)
            check_all(
                source, ("sand_wind_coarse_dist_mix",),
                r"wind_coarse_scale = mix\(1\.0, "
                r"wind_dist_scale, ([\d.]+) \* "
                r"wind_near_gate\);", text)
            check_all(
                source, ("sun_disc_blend",),
                r"col = mix\(col, sun_disc_col, "
                r"sun_disc \* ([\d.]+)\);", text)
            check_all(
                source,
                ("sand_wind_near_start_m",
                 "sand_wind_near_decay"),
                r"wind_near_gate = exp\(-max\(t - "
                r"([\d.]+), 0\.0\) \* ([\d.]+)\);",
                text)
            check_all(
                source, ("sand_wind_near_freq",),
                rf"wind_near = fbm\({vec}\((?:p\.x|sand_q\.x) \* "
                r"1\.10 \+ (?:p\.z|sand_q\.y) \* 0\.45 \+ "
                r"wind_bend \* [\d.]+ \* [\d.]+, "
                r"47\.0, \((?:p\.z|sand_q\.y) \* ([\d.]+) - "
                r"(?:p\.x|sand_q\.x) \* 1\.90\) \* wind_fjit " r"\* wind_dist_scale",
                text)
            check_all(
                source,
                ("sand_wind_coarse_near_weight",
                 "sand_wind_near_weight"),
                r"wind_streak = \(wind - 0\.5\) \* "
                r"mix\(0\.72, ([\d.]+), "
                r"wind_near_gate\) \+ \(wind_fine "
                r"- 0\.5\) \* 0\.28 \+ "
                r"\(wind_near - 0\.5\) \* "
                r"([\d.]+) \* wind_near_gate;",
                text)
            check_all(
                source, ("sand_ripple_near_freq",),
                r"ripple_near_ph = dot\((?:p\.xz|sand_q), "
                rf"{vec.replace('3','2')}\(0\.90, "
                r"([\d.]+)\)\)", text)
            check_all(
                source,
                ("sand_ripple_coarse_near_scale",),
                r"mix\(0\.40, 1\.0, grain_fade\) "
                r"\* mix\(1\.0, ([\d.]+), "
                r"wind_near_gate\)"
                r"(?: \* sand_ripple_env)?;", text)
            check_all(
                source, ("sand_ripple_near_amp",),
                r"\* wind_near_gate \* ([\d.]+)"
                r"(?: \* sand_ripple_env)?;",
                text)
            check_all(
                source,
                ("sea_face_grad_lo", "sea_face_grad_hi"),
                r"face_grad = smoothstep\(([\d.]+), "
                r"([\d.]+), refl\.y\);", text)
            check_all(
                source, ("sea_face_dispersion",),
                r"face_disp = ([\d.]+) \* \(0\.5 "
                r"\+ 0\.5 \* face_patch\);", text)
            # v23 segmented three-stop face-sky sampling
            # (defaults above name pre-v23 drift by value)
            check_vec3(
                source, "sea_face_sky_horizon",
                rf"face_sky = mix\({vec}\(([\d.]+), "
                rf"([\d.]+), ([\d.]+)\), {vec}\([\d.]+, "
                r"[\d.]+, [\d.]+\), smoothstep\(0\.0, "
                r"[\d.]+, face_grad\)\);",
                text)
            check_vec3(
                source, "sea_face_sky_mid",
                rf"face_sky = mix\({vec}\([\d.]+, "
                rf"[\d.]+, [\d.]+\), {vec}\(([\d.]+), "
                r"([\d.]+), ([\d.]+)\), smoothstep\(0\.0, "
                r"[\d.]+, face_grad\)\);",
                text)
            check_vec3(
                source, "sea_face_sky_zenith",
                rf"face_sky = mix\(face_sky, {vec}\("
                r"([\d.]+), ([\d.]+), ([\d.]+)\), "
                r"smoothstep\([\d.]+, 1\.0, face_grad\)\);",
                text)
            check_all(
                source,
                ("sea_face_grad_mid", "sea_face_grad_mid"),
                r"smoothstep\(0\.0, ([\d.]+), face_grad\)\);"
                r"\s*face_sky = mix\(face_sky, \w+\([\d.]+, "
                r"[\d.]+, [\d.]+\), smoothstep\(([\d.]+), "
                r"1\.0, face_grad\)\);",
                text)
            check_all(
                source,
                ("sea_face_lum_floor", "sea_face_refl_gain"),
                r"face_col = face_sky \* \(max\(refl_lum, "
                r"([\d.]+)\) / max\(face_lum, 0\.001\)\) "
                r"\* ([\d.]+);", text)
            check_all(
                source,
                ("sea_face_fres_floor",
                 "sea_face_slope_var"),
                r"face_lift = face_lift \* "
                r"mix\(([\d.]+), 1\.0, face_fcurve\) \* "
                r"\(1\.0 \+ \(slope_n0 - 0\.5\) "
                r"\* ([\d.]+)\);", text)
            # v21 HG forward lobe / disc glow+vgrad /
            # face fresnel curve (defaults above name
            # pre-v21 drift by value)
            check_all(
                source,
                ("sun_fwd_strength", "sun_fwd_g",
                 "sun_fwd_g", "sun_fwd_g", "sun_fwd_g",
                 "sun_fwd_g"),
                r"sun_fwd = ([\d.]+) \* \(1\.0 - "
                r"([\d.]+) \* ([\d.]+)\) / pow\(1\.0 \+ "
                r"([\d.]+) \* ([\d.]+) - 2\.0 \* "
                r"([\d.]+) \* sd, 1\.5\);", text)
            check_vec3(
                source, "sun_disc_glow_color",
                rf"sun_disc_col = sun_disc_col \+ {vec}\("
                r"([\d.]+), ([\d.]+), ([\d.]+)\) \* "
                r"[\d.]+ \* pow\(sun_mu,", text)
            check_all(
                source,
                ("sun_disc_glow_strength",
                 "sun_disc_glow_exp"),
                r"\* ([\d.]+) \* pow\(sun_mu, "
                r"([\d.]+)\);", text)
            check_all(
                source, ("sun_disc_vgrad_scale",),
                r"sun_vgrad = clamp\(0\.5 \+ "
                r"\(dir\.y - SUN_DIR\.y\) \* "
                r"([\d.]+), 0\.0, 1\.0\);", text)
            check_all(
                source, ("sun_disc_vgrad_strength",),
                r"sun_disc_col = sun_disc_col \* "
                r"\(1\.0 - ([\d.]+) \* "
                r"\(1\.0 - sun_vgrad\)\)", text)
            check_all(
                source, ("sea_face_fres_exp",),
                r"face_fcurve = pow\(clamp\(fres, 0\.0, "
                r"1\.0\), ([\d.]+)\);", text)
            check_all(
                source,
                ("sea_face_fres_grad_mix",
                 "sea_face_fres_grad_mix"),
                r"face_grad = clamp\(face_grad \* "
                r"\(1\.0 - ([\d.]+)\) \+ "
                r"\(1\.0 - face_fcurve\) \* "
                r"([\d.]+), 0\.0, 1\.0\);", text)
            # v22 rim feather hue bridge / face chroma
            # expansion (defaults above name pre-v22
            # drift by value)
            check_all(
                source,
                ("sun_rim_feather_gain",
                 "sun_rim_feather_strength",
                 "sun_rim_feather_exp"),
                r"sun_disc_col = mix\(col \* ([\d.]+), "
                r"sun_disc_col, 1\.0 - ([\d.]+) \* "
                r"\(1\.0 - pow\(sun_mu, ([\d.]+)\)\)\);",
                text)
            # v27 nearshore face chroma cut rides on
            # the chroma literal (default above names
            # pre-v27 drift by value)
            check_all(
                source, ("sea_face_chroma",
                         "sea_near_face_chroma_cut"),
                rf"face_sky = mix\({vec}\(face_lum\), "
                r"face_sky, ([\d.]+) \* \(1\.0 - "
                r"([\d.]+) \* sea_near_w\)\);", text)
            if look_ver >= 3:
                check_all(
                    source,
                    ("cloud_shape_thr_offset",
                     "cloud_shape_thr_height_slope"),
                    r"thr = \(([\d.]+) - COVERAGE\) \+ hf \* hf "
                    r"\* ([\d.]+);", text, min_count=2)
                check_all(source, ("cloud_density_slope",),
                          r"\(shape - thr\) \* ([\d.]+)", text,
                          min_count=2)
                check_all(
                    source,
                    ("cloud_billow_freq", "cloud_billow_freq_y",
                     "cloud_billow_freq"),
                    rf"bq = {vec}\(p\.x \* ([\d.]+), p\.y \* "
                    r"([\d.]+), p\.z \* ([\d.]+)\);", text)
                check_all(
                    source,
                    ("cloud_billow_freq",
                     "cloud_billow_remap_lo",
                     "cloud_billow_remap_scale"),
                    r"billow = clamp\(\(worley3\(bq \+ FIELD_OFF "
                    r"\* ([\d.]+)(?:, U)?\) - ([\d.]+)\) \* "
                    r"([\d.]+), 0\.0, 1\.0\);", text)
                check_all(
                    source,
                    ("cloud_billow2_freq_mult",
                     "cloud_billow2_remap_lo",
                     "cloud_billow2_remap_scale"),
                    rf"billow2 = clamp\(\(worley3\(bq \* "
                    rf"([\d.]+) \+ {vec}\(5\.0\)(?:, U)?\) - "
                    r"([\d.]+)\) \* ([\d.]+), 0\.0, 1\.0\);",
                    text)
                check_all(
                    source,
                    ("cloud_erosion_freq",
                     "cloud_erosion_freq_y",
                     "cloud_erosion_freq"),
                    rf"(?<![A-Za-z_])ero = fbm\({vec}\(p\.x \* ([\d.]+), "
                    r"p\.y \* ([\d.]+), p\.z \* ([\d.]+)\)",
                    text)
                check_all(
                    source,
                    ("cloud_billow_center",
                     "cloud_billow_base_coeff",
                     "cloud_billow_height_coeff"),
                    r"dens = dens \+ \(billow - ([\d.]+)\) \* "
                    r"\(([\d.]+) \+ ([\d.]+) \* hf\);", text)
                check_all(
                    source,
                    ("cloud_billow_center", "cloud_billow2_coeff"),
                    r"dens = dens \+ \(billow2 - ([\d.]+)\) \* "
                    r"([\d.]+) \* hf;", text)
                check_all(
                    source,
                    ("cloud_erosion_base_coeff",
                     "cloud_erosion_height_coeff"),
                    r"dens = dens - \(ero - 0\.5\) \* "
                    r"\(([\d.]+) \+ ([\d.]+) \* hf\);", text)
                check_all(
                    source,
                    ("cloud_base_profile_boost",
                     "cloud_base_profile_height",
                     "cloud_final_density_scale"),
                    r"mix\(([\d.]+), 1\.0, smoothstep\(0\.0, "
                    r"([\d.]+), hf\)\) \* ([\d.]+)", text,
                    min_count=2)
                check_all(
                    source,
                    ("cloud_base_dark_factor",),
                    r"ambient = ambient \* mix\(([\d.]+), 1\.0, "
                    r"cloud_vert_w\);", text)
                # v6 edge erosion + ACES (defaults above make
                # v3/v4/v5 checks name this drift by value)
                check_all(
                    source,
                    ("cloud_edge_band_rise_lo",
                     "cloud_edge_band_rise_hi",
                     "cloud_edge_band_fall_lo",
                     "cloud_edge_band_fall_hi"),
                    r"edge_band = smoothstep\((-?[\d.]+), "
                    r"([\d.]+), dens\) \* \(1\.0 - "
                    r"smoothstep\(([\d.]+), ([\d.]+), dens\)\);",
                    text)
                check_all(
                    source,
                    ("cloud_edge_erosion_freq",
                     "cloud_edge_erosion_freq_y",
                     "cloud_edge_erosion_freq"),
                    rf"edge_n = fbm\({vec}\(p\.x \* ([\d.]+), "
                    r"p\.y \* ([\d.]+), p\.z \* ([\d.]+)\)",
                    text)
                check_all(
                    source,
                    ("cloud_edge_erosion_center",
                     "cloud_edge_erosion_coeff"),
                    r"dens = dens - \(edge_n - ([\d.]+)\) \* "
                    r"([\d.]+) \* edge_band;", text)
                # v7 interior billow detail (defaults above
                # make v3-v6 checks name this drift by value)
                check_all(
                    source,
                    ("cloud_inner_band_lo", "cloud_inner_band_hi"),
                    r"inner_band = smoothstep\(([\d.]+), "
                    r"([\d.]+), dens\);", text)
                check_all(
                    source,
                    ("cloud_inner_freq", "cloud_inner_rot",
                     "cloud_inner_freq_y", "cloud_inner_freq",
                     "cloud_inner_rot"),
                    rf"inner_n = fbm\({vec}\(p\.x \* ([\d.]+) "
                    r"\+ p\.z \* ([\d.]+), p\.y \* ([\d.]+), "
                    r"p\.z \* ([\d.]+) - p\.x \* ([\d.]+)\)",
                    text)
                check_all(
                    source, ("cloud_inner_coeff",),
                    r"dens = dens \+ \(inner_n - 0\.50\) \* "
                    r"([\d.]+) \* inner_band;", text)
                if source == "tri_gen_v2":
                    # ACES body lives in v1; gen pins it via
                    # PATCHES replacement strings
                    check_lit(
                        source, "aces_shoulder_coeff",
                        r'0\.14\)", "\(x \* \(2\.51 \* x \+ '
                        r'0\.03\)\) / \(x \* \(([\d.]+) \* x',
                        text)
                    check_lit(
                        source, "aces_exposure",
                        r'"aces\(col \* [\d.]+\)", '
                        r'"aces\(col \* ([\d.]+)\)"', text)
                else:
                    check_lit(
                        source, "aces_shoulder_coeff",
                        r"\(x \* \(2\.51 \* x \+ 0\.03\)\) / "
                        r"\(x \* \(([\d.]+) \* x", text)
                    check_lit(
                        source, "aces_exposure",
                        r"exposure = ([\d.]+) \* \(1\.0 \+",
                        text)
                if look_ver >= 4:
                    # v22 segmented horizon gradient:
                    # horizon -> band stratum -> mid ->
                    # zenith (defaults above name
                    # pre-v22 drift by value)
                    check_vec3(
                        source, "sky_horizon",
                        rf"col = mix\({vec}\(([\d.]+), ([\d.]+), "
                        rf"([\d.]+)\), {vec}\([\d.]+, [\d.]+, "
                        r"[\d.]+\),\s*smoothstep\(0\.0, "
                        r"[\d.]+, h\)", text)
                    check_vec3(
                        source, "sky_horizon_band_color",
                        rf"col = mix\({vec}\([\d.]+, [\d.]+, "
                        rf"[\d.]+\), {vec}\(([\d.]+), ([\d.]+), "
                        r"([\d.]+)\),\s*smoothstep\(0\.0, "
                        r"[\d.]+, h\)", text)
                    check_all(
                        source, ("sky_horizon_band_hi",),
                        r"smoothstep\(0\.0, ([\d.]+), h\)\);\s*"
                        r"col = mix\(col,", text)
                    check_vec3(
                        source, "sky_mid",
                        rf"col = mix\(col, {vec}\(([\d.]+), "
                        rf"([\d.]+), ([\d.]+)\), "
                        rf"smoothstep\([\d.]+, [\d.]+, h\)\);\s*"
                        rf"col = mix\(col, {vec}\(", text)
                    check_all(
                        source,
                        ("sky_horizon_band_lo",
                         "sky_horizon_band_mid_hi",
                         "sky_zenith_blend_lo",
                         "sky_zenith_blend_hi"),
                        rf"col = mix\(col, {vec}\([\d.]+, "
                        rf"[\d.]+, [\d.]+\), smoothstep\("
                        rf"([\d.]+), ([\d.]+), h\)\);\s*"
                        rf"col = mix\(col, {vec}\([\d.]+, "
                        r"[\d.]+, [\d.]+\), smoothstep\("
                        r"([\d.]+), ([\d.]+), h\)\);",
                        text)
                    check_vec3(
                        source, "sky_zenith",
                        rf"col = mix\(col, {vec}\(([\d.]+), "
                        rf"([\d.]+), ([\d.]+)\), "
                        r"smoothstep\([\d.]+, [\d.]+, h\)\);\s*"
                        r"float haze_var", text)
                    # v25 zenith blend + sky luminance
                    # gradient + cloud temp tint
                    # (defaults above name pre-v25
                    # drift by value)
                    check_all(
                        source,
                        ("sky_grad_dark_amp",
                         "sky_grad_dark_lo",
                         "sky_grad_dark_hi"),
                        r"col = col \* \(1\.0 - ([\d.]+) "
                        r"\* smoothstep\(([\d.]+), "
                        r"([\d.]+), h\)\);", text)
                    # v26 horizon band desat/dark window
                    # (defaults above name pre-v26 drift)
                    check_all(
                        source,
                        ("sky_band_desat_rise",
                         "sky_band_desat_lo",
                         "sky_band_desat_hi"),
                        r"sky_band_w = smoothstep\(0\.0, "
                        r"([\d.]+), h\) \* \(1\.0 - "
                        r"smoothstep\(([\d.]+), ([\d.]+), "
                        r"h\)\);", text)
                    check_all(
                        source, ("sky_band_desat_amp",),
                        rf"col = mix\({vec}\(sky_band_lum\), "
                        r"col, 1\.0 - ([\d.]+) \* "
                        r"sky_band_w\);", text)
                    check_all(
                        source, ("sky_band_dark_amp",),
                        r"col = col \* \(1\.0 - ([\d.]+) "
                        r"\* sky_band_w\);", text)
                    check_vec3(
                        source, "cloud_shadow_tint",
                        rf"cloud_temp_tint = mix\({vec}\("
                        rf"([\d.]+), ([\d.]+), ([\d.]+)\), "
                        rf"{vec}\(", text)
                    check_vec3(
                        source, "cloud_lit_tint",
                        rf"cloud_temp_tint = mix\({vec}\("
                        rf"[\d.]+, [\d.]+, [\d.]+\), {vec}\("
                        r"([\d.]+), ([\d.]+), ([\d.]+)\), "
                        r"lt\);", text)
                    check_lit(
                        source, "sky_haze_add_strength",
                        r"pow\(1\.0 - h, 10\.0\) \* "
                        r"([\d.]+);", text)
                    # v24 horizon saturation gradient
                    check_all(
                        source,
                        ("sky_horizon_sat_floor",
                         "sky_horizon_sat_lo",
                         "sky_horizon_sat_hi"),
                        rf"col = mix\({vec}\(sky_lum\), col, "
                        r"mix\(1\.0, ([\d.]+), smoothstep\("
                        r"([\d.]+), ([\d.]+), h\)\)\);",
                        text)
                    check_vec3(
                        source, "cirrus_shadow",
                        rf"lit = mix\({vec}\(([\d.]+), ([\d.]+), "
                        rf"([\d.]+)\), {vec}\(", text)
                    check_vec3(
                        source, "cirrus_lit",
                        rf"lit = mix\({vec}\([\d.]+, [\d.]+, "
                        rf"[\d.]+\), {vec}\(([\d.]+), ([\d.]+), "
                        r"([\d.]+)\),\s*pow\(max\(mu", text)
                    # v27 nearshore glass / sun moat /
                    # cloud black top (defaults above
                    # name pre-v27 drift by value)
                    check_all(
                        source,
                        ("sea_near_gate_lo_m",
                         "sea_near_gate_hi_m"),
                        r"sea_near_w = 1\.0 - "
                        r"smoothstep\(([\d.]+), "
                        r"([\d.]+), t\);", text)
                    check_all(
                        source, ("sea_near_slope_boost",),
                        r"slope_amp = slope_amp \* "
                        r"\(1\.0 \+ ([\d.]+) \* "
                        r"sea_near_w\);", text)
                    check_all(
                        source, ("sea_near_desat_boost",),
                        r"refl_desat = refl_desat \+ "
                        r"([\d.]+) \* sea_near_w;", text)
                    check_all(
                        source, ("sea_near_rough_boost",),
                        r"rough_patch\) \* \(1\.0 \+ "
                        r"([\d.]+) \* sea_near_w\)",
                        text)
                    check_all(
                        source,
                        ("sun_moat_fall_lo",
                         "sun_moat_fall_hi"),
                        r"sun_moat_w = 1\.0 - "
                        r"smoothstep\(([\d.]+), "
                        r"([\d.]+), sun_mu\);", text)
                    check_vec3(
                        source, "sun_moat_fill_color",
                        rf"sun_disc_col = sun_disc_col "
                        rf"\+ {vec}\(([\d.]+), ([\d.]+), "
                        r"([\d.]+)\) \* [\d.]+ \* "
                        r"sun_moat_w;", text)
                    check_all(
                        source, ("sun_moat_fill_amp",),
                        rf"{vec}\([\d.]+, [\d.]+, "
                        r"[\d.]+\) \* ([\d.]+) \* "
                        r"sun_moat_w;", text)
                    check_all(
                        source,
                        ("cloud_top_gate_lo",
                         "cloud_top_gate_hi"),
                        r"cloud_top_w = smoothstep\("
                        r"([\d.]+), ([\d.]+), hf\);",
                        text)
                    check_all(
                        source,
                        ("cloud_top_ambient_lift",),
                        r"ambient = ambient \* "
                        r"\(1\.0 \+ ([\d.]+) \* "
                        r"cloud_top_w \* \(1\.0 - "
                        r"ao\)\);", text)
                    mm = re.search(
                        r"cloud_top_lit = sun_tint \* "
                        r"([\d.]+) \* cloud_top_w \* "
                        r"\(([\d.]+) \+ ([\d.]+) \* "
                        r"(?:lt|cloud_lt_sharp)\)", text)
                    check(source, "cloud_top_lit_amp",
                          look["cloud_top_lit_amp"],
                          float(mm.group(1)) if mm
                          else None, tol=1e-6)
                    check(source,
                          "cloud_top_lit_lt_floor",
                          look["cloud_top_lit_lt_floor"],
                          float(mm.group(2)) if mm
                          else None, tol=1e-6)
                    check(source,
                          "cloud_top_lit_lt_complement",
                          1.0
                          - look["cloud_top_lit_lt_floor"],
                          float(mm.group(3)) if mm
                          else None, tol=1e-6)
                    check_vec3(
                        source, "cloud_bounce_color",
                        rf"cloud_bounce = {vec}\("
                        rf"([\d.]+), ([\d.]+), "
                        r"([\d.]+)\) \* [\d.]+ \* "
                        r"\(1\.0 - (?:lt|cloud_lt_sharp)\)", text)
                    check_all(
                        source, ("cloud_bounce_amp",),
                        r"cloud_bounce = .*? \* "
                        r"([\d.]+) \* \(1\.0 - (?:lt|cloud_lt_sharp)\) "
                        r"\* \(1\.0 - cloud_top_w\);",
                        text)
                    # v28 sun edge scatter / cloud
                    # tower column (defaults above
                    # name pre-v28 drift by value)
                    check_all(
                        source,
                        ("cloud_tower_freq",
                         "cloud_tower_freq_y",
                         "cloud_tower_freq"),
                        rf"tower = fbm\({vec}\(p\.x \* "
                        r"([\d.]+), p\.y \* ([\d.]+) "
                        r"\+ 43\.0, p\.z \* "
                        r"([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_tower_freq",
                         "cloud_tower_freq_y",
                         "cloud_tower_freq"),
                        rf"cheap_tower = fbm\({vec}\("
                        r"p\.x \* ([\d.]+), p\.y \* "
                        r"([\d.]+) \+ 43\.0, p\.z \* "
                        r"([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_tower_center",
                         "cloud_tower_amp",
                         "cloud_tower_hf_lo",
                         "cloud_tower_hf_hi"),
                        r"dens = dens \+ \(tower - "
                        r"([\d.]+)\) \* ([\d.]+) \* "
                        r"smoothstep\(([\d.]+), "
                        r"([\d.]+), hf\);", text)
                    check_all(
                        source,
                        ("sun_edge_scatter_width_sd",),
                        r"sun_edge_scatter_w = exp\("
                        r"-max\(0\.99995 - sd_disc, "
                        r"0\.0\) / ([\d.]+)\)", text)
                    check_vec3(
                        source, "sun_edge_scatter_color",
                        rf"col = col \+ {vec}\("
                        rf"([\d.]+), ([\d.]+), "
                        r"([\d.]+)\) \* [\d.]+ \* "
                        r"sun_edge_scatter_w;", text)
                    check_all(
                        source, ("sun_edge_scatter_amp",),
                        rf"{vec}\([\d.]+, [\d.]+, "
                        r"[\d.]+\) \* ([\d.]+) \* "
                        r"sun_edge_scatter_w;", text)
                    # v29 cloud inner gradient /
                    # nearshore patch / sand warp
                    # (defaults above name pre-v29
                    # drift by value)
                    check_all(
                        source, ("cloud_lt_sharp_pow",),
                        r"cloud_lt_sharp = pow\(lt, "
                        r"([\d.]+)\);", text)
                    check_all(
                        source,
                        ("cloud_mottle_freq",
                         "cloud_mottle_freq_y",
                         "cloud_mottle_freq"),
                        rf"cloud_mottle = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), p\.y \* ([\d.]+), "
                        r"p\.z \* ([\d.]+)\)", text)
                    mm = re.search(
                        r"cloud_inner_w = clamp\(dens \* "
                        r"([\d.]+), 0\.0, 1\.0\) \* "
                        r"\(([\d.]+) \+ ([\d.]+) \* "
                        r"cloud_top_w\);", text)
                    check(source,
                          "cloud_inner_dens_scale",
                          look["cloud_inner_dens_scale"],
                          float(mm.group(1)) if mm
                          else None, tol=1e-6)
                    check(source, "cloud_inner_base_w",
                          look["cloud_inner_base_w"],
                          float(mm.group(2)) if mm
                          else None, tol=1e-6)
                    check(source,
                          "cloud_inner_base_complement",
                          1.0 - look["cloud_inner_base_w"],
                          float(mm.group(3)) if mm
                          else None, tol=1e-6)
                    check_all(
                        source,
                        ("cloud_mottle_center",
                         "cloud_mottle_amp"),
                        r"lit = lit \* \(1\.0 \+ "
                        r"\(cloud_mottle - ([\d.]+)\) "
                        r"\* ([\d.]+) \* "
                        r"cloud_inner_w\);", text)
                    mm = re.search(
                        r"lit = lit \* \(1\.0 \+ "
                        r"([\d.]+) \* \(cloud_vert_w - ([\d.]+)\) "
                        r"\* cloud_inner_w \* "
                        r"\(([\d.]+) \+ ([\d.]+) \* "
                        r"cloud_lt_sharp\)\);", text)
                    check(source, "cloud_hf_grad_amp",
                          look["cloud_hf_grad_amp"],
                          float(mm.group(1)) if mm
                          else None, tol=1e-6)
                    check(source,
                          "cloud_hf_grad_center",
                          look["cloud_hf_grad_center"],
                          float(mm.group(2)) if mm
                          else None, tol=1e-6)
                    check(source,
                          "cloud_hf_grad_lt_floor",
                          look["cloud_hf_grad_lt_floor"],
                          float(mm.group(3)) if mm
                          else None, tol=1e-6)
                    check(source,
                          "cloud_hf_grad_lt_complement",
                          1.0
                          - look["cloud_hf_grad_lt_floor"],
                          float(mm.group(4)) if mm
                          else None, tol=1e-6)
                    check_all(
                        source,
                        ("sea_near_patch_freq_x",
                         "sea_near_patch_freq_z"),
                        rf"near_patch = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 59\.0, p\.z \* "
                        r"([\d.]+)\)", text)
                    check_all(
                        source,
                        ("sea_near_patch_tap_m",
                         "sea_near_patch_freq_x",
                         "sea_near_patch_freq_z"),
                        rf"near_patch_x = fbm\({vec}\("
                        r"\(p\.x \+ ([\d.]+)\) \* "
                        r"([\d.]+), 59\.0, p\.z \* "
                        r"([\d.]+)\)", text)
                    check_all(
                        source,
                        ("sea_near_patch_freq_x",
                         "sea_near_patch_tap_m",
                         "sea_near_patch_freq_z"),
                        rf"near_patch_z = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 59\.0, \(p\.z "
                        r"\+ ([\d.]+)\) \* ([\d.]+)\)",
                        text)
                    check_all(
                        source,
                        ("sea_near_patch_normal_amp",
                         "sea_near_patch_normal_amp"),
                        rf"n = normalize\(n \+ {vec}\("
                        r"\(near_patch - near_patch_x\) "
                        r"\* ([\d.]+), 0\.0, "
                        r"\(near_patch - near_patch_z\) "
                        r"\* ([\d.]+)\) \* "
                        r"sea_near_w\);", text)
                    check_all(
                        source,
                        ("sea_near_patch_desat_amp",),
                        r"refl_desat = refl_desat \+ "
                        r"([\d.]+) \* sea_near_w \* "
                        r"near_patch;", text)
                    check_all(
                        source,
                        ("sea_near_patch_face_lo",
                         "sea_near_patch_face_hi"),
                        r"face_lift = face_lift \* "
                        r"mix\(1\.0, mix\(([\d.]+), "
                        r"([\d.]+), near_patch\), "
                        r"sea_near_w\);", text)
                    check_all(
                        source,
                        ("sea_near_patch_rough_lo_amp",
                         "sea_near_patch_rough_amp"),
                        r"rough = rough \* mix\(1\.0, "
                        r"mix\(1\.0 - ([\d.]+), 1\.0 "
                        r"\+ ([\d.]+), near_patch\), "
                        r"sea_near_w\);", text)
                    check_all(
                        source,
                        ("sand_dir_warp_freq",
                         "sand_dir_warp_freq"),
                        rf"sand_q = p\.xz \+ "
                        rf"(?:vec2|float2)\(fbm\({vec}\("
                        r"p\.x \* ([\d.]+), 63\.0, "
                        r"p\.z \* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("sand_dir_warp_freq",
                         "sand_dir_warp_freq",
                         "sand_dir_warp_amp_m"),
                        rf"fbm\({vec}\(p\.x \* "
                        r"([\d.]+), 67\.0, p\.z \* "
                        r"([\d.]+)\), 2(?:, U)?\) - "
                        r"0\.5\) \* ([\d.]+);", text)
                    # v30 cloud vert coordinate / sand
                    # ripple envelope (defaults above
                    # name pre-v30 drift by value)
                    check_all(
                        source,
                        ("cloud_vert_lo",
                         "cloud_base_dark_height"),
                        r"cloud_vert_w = smoothstep\("
                        r"([\d.]+), ([\d.]+), hf\);",
                        text)
                    check_all(
                        source,
                        ("sand_ripple_env_freq_x",
                         "sand_ripple_env_freq_z"),
                        rf"sand_ripple_env_n = fbm\({vec}\("
                        r"p\.x \* ([\d.]+), 71\.0, "
                        r"p\.z \* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("sand_ripple_env_lo",
                         "sand_ripple_env_hi"),
                        r"sand_ripple_env = mix\(([\d.]+), "
                        r"([\d.]+), sand_ripple_env_n\);",
                        text)
                    check_all(
                        source, ("sand_wind_env_floor",),
                        r"wind_streak \* mix\(([\d.]+), "
                        r"1\.0, sand_ripple_env_n\)",
                        text)
                    if text.count("* sand_ripple_env;") < 2:
                        drift.append(
                            f"PRESET_DRIFT:{source}:"
                            "sand_ripple_env_usage "
                            "preset=2 actual="
                            f"{text.count('* sand_ripple_env;')}")
                    # v31 specular energy norm / cloud
                    # base cool tint (defaults above
                    # name pre-v31 drift by value)
                    check_all(
                        source, ("sea_rough_floor",),
                        r"rough = max\(rough, ([\d.]+)\);",
                        text)
                    check_all(
                        source,
                        ("sea_spec_norm_ref",
                         "sea_spec_norm_exp_lo",
                         "sea_spec_norm_ref",
                         "sea_spec_norm_ref",
                         "sea_spec_norm_exp_hi",
                         "sea_spec_norm_gain"),
                        r"sea_spec_norm = pow\(rough / "
                        r"([\d.]+), ([\d.]+)\) \* pow\("
                        r"([\d.]+) / max\(rough, ([\d.]+)\), "
                        r"([\d.]+)\) \* ([\d.]+);", text)
                    check_all(
                        source,
                        ("sea_spec_wide_norm_ref",
                         "sea_spec_wide_norm_ref",
                         "sea_spec_wide_norm_exp"),
                        r"sea_spec_wide_norm = pow\("
                        r"([\d.]+) / max\(rough, ([\d.]+)\), "
                        r"([\d.]+)\);", text)
                    check_vec3(
                        source, "cloud_base_cool_tint",
                        rf"sun_tint = sun_tint \* mix\("
                        rf"{vec}\(1\.0\), {vec}\(([\d.]+), "
                        rf"([\d.]+), ([\d.]+)\),", text)
                    check_all(
                        source, ("cloud_base_cool_amp",),
                        r"([\d.]+) \* \(1\.0 - "
                        r"cloud_vert_w\)\);", text)
                    # v32 ridge warp / tower core /
                    # vertical gradient / top erosion
                    # (defaults above name pre-v32
                    # drift by value)
                    check_all(
                        source,
                        ("sea_ridge_warp_freq",
                         "sea_ridge_warp_freq"),
                        rf"ridge_warp_x = fbm\({vec}\("
                        r"p\.x \* ([\d.]+), 83\.0, "
                        r"p\.z \* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("sea_ridge_warp_freq",
                         "sea_ridge_warp_freq"),
                        rf"ridge_warp_z = fbm\({vec}\("
                        r"p\.x \* ([\d.]+), 89\.0, "
                        r"p\.z \* ([\d.]+)\)", text)
                    check_all(
                        source, ("sea_ridge_warp_amp_m",),
                        r"ridge_p = p\.xz \+ "
                        r"(?:vec2|float2)\(ridge_warp_x "
                        r"- 0\.5, ridge_warp_z - 0\.5\) "
                        r"\* ([\d.]+) \* sea_near_w;",
                        text)
                    check_all(
                        source,
                        ("sea_near_detail_freq_mult",),
                        r"detail_freq = detail_freq \* "
                        r"mix\(1\.0, ([\d.]+), "
                        r"sea_near_w\);", text)
                    check_all(
                        source,
                        ("sea_near_slope_amp_scale",),
                        r"slope_amp = slope_amp \* "
                        r"mix\(1\.0, ([\d.]+), "
                        r"sea_near_w\);", text)
                    check_all(
                        source,
                        ("cloud_tower_core_lo",
                         "cloud_tower_core_hi"),
                        r"tower_core = smoothstep\("
                        r"([\d.]+), ([\d.]+), tower\);",
                        text)
                    check_all(
                        source,
                        ("cloud_tower_lift_amp",
                         "cloud_tower_hf_lo",
                         "cloud_tower_hf_hi"),
                        r"dens = dens \+ tower_core \* "
                        r"([\d.]+) \* smoothstep\("
                        r"([\d.]+), ([\d.]+), hf\);",
                        text)
                    check_all(
                        source,
                        ("cloud_vert_grad_lo",
                         "cloud_vert_grad_hi"),
                        r"dens = dens \* mix\(([\d.]+), "
                        r"([\d.]+), hf\);", text)
                    check_all(
                        source,
                        ("cloud_top_ero_freq",
                         "cloud_top_ero_freq",
                         "cloud_top_ero_freq"),
                        rf"top_ero = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), p\.y \* "
                        r"([\d.]+), p\.z \* ([\d.]+)\)",
                        text)
                    check_all(
                        source,
                        ("cloud_top_ero_center",
                         "cloud_top_ero_amp",
                         "cloud_top_ero_hf_lo",
                         "cloud_top_ero_hf_hi",
                         "cloud_top_ero_core_keep"),
                        r"dens = dens - max\(top_ero - "
                        r"([\d.]+), 0\.0\) \* ([\d.]+) "
                        r"\* smoothstep\(([\d.]+), "
                        r"([\d.]+), hf\) \* \(1\.0 - "
                        r"([\d.]+) \* tower_core\);",
                        text)
                    # v33 hole fill/breakup + cheap
                    # shadow fill + tower gap/flank
                    # (defaults above name pre-v33
                    # drift by value)
                    check_all(
                        source,
                        ("cloud_hole_band_rise_lo",
                         "cloud_hole_band_rise_hi",
                         "cloud_hole_band_fall_lo",
                         "cloud_hole_band_fall_hi"),
                        r"hole_band = smoothstep\("
                        r"(-?[\d.]+), (-?[\d.]+), dens\) "
                        r"\* \(1\.0 - smoothstep\("
                        r"(-?[\d.]+), (-?[\d.]+), "
                        r"dens\)\);", text)
                    check_all(
                        source,
                        ("cloud_hole_freq",
                         "cloud_hole_freq",
                         "cloud_hole_freq"),
                        rf"hole_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), p\.y \* "
                        r"([\d.]+), p\.z \* ([\d.]+)\)",
                        text)
                    check_all(
                        source,
                        ("cloud_hole_amp",
                         "cloud_hole_center",
                         "cloud_hole_hf_floor",
                         "cloud_hole_hf_amp"),
                        r"dens = dens \+ hole_band \* "
                        r"([\d.]+) \* \(hole_n - "
                        r"([\d.]+)\) \* \(([\d.]+) \+ "
                        r"([\d.]+) \* hf\);", text)
                    check_all(
                        source,
                        ("cloud_cheap_hole_rise_lo",
                         "cloud_cheap_hole_rise_hi",
                         "cloud_cheap_hole_fall_lo",
                         "cloud_cheap_hole_fall_hi"),
                        r"cheap_hole = smoothstep\("
                        r"(-?[\d.]+), (-?[\d.]+), "
                        r"dens_raw\) \* \(1\.0 - "
                        r"smoothstep\((-?[\d.]+), "
                        r"(-?[\d.]+), dens_raw\)\);",
                        text)
                    check_all(
                        source,
                        ("cloud_cheap_hole_amp",
                         "cloud_cheap_hole_hf_floor",
                         "cloud_cheap_hole_hf_amp"),
                        r"dens = dens \+ cheap_hole \* "
                        r"([\d.]+) \* \(([\d.]+) \+ "
                        r"([\d.]+) \* hf\);", text)
                    check_all(
                        source,
                        ("cloud_tower_gap_amp",
                         "cloud_tower_gap_dens_lo",
                         "cloud_tower_gap_dens_hi"),
                        r"dens = dens - \(1\.0 - "
                        r"tower_core\) \* ([\d.]+) \* "
                        r"smoothstep\(0\.08, 0\.55, hf\) "
                        r"\* smoothstep\(([\d.]+), "
                        r"([\d.]+), dens\);", text)
                    check_all(
                        source,
                        ("cloud_tower_flank_freq",
                         "cloud_tower_flank_freq",
                         "cloud_tower_flank_freq"),
                        rf"flank_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), p\.y \* "
                        r"([\d.]+), p\.z \* ([\d.]+)\)",
                        text)
                    check_all(
                        source,
                        ("cloud_tower_flank_center",
                         "cloud_tower_flank_amp"),
                        r"dens = dens - tower_flank \* "
                        r"max\(flank_n - ([\d.]+), 0\.0\) "
                        r"\* ([\d.]+) \* smoothstep\("
                        r"0\.08, 0\.55, hf\);", text)
                    # v34 dens floor/cap, base noise,
                    # cheap tower band, column/thin
                    # lit (defaults above name
                    # pre-v34 drift by value)
                    check_all(
                        source,
                        ("cloud_dens_floor",
                         "cloud_dens_floor_scale"),
                        r"dens = max\(dens - ([\d.]+), "
                        r"0\.0\) \* ([\d.]+);", text)
                    check_all(
                        source,
                        ("cloud_base_n_freq",
                         "cloud_base_n_freq"),
                        rf"base_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 127\.0, p\.z "
                        r"\* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_base_flat_lo",
                         "cloud_base_flat_hi"),
                        r"base_flat = smoothstep\("
                        r"(-?[\d.]+), ([\d.]+), hf \+",
                        text)
                    check_all(
                        source,
                        ("cloud_base_n_amp",),
                        r"\(base_n - 0\.50\) \* "
                        r"([\d.]+)(?:\);| \+ \()", text)
                    check_all(
                        source,
                        ("cloud_dens_cap",
                         "cloud_dens_cap"),
                        r"return ([\d.]+) \* tanh\("
                        r"dens_out / ([\d.]+)\);", text)
                    check_all(
                        source,
                        ("cloud_cheap_tower_amp",
                         "cloud_cheap_tower_core_amp"),
                        r"dens = dens \+ cheap_hole \* "
                        r"\(\(cheap_tower - 0\.50\) \* "
                        r"([\d.]+) \+ cheap_tower_core "
                        r"\* ([\d.]+)\) \* smoothstep"
                        r"\(0\.08, 0\.55, hf\);", text)
                    check_all(
                        source,
                        ("cloud_col_freq",
                         "cloud_col_freq"),
                        rf"cloud_col = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 97\.0, p\.z "
                        r"\* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_col_amp",),
                        r"\(cloud_col - 0\.50\) \* "
                        r"([\d.]+) \* cloud_inner_w\);",
                        text)
                    check_all(
                        source,
                        ("cloud_thin_rise_lo",
                         "cloud_thin_rise_hi",
                         "cloud_thin_fall_lo",
                         "cloud_thin_fall_hi"),
                        r"thin_w = smoothstep\("
                        r"([\d.]+), ([\d.]+), dens\) "
                        r"\* \(1\.0 - smoothstep\("
                        r"([\d.]+), ([\d.]+), "
                        r"dens\)\);", text)
                    check_all(
                        source,
                        ("cloud_thin_freq",
                         "cloud_thin_freq",
                         "cloud_thin_freq"),
                        rf"thin_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), p\.y \* "
                        r"([\d.]+), p\.z \* ([\d.]+)\)",
                        text)
                    check_all(
                        source,
                        ("cloud_thin_center",
                         "cloud_thin_amp"),
                        r"\(thin_n - ([\d.]+)\) \* "
                        r"([\d.]+) \* thin_w\);", text)
                    # v35 lens fragmentation (shape/
                    # lens band/base frag/cheap lens/
                    # lens lit), nearshore teal-grey
                    # (defaults above name pre-v35
                    # drift by value)
                    check_all(
                        source,
                        ("cloud_shape_frag_freq_x",
                         "cloud_shape_frag_freq_z"),
                        rf"shape_frag_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 151\.0, p\.z "
                        r"\* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_shape_frag_center",
                         "cloud_shape_frag_amp"),
                        r"shape = shape \+ \(shape_frag_n "
                        r"- ([\d.]+)\) \* ([\d.]+);",
                        text)
                    check_all(
                        source,
                        ("cloud_lens_band_rise_lo",
                         "cloud_lens_band_rise_hi",
                         "cloud_lens_band_fall_lo",
                         "cloud_lens_band_fall_hi"),
                        r"lens_band = smoothstep\("
                        r"(-?[\d.]+), (-?[\d.]+), dens\) "
                        r"\* \(1\.0 - smoothstep\("
                        r"([\d.]+), ([\d.]+), dens\)\);",
                        text)
                    check_all(
                        source,
                        ("cloud_lens_freq_x",
                         "cloud_lens_freq_z"),
                        rf"lens_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 141\.0, p\.z "
                        r"\* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_lens_center",
                         "cloud_lens_amp",
                         "cloud_lens_hf_lo",
                         "cloud_lens_hf_hi"),
                        r"dens = dens \+ lens_band \* "
                        r"\(lens_n - ([\d.]+)\) \* "
                        r"([\d.]+) \* \(1\.0 - "
                        r"smoothstep\(([\d.]+), "
                        r"([\d.]+), hf\)\);", text)
                    check_all(
                        source,
                        ("cloud_base_frag_freq_x",
                         "cloud_base_frag_freq_z"),
                        rf"base_frag_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 139\.0, p\.z "
                        r"\* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_base_frag_center",
                         "cloud_base_frag_amp"),
                        r"\(base_frag_n - ([\d.]+)\) "
                        r"\* ([\d.]+)(?:\);|\) \* base_mod)",
                        text)
                    # v45 base heightfield spatial
                    # modulation (defaults above name
                    # pre-v45 drift by value)
                    check_all(
                        source,
                        ("cloud_base_mod_freq_x",
                         "cloud_base_mod_freq_z"),
                        rf"base_mod_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 173\.0, p\.z "
                        r"\* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_base_mod_lo",
                         "cloud_base_mod_span"),
                        r"base_mod = ([\d.]+) \+ "
                        r"([\d.]+) \* base_mod_n;", text)
                    check_all(
                        source,
                        ("cloud_base_mod_center",
                         "cloud_base_mod_amp"),
                        r"\(base_mod_n - ([\d.]+)\) "
                        r"\* ([\d.]+)\);", text)
                    check_all(
                        source,
                        ("cloud_cheap_lens_freq_x",
                         "cloud_cheap_lens_freq_z"),
                        rf"cheap_lens_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), 143\.0, p\.z "
                        r"\* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_cheap_lens_center",
                         "cloud_cheap_lens_amp"),
                        r"dens = dens \+ cheap_hole \* "
                        r"\(cheap_lens_n - ([\d.]+)\) "
                        r"\* ([\d.]+) \* smoothstep\("
                        r"0\.08, 0\.55, hf\);", text)
                    check_all(
                        source,
                        ("cloud_lens_lit_rise_lo",
                         "cloud_lens_lit_rise_hi",
                         "cloud_lens_lit_fall_lo",
                         "cloud_lens_lit_fall_hi"),
                        r"lens_lit_w = smoothstep\("
                        r"([\d.]+), ([\d.]+), dens\) "
                        r"\* \(1\.0 - smoothstep\("
                        r"([\d.]+), ([\d.]+), dens\)\);",
                        text)
                    check_all(
                        source,
                        ("cloud_lens_lit_freq_x",
                         "cloud_lens_lit_freq_y"),
                        rf"lens_lit_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), p\.y \* "
                        r"([\d.]+), 137\.0\)", text)
                    check_all(
                        source,
                        ("cloud_lens_lit_center",
                         "cloud_lens_lit_amp"),
                        r"\(lens_lit_n - ([\d.]+)\) "
                        r"\* ([\d.]+) \* lens_lit_w\);",
                        text)
                    # v39 wing density contrast
                    # (defaults above name pre-v39
                    # drift by value)
                    check_all(
                        source,
                        ("cloud_wing_band_rise_lo",
                         "cloud_wing_band_rise_hi",
                         "cloud_wing_band_fall_lo",
                         "cloud_wing_band_fall_hi"),
                        r"wing_band = smoothstep\("
                        r"(-?[\d.]+), ([\d.]+), dens\) "
                        r"\* \(1\.0 - smoothstep\("
                        r"([\d.]+), ([\d.]+), dens\)\);",
                        text)
                    check_all(
                        source,
                        ("cloud_wing_freq_x",
                         "cloud_wing_freq_y",
                         "cloud_wing_freq_z"),
                        rf"wing_n = fbm\({vec}\(p\.x "
                        r"\* ([\d.]+), p\.y \* "
                        r"([\d.]+) \+ 163\.0, p\.z "
                        r"\* ([\d.]+)\)", text)
                    check_all(
                        source,
                        ("cloud_wing_lo",
                         "cloud_wing_span",
                         "cloud_wing_hf_lo",
                         "cloud_wing_hf_hi"),
                        r"dens = dens \* mix\(1\.0, "
                        r"([\d.]+) \+ ([\d.]+) \* "
                        r"wing_n, wing_band \* \(1\.0 - "
                        r"smoothstep\(([\d.]+), "
                        r"([\d.]+), hf\)\)\);", text)
                    check_lit(
                        source, "sea_sss_near_scale",
                        r"sss = sss \* mix\(1\.0, "
                        r"([\d.]+), sea_near_w\);", text)
                    check_vec3(
                        source, "sea_shallow_near_color",
                        rf"shallow = mix\(shallow, {vec}\("
                        r"([\d.]+), ([\d.]+), "
                        r"([\d.]+)\), sea_near_w \* "
                        r"[\d.]+\);", text)
                    check_lit(
                        source, "sea_shallow_near_mix",
                        r"shallow = mix\(shallow, "
                        r"\w+\([\d.]+, [\d.]+, "
                        r"[\d.]+\)"
                        r", sea_near_w \* ([\d.]+)\);",
                        text)

    if drift:
        print("\n".join(drift))
        print(f"M8_PRESET_SYNC DRIFT {len(drift)} item(s), "
              f"preset {preset['name']} wins")
        return 1
    print(f"M8_PRESET_SYNC OK zero drift "
          f"(preset {preset['name']}: base {preset['cloud_base_m']:.0f}m "
          f"top {preset['cloud_top_m']:.0f}m cov {preset['coverage']} "
          f"sun {preset['sun_elevation_deg']}deg/"
          f"{preset['sun_azimuth_deg']}deg "
          f"steps {preset['march_steps']}/{preset['light_steps']}; "
          f"tri_gen_v2 + beach_frag + Shader.metal + main.swift"
          + (f" + preset_v{look_ver} look (tri_gen_v2 + Shader.metal)"
             if look_ver >= 3 else
             " + preset_v2 look" if look_ver == 2 else "") + ")")
    return 0


if __name__ == "__main__":
    sys.exit(main())
