#pragma once
#include <stdint.h>

struct PlotDefinition { const char* farmId; const char* id; const char* name; };
namespace plots {
// Match Flutter's current dropdown and initial farm-a. Treat IDs as opaque.
// Override in config_local.h with {farm_id, plot_id, display_name} entries.
#ifndef MIKIKO_PLOT_CATALOG
#define MIKIKO_DEMO_PLOT_CATALOG 1
#define MIKIKO_PLOT_CATALOG \
  {"farm-a", "Zona A", "Zona A"}, \
  {"farm-a", "Zona B", "Zona B"}, \
  {"farm-a", "Zona C", "Zona C"}, \
  {"farm-a", "Zona D", "Zona D"}, {"farm-a", "Zona E", "Zona E"}, \
  {"farm-a", "Zona F", "Zona F"}, {"farm-a", "Zona G", "Zona G"}, \
  {"farm-a", "Zona H", "Zona H"}, {"farm-a", "Zona I", "Zona I"}, \
  {"farm-a", "Zona J", "Zona J"}, {"farm-a", "Zona K", "Zona K"}, \
  {"farm-a", "Zona L", "Zona L"}, {"farm-a", "Zona M", "Zona M"}, \
  {"farm-a", "Zona N", "Zona N"}, {"farm-a", "Zona O", "Zona O"}, \
  {"farm-a", "Zona P", "Zona P"}, {"farm-a", "Zona Q", "Zona Q"}, \
  {"farm-a", "Zona R", "Zona R"}, {"farm-a", "Zona S", "Zona S"}, \
  {"farm-a", "Zona T", "Zona T"}, {"farm-a", "Zona U", "Zona U"}, \
  {"farm-a", "Zona V", "Zona V"}, {"farm-a", "Zona W", "Zona W"}, \
  {"farm-a", "Zona X", "Zona X"}, {"farm-a", "Zona Y", "Zona Y"}, \
  {"farm-a", "Zona Z", "Zona Z"}
#endif
#ifndef MIKIKO_PLOT_CATALOG_LABEL
#define MIKIKO_PLOT_CATALOG_LABEL "Katalog demo / farm-a"
#endif
// Leading sentinel keeps an explicitly empty macro valid C++ (zero plots).
constexpr PlotDefinition kStorage[] = {{nullptr, nullptr, nullptr}, MIKIKO_PLOT_CATALOG};
constexpr const PlotDefinition* kItems = kStorage + 1;
constexpr uint8_t kCount = sizeof(kStorage) / sizeof(kStorage[0]) - 1;
#ifdef MIKIKO_DEMO_PLOT_CATALOG
constexpr uint8_t kDefaultCount = 3;
#else
constexpr uint8_t kDefaultCount = kCount;
#endif
constexpr const char* kLabel = MIKIKO_PLOT_CATALOG_LABEL;
static_assert(sizeof(kStorage) / sizeof(kStorage[0]) <= 33, "At most 32 demplots supported");
}
