#include "weftforge/core/time.h"

#include <cmath>

namespace wf {
namespace {

// Civil-from-days algorithm (Howard Hinnant, public domain algorithm):
// converts a count of days since 1970-01-01 into a Gregorian date.
void civil_from_days(std::int64_t days_since_epoch, int& year, int& month, int& day) {
  std::int64_t z = days_since_epoch + 719468;
  const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const std::uint32_t doe = static_cast<std::uint32_t>(z - era * 146097);
  const std::uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const std::int64_t y = static_cast<std::int64_t>(yoe) + era * 400;
  const std::uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const std::uint32_t mp = (5 * doy + 2) / 153;
  day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
  month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
  year = static_cast<int>(y + (month <= 2 ? 1 : 0));
}

// Days from 1970-01-01 to start_year-01-01 (start_year >= 1970 assumed for
// engine worlds; negative offsets still compute correctly).
std::int64_t days_to_year_start(int start_year) {
  // days_from_civil inverse: days since 1970-01-01 for (start_year, 1, 1).
  std::int64_t y = start_year;
  y -= 1;  // January counts as month 13 of the previous year in the algorithm
  const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
  const std::uint32_t yoe = static_cast<std::uint32_t>(y - era * 400);
  const std::uint32_t doy = (153 * 10 + 2) / 5;  // month 13 (Jan), day 1 -> doy 306
  const std::uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

}  // namespace

WorldDateTime game_seconds_to_datetime(double game_seconds, int start_year) {
  const double total_days = game_seconds / 86400.0;
  const std::int64_t whole_days = static_cast<std::int64_t>(std::floor(total_days));
  double day_fraction = game_seconds - static_cast<double>(whole_days) * 86400.0;

  WorldDateTime out;
  civil_from_days(days_to_year_start(start_year) + whole_days, out.year, out.month, out.day);

  out.hour = static_cast<int>(day_fraction / 3600.0);
  day_fraction -= static_cast<double>(out.hour) * 3600.0;
  out.minute = static_cast<int>(day_fraction / 60.0);
  day_fraction -= static_cast<double>(out.minute) * 60.0;
  out.second = day_fraction;
  return out;
}

void TimeSystem::tick() {
  const double now = real_.now_seconds();
  if (first_tick_) {
    last_tick_real_ = now;
    first_tick_ = false;
    last_real_dt_ = 0.0;
    return;
  }
  last_real_dt_ = now - last_tick_real_;
  last_tick_real_ = now;
  game_.advance(last_real_dt_);
  simulation_.advance(last_real_dt_);
}

}  // namespace wf
