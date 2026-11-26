#include "module_helpers.h"

static const struct module_api_v4 *services;
static struct module_security_stats stats;

int
module_init(const struct module_api_v4 *api)
{
  if (!api || api->abi_version != MODULE_API_V4 ||
      api->struct_size < sizeof(*api) ||
      (api->capabilities & (MODULE_CAP_PRINT | MODULE_CAP_SECURITY)) !=
        (MODULE_CAP_PRINT | MODULE_CAP_SECURITY) ||
      !api->security_snapshot)
    return -1;

  services = api;
  return services->print("secmon: initialized");
}

int
module_command(int argc, const char *const argv[])
{
  (void)argv;
  if (!services || argc != 0 || services->security_snapshot(&stats) < 0)
    return -1;

  if (module_emit_number(services, "secmon failed_loads=", stats.failed_loads) <
          0 ||
      module_emit_number(services, "secmon failed_calls=", stats.failed_calls) <
          0 ||
      module_emit_number(services, "secmon failed_unloads=",
                         stats.failed_unloads) < 0)
    return -1;
  return 0;
}

void
module_exit(void)
{
  if (services)
    services->print("secmon: exit");
  services = 0;
}
