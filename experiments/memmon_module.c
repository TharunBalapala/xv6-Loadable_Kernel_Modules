#include "module_helpers.h"

static const struct module_api_v2 *services;
static uint64 previous_allocated_pages;
static int have_previous_snapshot;

int
module_init(const struct module_api_v2 *api)
{
  if (!api || api->abi_version != MODULE_API_V2 ||
      api->struct_size < sizeof(*api) ||
      (api->capabilities & (MODULE_CAP_PRINT | MODULE_CAP_SYSTEM)) !=
        (MODULE_CAP_PRINT | MODULE_CAP_SYSTEM))
    return -1;

  services = api;
  previous_allocated_pages = 0;
  have_previous_snapshot = 0;
  return services->print("memmon: initialized");
}

int
module_command(int argc, const char *const argv[])
{
  struct module_system_stats snapshot;
  uint64 allocated_pages;
  (void)argv;

  if (!services || argc != 0 || services->system_snapshot(&snapshot) < 0 ||
      snapshot.free_pages > snapshot.total_pages)
    return -1;

  allocated_pages = snapshot.total_pages - snapshot.free_pages;
  if (module_emit_number(services, "memmon total_pages=",
                         snapshot.total_pages) < 0 ||
      module_emit_number(services, "memmon allocated_pages=",
                         allocated_pages) < 0 ||
      module_emit_number(services, "memmon free_pages=",
                         snapshot.free_pages) < 0)
    return -1;

  if (!have_previous_snapshot) {
    if (services->print("memmon allocated_change=baseline") < 0)
      return -1;
    have_previous_snapshot = 1;
  } else if (allocated_pages > previous_allocated_pages) {
    if (module_emit_number(services, "memmon allocated_increase_pages=",
                           allocated_pages - previous_allocated_pages) < 0)
      return -1;
  } else if (allocated_pages < previous_allocated_pages) {
    if (module_emit_number(services, "memmon allocated_decrease_pages=",
                           previous_allocated_pages - allocated_pages) < 0)
      return -1;
  } else if (services->print("memmon allocated_change_pages=0") < 0) {
    return -1;
  }

  previous_allocated_pages = allocated_pages;
  return 0;
}

void
module_exit(void)
{
  if (services)
    services->print("memmon: exit");
  services = 0;
  previous_allocated_pages = 0;
  have_previous_snapshot = 0;
}
