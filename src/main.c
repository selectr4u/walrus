#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "debug.h"
#include "extensions.h"

/* walrus version definition */
#define WALRUS_VERSION "0.0"

int main(int argc, char *argv[]) {
  // we only take 1 lua file to execute
  // argument is the file
  if (argc < 2) {
    perror("file path not provided");
    return EXIT_FAILURE;
  }

  char *file_name = argv[1];

  FILE *file = fopen(file_name, "r");
  if (file == NULL) {
    perror("Error opening file");
    return EXIT_FAILURE;
  }

  fclose(file);

  // then we well.. load it into the lua vm
  lua_State *L = luaL_newstate();

  // open base libs
  luaL_openlibs(L);

  // open extensions
  /* note: for ext.open_extension(L) to work.. usually expects all libs to be
   * open and can really only be called once */
  for (int i = 0; i < extensions_ref_arr_size; i++) {
    extension_reference ext = extensions[i];

    walrus_status status = ext.open_extension(L);
    if (status != OK) {
      fprintf(stderr, "encountered error opening extension %s\n",
              ext.extension_name);
      exit(EXIT_FAILURE);
    }
  }

  // get our global table for our args
  lua_pushglobaltable(L);

  // push an arg table
  lua_newtable(L);

  for (int i = 0; i < argc - 1; i++) {
    lua_pushstring(L, argv[i + 1]);
    lua_rawseti(L, -2, i + 1);
  }

  lua_setfield(L, -2, "arg");

  // and push the version
  lua_pushstring(L, WALRUS_VERSION);
  lua_setfield(L, -2, "_WALRUS_VERSION");

  // pop our arg table as we are done
  lua_pop(L, 1);

  // and obviously we pcall the file(protected call)
  int status = luaL_loadfile(L, file_name);

  if (status != LUA_OK) {
    fprintf(stderr, "error: could not load file %s", file_name);
    return EXIT_FAILURE;
  }

  status = lua_pcall(L, 0, 0, 0);
  if (status != LUA_OK) {
    fprintf(stderr, "error in %s\n", lua_tostring(L, -1));
    return EXIT_FAILURE;
  }

  lua_close(L);

  DEBUG_ALLOCATIONS();

  return EXIT_SUCCESS;
}
