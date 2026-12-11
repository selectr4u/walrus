# setting up an extension

extensions are just a fancy way of saying we are adding functions to lua as a host runtime.

to make setting up extensions particularly easy, there's only a couple of setup steps required

1. create a folder detailing your extension name in src/extensions. for our example, we will use `test`
2. in that folder, create your main files `test.c` and the header `test.h`
3. in `test.h`, setup the `open_<x>_extension` method:

```c
#include "../common.h"
#include "lua.h"

walrus_status open_threads_extension(lua_State *L);
```

4. edit `extensions.h`, and add to `extensions`. the file should now look like

```c
...
/* extension header files */
#include "extensions/os/os.h"
#include "extensions/threads/threads.h"
#include "extensions/test/test.h"

typedef walrus_status (*open_extension_fn)(lua_State *L);

typedef struct {
  const char *extension_name;
  open_extension_fn open_extension;
} extension_reference;

static const extension_reference extensions[] = {
    {"os", open_os_extension}, {"threads", open_threads_extension}, {"test", open_test_extension}};
...
```

5. then you can get programming! just a quick note if you are extending a default lua lib, you should do

```c
static const luaL_Reg threads_extensions[] = {...}

walrus_status open_os_extension(lua_State *L) {
  lua_getglobal(L, LUA_OSLIBNAME);
  luaL_setfuncs(L, os_extensions, 0);
  lua_pop(L, 1);
  return OK;
}
```

or for an entirely 'new' extension

```c
static const luaL_Reg threads_extensions[] = {
    {"spawn", threads_spawn_from_file}, {NULL, NULL}};

/* allows us to use require("threads") */
static int luaopen_threads(lua_State *L) {
  register_thread_metatable(L);
  luaL_newlib(L, threads_extensions);
  return 1;
}

walrus_status open_threads_extension(lua_State *L) {
  luaL_requiref(L, "threads", luaopen_threads, 1);
  lua_pop(L, 1);
  return OK;
}
```
