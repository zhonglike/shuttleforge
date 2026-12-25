Textures: Poly Haven CC0 (forest_ground_04, bark_brown_01, rock_05,
coast_sand_01, aerial_asphalt_01, leafy_grass), 1k diffuse+normal GL.

## 2026-12-24 新增
- Poly Haven CC0: grass_medium_02, nettle_plant, rock_moss_set_01,
  tree_stump_01, dead_tree_trunk, food_apple_01 (1k glTF减面)
- Fab免费领取(个人许可): Essential Footsteps SFX(脚步采样),
  Modern Pistols SFX(手枪采样), 50 Free Game Sounds Pack(鸟/溪/风/火循环),
  SFX Essentials Free Sample, General Whoosh SFX(存档未入游戏)
- Fab Quixel免费: Forest Boulder, Lady Fern 已入引擎;
  Forest Floor 2K albedo 已入引擎作地形落叶层(forest_floor_diff.raw 1024,2026-12-25);
  Baltic Pine/English Oak/Wild Grass/Forest Terrain 已领取下载待转换
- FOREST SOUNDS(CC-BY,AI生成)/Essential Ambience 已领取下载
- 本地模型取回: cc0_kitchen_knife.glb(CC0厨刀,已换入第一视角),
  garlic/lamb_ribs/raw_meat/bread_roll/roasted_piglet(Fab免费食物,已入营地)
- Poly Haven CC0第二批: wooden_axe/handsaw/spade/lantern/brass_pot/
  bucket/crate/barrel/picnic_table/chair/bowl/plate/kettle/sweet_potato/
  avocado/kiwi/lime/pears/flower/periwinkle/weed (工具家具已入营地)
- Quaternius(CC0)下载走Google Drive被网络拦; Kenney(CC0)四包浏览器下载中
- Mint hand-gripping-pose / closed-fist / realistic-male-hand / human-hand-model
  GLB, CC0 1.0 (mint.gg, AI-generated models, downloaded 2026-12-24);
  hand_grip used as first-person hand.
- island_tree_lod.cfm derived from Poly Haven island_tree_02 (CC0), far LOD.
- Mint knives (fixed-blade-survival / folding-pocket / chef-kitchen) CC0,
  AI-generated, downloaded 2026-12-24. Butterfly knife procedural in code.
- MRTK3 OpenXR hand (Microsoft Mixed Reality Toolkit), BSD-3-Clause,
  via frametop conversion; grip/relax poses baked with tools/glb_skin.py.
  Keep BSD notice with distribution.
- Karambit Knife by Mohammad Edi Irawan (Sketchfab), CC-BY-4.0:
  "Karambit Knife" (https://sketchfab.com/3d-models/karambit-knife-554aac0e619e45f0a95b7c15cac7219c)
  by Mohammad Edi Irawan (https://sketchfab.com/ediirawan), licensed under
  CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/). Converted to .cfm,
  texture downscaled to 512.
- Tanky butterfly knife by Biser Borislawow (Sketchfab), CC-BY-4.0:
  "Tanky butterfly knife" (https://sketchfab.com/3d-models/tanky-butterfly-knife-136e92bbb0124512a25ef83776f58081)
  by Biser Borislawow (https://sketchfab.com/Biser1987), licensed under
  CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/). Split into
  blade/grip1/grip2 .cfm for hinge animation, textures downscaled to 512.
- Kenney Impact Sounds (CC0 1.0, kenney.nl/assets/impact-sounds):
  footstep_grass_000-003.ogg -> step_grass_0-3.wav (mono 48kHz 24-bit,
  peak -3dB). Replaces leaf copies (Essential Footsteps pack has no
  grass surface). Source ogg + License.txt in assets-src/audio/kenney-impact/.
- Menu key visual (assets/tex/menu_bg.raw): rendered by this engine itself
  (river bend at dusk, --cam -78 14 -12 92 -7 --tod 18.05), graded with
  tools/make_menu_bg.py. No third-party artwork.
