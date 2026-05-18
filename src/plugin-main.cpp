#include "plugin-dock.hpp"
#include "crypto-lunaticos/plugin-config.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("crypto-lunaticos-obs", "en-US")

namespace {

crypto_lunaticos::PluginDock* g_dock = nullptr;

} // namespace

bool obs_module_load(void) {
  blog(LOG_INFO, "[crypto-lunaticos-obs] loading native plugin foundation");

  g_dock = new crypto_lunaticos::PluginDock();
  obs_frontend_add_dock_by_id(
    crypto_lunaticos::kDockId,
    "Crypto Lunaticos",
    g_dock
  );

  return true;
}

void obs_module_unload(void) {
  blog(LOG_INFO, "[crypto-lunaticos-obs] unloading native plugin foundation");
  g_dock = nullptr;
}

const char* obs_module_description(void) {
  return "Crypto Lunaticos native OBS dock foundation for the companion app bridge.";
}
