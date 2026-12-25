// Ecosystem evidence tool (2026-12-25): runs the reference
// grass -> deer -> wolf scenario for 365 game days and writes
// a CSV time series plus a stdout summary. Game-model tuning
// evidence only, not ecological data. Usage:
//   ecosystem_sim_demo [out_csv] [drought_factor]
#include <cstdio>
#include <cstdlib>
#include <string>

#include "weftforge/world/ecosystem.h"

using namespace wf::eco;

int main(int argc, char** argv) {
  std::string out_path =
      argc > 1 ? argv[1]
               : "docs/reports/ecosystem-20261225/population_365d.csv";
  double drought = argc > 2 ? std::atof(argv[2]) : 1.0;
  Ecosystem eco = make_grass_deer_wolf_ecosystem();
  eco.drought_factor = drought;
  std::FILE* f = std::fopen(out_path.c_str(), "w");
  if (!f) {
    std::fprintf(stderr, "cannot open %s\n", out_path.c_str());
    return 1;
  }
  std::fprintf(f,
               "day,day_of_year,season,temp_c,precip_mm,soil_frac,"
               "grass_biomass_kg,grass_fruit,deer,wolf,deer_satiety,"
               "wolf_satiety\n");
  auto season_name = [](Season s) {
    switch (s) {
      case Season::Spring: return "spring";
      case Season::Summer: return "summer";
      case Season::Autumn: return "autumn";
      case Season::Winter: return "winter";
    }
    return "?";
  };
  double min_deer = 1e18, max_deer = 0, min_wolf = 1e18, max_wolf = 0;
  double min_b = 1e18, max_b = 0, fruit_sum = 0;
  for (int d = 0; d < 365; ++d) {
    EnvDay env = climate_env_for_day(eco.day, eco.drought_factor);
    eco.step_day(env);
    double b = eco.communities[0].biomass_kg;
    double deer = eco.populations[0].count;
    double wolf = eco.populations[1].count;
    fruit_sum += eco.communities[0].fruit_pool;
    if (d >= 30) {
      min_b = std::min(min_b, b);
      min_deer = std::min(min_deer, deer);
      min_wolf = std::min(min_wolf, wolf);
    }
    max_b = std::max(max_b, b);
    max_deer = std::max(max_deer, deer);
    max_wolf = std::max(max_wolf, wolf);
    std::fprintf(f, "%d,%llu,%s,%.2f,%.2f,%.3f,%.1f,%.1f,%.2f,%.2f,"
                    "%.3f,%.3f\n",
                 d, static_cast<unsigned long long>((eco.day - 1) % 365),
                 season_name(env.season), env.temperature_c,
                 env.precip_mm, eco.soil.fraction(), b,
                 eco.communities[0].fruit_pool, deer, wolf,
                 eco.populations[0].satiety,
                 eco.populations[1].satiety);
  }
  std::fclose(f);
  std::printf(
      "drought=%.2f grass_biomass min(>=30d)=%.0f max=%.0f end=%.0f "
      "deer min=%.1f max=%.1f end=%.1f wolf min=%.1f max=%.1f end=%.1f "
      "fruit_day_sum=%.0f deer_births=%.0f deer_deaths=%.0f "
      "predation=%.0f hash=%016llx csv=%s\n",
      drought, min_b, max_b, eco.communities[0].biomass_kg, min_deer,
      max_deer, eco.populations[0].count, min_wolf, max_wolf,
      eco.populations[1].count, fruit_sum,
      eco.populations[0].total_births,
      eco.populations[0].total_deaths,
      eco.populations[0].total_predation_deaths,
      static_cast<unsigned long long>(eco.hash_state()),
      out_path.c_str());
  return 0;
}
