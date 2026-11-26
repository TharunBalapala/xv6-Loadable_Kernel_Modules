#include "module_helpers.h"
#include "kernel/syscall.h"

static const struct module_api_v4 *services;
static struct module_syscall_snapshot snapshot;

static const char *
syscall_name(uint number)
{
  switch (number) {
  case 0:
    return "unknown";
  case SYS_fork:
    return "fork";
  case SYS_exit:
    return "exit";
  case SYS_wait:
    return "wait";
  case SYS_pipe:
    return "pipe";
  case SYS_read:
    return "read";
  case SYS_kill:
    return "kill";
  case SYS_exec:
    return "exec";
  case SYS_fstat:
    return "fstat";
  case SYS_chdir:
    return "chdir";
  case SYS_dup:
    return "dup";
  case SYS_getpid:
    return "getpid";
  case SYS_sbrk:
    return "sbrk";
  case SYS_pause:
    return "pause";
  case SYS_uptime:
    return "uptime";
  case SYS_open:
    return "open";
  case SYS_write:
    return "write";
  case SYS_mknod:
    return "mknod";
  case SYS_unlink:
    return "unlink";
  case SYS_link:
    return "link";
  case SYS_mkdir:
    return "mkdir";
  case SYS_close:
    return "close";
  case SYS_sync:
    return "sync";
  case SYS_modload:
    return "modload";
  case SYS_modunload:
    return "modunload";
  case SYS_modlist:
    return "modlist";
  case SYS_modcall:
    return "modcall";
  default:
    return "reserved";
  }
}

static uint64
module_saturating_add(uint64 left, uint64 right)
{
  if (left > ~(uint64)0 - right)
    return ~(uint64)0;
  return left + right;
}

int
module_init(const struct module_api_v4 *api)
{
  if (!api || api->abi_version != MODULE_API_V4 ||
      api->struct_size < sizeof(*api) ||
      (api->capabilities & (MODULE_CAP_PRINT | MODULE_CAP_SYSCALLS)) !=
        (MODULE_CAP_PRINT | MODULE_CAP_SYSCALLS) ||
      !api->syscall_snapshot)
    return -1;
  services = api;
  return services->print("syscallmon: initialized");
}

int
module_command(int argc, const char *const argv[])
{
  uint64 total_calls = 0, total_failures = 0;
  uint i;
  (void)argv;

  if (!services || argc != 0 || services->syscall_snapshot(&snapshot) < 0)
    return -1;

  for (i = 0; i < MODULE_SYSCALL_COUNT; i++) {
    total_calls =
      module_saturating_add(total_calls, snapshot.counters[i].calls);
    total_failures =
      module_saturating_add(total_failures, snapshot.counters[i].failures);
  }
  if (module_emit_number(services, "syscallmon total_calls=", total_calls) <
          0 ||
      module_emit_number(services, "syscallmon total_failures=",
                         total_failures) < 0)
    return -1;

  for (i = 0; i < MODULE_SYSCALL_COUNT; i++) {
    char line[MODULE_PRINT_MAX];
    uint used = 0;
    const char *name;

    if (snapshot.counters[i].calls == 0 && snapshot.counters[i].failures == 0)
      continue;
    name = syscall_name(i);
    line[0] = 0;
    if (module_append(line, sizeof(line), &used, "syscallmon syscall=") < 0 ||
        module_append(line, sizeof(line), &used, name) < 0 ||
        module_append(line, sizeof(line), &used, " calls=") < 0 ||
        module_append_number(line, sizeof(line), &used,
                             snapshot.counters[i].calls) < 0 ||
        module_append(line, sizeof(line), &used, " failures=") < 0 ||
        module_append_number(line, sizeof(line), &used,
                             snapshot.counters[i].failures) < 0 ||
        services->print(line) < 0)
      return -1;
  }
  return 0;
}

void
module_exit(void)
{
  if (services)
    services->print("syscallmon: exit");
  services = 0;
}
