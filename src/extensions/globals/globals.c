#include "globals.h"
#include "../common.h"
#include "lauxlib.h"
#include "lua.h"
#include <stdlib.h>
#include <string.h>

static const luaL_Reg globals_extension[] = {{NULL, NULL}};

walrus_status open_globals(lua_State *L) {
  lua_pushglobaltable(L);
  luaL_setfuncs(L, globals_extension, 0);
  lua_pop(L, 1);
  return OK;
}
