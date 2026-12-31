// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <hivedb/write_plugin.h>
#include <dlfcn.h>
int main(int argc, char **) {
  static_assert(HIVEDB_INSTALLED_MODULE[0] == '/', "Expected an absolute installed module path");
  if (argc != 1) return 1;
  void *module = dlopen(HIVEDB_INSTALLED_MODULE, RTLD_LOCAL | RTLD_NOW);
  if (!module) return 2;
  const auto query = reinterpret_cast<hivedb_plugin_entry_v1>(
      dlsym(module, "hivedb_plugin_query_v1"));
  const auto *p = query ? query() : nullptr;
  const bool valid = p && p->size == sizeof(*p) && p->abi == HIVEDB_PLUGIN_ABI_V1 &&
                     p->core == HIVEDB_PLUGIN_CORE_V010 && p->capability[0] && p->provider[0] &&
                     p->create && p->invoke && p->destroy;
  return dlclose(module) == 0 && valid ? 0 : 3;
}
