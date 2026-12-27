// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// One engine per process. Keep data_path immutable until shutdown.
// profile_dir must be a dedicated private directory emptied at startup. Returns 1 on success.
__attribute__((visibility("default")))
int meltype_mozc_init(const char *data_path, const char *profile_dir,
                      char *version_out, size_t version_cap);

// UTF-8 LineMozcEngine protocol. Free non-null results with free(), even "".
// NULL means unavailable or failed. R\t returns "" before or during init.
__attribute__((visibility("default")))
char *meltype_mozc_request(const char *line);

__attribute__((visibility("default")))
void meltype_mozc_shutdown(void);

#ifdef __cplusplus
}
#endif
