#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h> /* for chdir */

#include "embedded.h"

#include "common.h"
#include "extensions.h"

/* walrus version definition */
#define WALRUS_VERSION                                                         \
  "0.1" /* may need to consider 'automating' this in the build step soon? */

/* just a general helper.. */
void write_and_close(const char *path, const unsigned char *bytes,
                     unsigned int bytes_size) {
  FILE *file = fopen(path, "wb");
  if (!file) {
    perror("could not open file");
    exit(EXIT_FAILURE);
  }

  fwrite(bytes, sizeof(unsigned char), bytes_size, file);

  fclose(file);
}

int cmd_init() {
  printf("creating .walrus directory...");
  int status = mkdir(".walrus", 0755);

  if (status != 0) {
    perror("could not make .walrus directory");
    return EXIT_FAILURE;
  }

  status = mkdir(".walrus/stubs", 0755);

  if (status != 0) {
    perror("could not make /stubs directory");
    return EXIT_FAILURE;
  }

  /* writes all required files */
  write_and_close(".walrus/stubs/os.lua", _wef_os, _wef_os_size);
  write_and_close(".walrus/stubs/threads.lua", _wef_threads, _wef_threads_size);
  write_and_close(".walrus/stubs/sockets.lua", _wef_sockets, _wef_sockets_size);
  write_and_close(".walrus/stubs/http.lua", _wef_http, _wef_http_size);
  write_and_close(".luarc.json", _wef_luarc, _wef_luarc_size);
  /* end of writing all required files | seriously will consider a better way */
  return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
  // we only take 1 lua file to execute
  // argument is the file
  if (argc < 2) {
    fprintf(stderr,
            "command not provided: expected \"run <file>\" or \"init\"\n");
    return EXIT_FAILURE;
  }

  char *first_arg = argv[1];
  char *file_name;

  if (strcmp(first_arg, "init") == 0) {
    return cmd_init();
  } else if (strcmp(first_arg, "run") == 0) {
    if (argc < 3) {
      fprintf(stderr, "file path not provided");
      return EXIT_FAILURE;
    }
    file_name = argv[2];
  } else {
    fprintf(stderr,
            "command not provided: expected \"run <file>\" or \"init\"\n");
    return EXIT_FAILURE;
  }
  /* otherwise assume its just a file */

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

  for (int i = 0; i < argc - 2; i++) {
    lua_pushstring(L, argv[i + 2]);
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
    fprintf(stderr, "error: %s\n", lua_tostring(L, -1));
    return EXIT_FAILURE;
  }

  lua_close(L);

  DEBUG_ALLOCATIONS();

  return EXIT_SUCCESS;
}
