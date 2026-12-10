#include "threads.h"
#include "../extensions.h"
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <pthread.h>
#include <stdlib.h>

#define THREAD_MT_NAME "_WALRUS_THREAD"
#define CHILD_THREAD_GLOBAL_NAME "_WALRUS_CHILD_THREAD"

typedef struct {
  pthread_t id;
  int joined;
} thread_handle;

/* to run newly spawned thread for scirpt */
void *start_and_run_thread(void *arg) {
  const char *path;
  path = arg;

  lua_State *L = luaL_newstate();

  /* make sure we push child thread indicator */
  lua_pushboolean(L, 1);
  lua_setglobal(L, CHILD_THREAD_GLOBAL_NAME);

  /* and load extensions */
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

  if (luaL_dofile(L, path) != LUA_OK) {
    /* error -> in future may decide to try pass it back or have some way of
     * accesing it */
    printf("thread extension: err spawning %s (%s)\n", path,
           lua_tostring(L, -1));
    lua_close(L);
    return NULL;
  }

  lua_close(L);

  return NULL;
}

/* -- lua functions -- */

int threads_object_gc(lua_State *L) {
  /* gc is basically same as join -> may introduce other additions in future */
  thread_handle *handle = luaL_checkudata(L, 1, THREAD_MT_NAME);

  if (handle->joined == FALSE) {
    pthread_join(handle->id, NULL);
    handle->joined = TRUE;
  }

  return 0;
}

int threads_object_join(lua_State *L) {
  thread_handle *handle = luaL_checkudata(L, 1, THREAD_MT_NAME);

  if (handle->joined == FALSE) {
    pthread_join(handle->id, NULL);
    handle->joined = TRUE;
  }

  return 0;
}

int threads_spawn_from_file(lua_State *L) {
  const char *path = luaL_checkstring(L, 1);

  if (lua_getglobal(L, CHILD_THREAD_GLOBAL_NAME) != LUA_TNIL) {
    luaL_error(
        L,
        "could not spawn thread for file %s (cannot spawn from child thread)",
        path);
    return 0;
  }

  /* load our new lua_state */

  thread_handle *handle = lua_newuserdata(L, sizeof(thread_handle));
  luaL_setmetatable(L, THREAD_MT_NAME);

  handle->joined = FALSE;

  if (pthread_create(&(handle->id), NULL, start_and_run_thread, (void *)path) !=
      0) {
    luaL_error(L,
               "could not spawn thread for file %s (failed to create thread)",
               path);
    return 0;
  }

  return 1;
}

static const luaL_Reg threads_extensions[] = {
    {"spawn", threads_spawn_from_file}, {NULL, NULL}};

void register_thread_metatable(lua_State *L) {
  luaL_newmetatable(L, THREAD_MT_NAME);

  /* setting metatable.__index = metatable */
  lua_pushvalue(L, -1);
  lua_setfield(L, -2, "__index");

  static const struct luaL_Reg methods[] = {
      {"join", threads_object_join}, {"__gc", threads_object_gc}, {NULL, NULL}};
  luaL_setfuncs(L, methods, 0);
  lua_pop(L, 1);
}

/* this allows it to also be called by require() | note: we only use this for
 * completely new extensions, not extending already existing libs like os */
static int luaopen_threads(lua_State *L) {
  /* register thread mt */
  register_thread_metatable(L);
  /* here we do newlib instead of load a present table */
  luaL_newlib(L, threads_extensions);
  return 1;
}

/* -- to open the extension into the lua state provided -- */
walrus_status open_threads_extension(lua_State *L) {
  luaL_requiref(L, "threads", luaopen_threads, 1);
  lua_pop(L, 1);
  return OK;
}
