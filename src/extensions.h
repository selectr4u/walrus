#pragma once
/* list of extensions and their open functions */
#include "common.h"
#include "lua.h"

/* extension header files */
#include "extensions/globals/globals.h"
#include "extensions/http/http.h"
#include "extensions/os/os.h"
#include "extensions/sockets/sockets.h"
#include "extensions/threads/threads.h"

typedef walrus_status (*open_extension_fn)(lua_State *L);

typedef struct {
  const char *extension_name;
  open_extension_fn open_extension;
} extension_reference;

static const extension_reference extensions[] = {
    {"os", open_os_extension},
    {"threads", open_threads_extension},
    {"sockets", open_sockets_extension},
    {"http", open_http_extension},
    {"global", open_globals}};
static const int extensions_ref_arr_size =
    (sizeof(extensions) / sizeof(extension_reference));
