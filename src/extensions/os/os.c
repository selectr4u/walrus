#include "os.h"
#include <errno.h>
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <stdlib.h>
#include <string.h>

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h> /* for chdir */

#include "../debug.h"

#define OS_EXIT_HANDLERS_TABLE_NAME "_OSEXITHANDLERS"

/* trigger all exit handlers */
void trigger_all_exit_handlers(lua_State *L) {
  /* no specific order (our intention at least..) they are triggered in */
  luaL_getsubtable(L, LUA_REGISTRYINDEX, OS_EXIT_HANDLERS_TABLE_NAME);

  lua_pushnil(L);
  while (lua_next(L, -2) != 0) {
    lua_pushvalue(L, -1);
    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
      lua_pop(
          L,
          1); // pop top error (we dismiss the error because.. we want to exit)
    }
    lua_pop(L, 1);
  }
  lua_pop(L, 1);
}

/* -- lua functions -- */

/* register exit handler on os.exit() */
int os_register_exit_handler(lua_State *L) {
  luaL_checktype(L, 1, LUA_TFUNCTION);

  // grab our sub-table
  luaL_getsubtable(L, LUA_REGISTRYINDEX, OS_EXIT_HANDLERS_TABLE_NAME);
  lua_pushvalue(L, 1);

  /* while it is not pertinent to get the ref, we pass it back to the caller
   * incase */
  int ref = luaL_ref(L, -2);
  lua_pop(L, 1);

  lua_pushinteger(L, ref);
  return 1;
}

int os_exit(lua_State *L) {
  int exit_code = EXIT_SUCCESS;
  int close_state = FALSE;

  if (lua_isnone(L, 1)) {
    /* do nothing */
  } else if (lua_isinteger(L, 1)) {
    exit_code = luaL_checkinteger(L, 1);
  } else if (lua_isboolean(L, 1)) {
    exit_code = !lua_toboolean(L, 1);
  } else {
    /* isn't valid */
    luaL_argerror(L, 1, "expected integer, or boolean");
    return 0;
  }

  if (lua_isnone(L, 2)) {
    /* again.. do nothing */
  } else if (lua_isboolean(L, 2)) {
    close_state = lua_toboolean(L, 2);
  } else {
    luaL_argerror(L, 2, "expected boolean");
    return 0;
  }

  trigger_all_exit_handlers(L);

  if (close_state == TRUE) {
    lua_close(L);
  }

  exit(exit_code);
  return 0;
}

int os_exists(lua_State *L) {
  const char *path = luaL_checkstring(L, 1);

  struct stat st;
  if (stat(path, &st) != 0) {
    /* not accessible */
    lua_pushboolean(L, 0);
    return 1;
  }

  lua_pushboolean(L, 1);
  return 1;
}

int os_status(lua_State *L) {
  const char *path = luaL_checkstring(L, 1);

  struct stat st;
  if (stat(path, &st) != 0) {
    /* not accessible */
    lua_pushnil(L);
    return 1;
  }

  lua_newtable(L);

  /* size */
  lua_pushinteger(L, st.st_size);
  lua_setfield(L, -2, "size");

  /* last status change */
  lua_pushinteger(L, st.st_ctimespec.tv_nsec);
  lua_setfield(L, -2, "last_status_change");

  /* last file access */
  lua_pushinteger(L, st.st_atimespec.tv_nsec);
  lua_setfield(L, -2, "last_file_access");

  /* last file modification */
  lua_pushinteger(L, st.st_mtimespec.tv_nsec);
  lua_setfield(L, -2, "last_file_modification");

  /* file type */
  switch (st.st_mode & S_IFMT) {
  case S_IFBLK:
    lua_pushstring(L, "blockdevice");
    break;
  case S_IFCHR:
    lua_pushstring(L, "characterdevice");
    break;
  case S_IFDIR:
    lua_pushstring(L, "directory");
    break;
  case S_IFIFO:
    lua_pushstring(L, "fifopipe");
    break;
  case S_IFLNK:
    lua_pushstring(L, "symlink");
    break;
  case S_IFREG:
    lua_pushstring(L, "file");
    break;
  case S_IFSOCK:
    lua_pushstring(L, "socket");
    break;
  default:
    lua_pushstring(L, "unknown");
    break;
  }

  lua_setfield(L, -2, "type");

  lua_pushinteger(L, st.st_mode);
  lua_setfield(L, -2, "permissions");

  return 1;
}

int os_sleep(lua_State *L) {
  int milliseconds = luaL_checkinteger(L, 1);
  usleep(milliseconds * 1000);
  return 0;
}

int os_removedir(lua_State *L) {
  const char *path = luaL_checkstring(L, 1);
  /* important to note this only remove an *empty* directory. it is not
   * recursive (for good reason) */
  if (rmdir(path) != 0) {
    luaL_error(L, "could not remove directory %s", path);
  }

  return 0;
}

int os_createdir(lua_State *L) {
  const char *path = luaL_checkstring(L, 1);

  int status = mkdir(path, 0755); /* 0755 -> just default to those perms */

  if (status != 0) {
    luaL_error(L, "could not create directory %s", path);
  }

  return 1;
}

int os_dircontents(lua_State *L) {
  const char *path = luaL_checkstring(L, 1);

  struct dirent *dir_entry;
  DIR *dir_fd = opendir(path);
  if (dir_fd != NULL) {
    /* new table for the contents */
    lua_newtable(L);
    int i = 0;
    while ((dir_entry = readdir(dir_fd)) != NULL) {
      /* check for . and .. since we (imo) we don't need them */
      if (strcmp(dir_entry->d_name, ".") == 0)
        continue;

      if (strcmp(dir_entry->d_name, "..") == 0)
        continue;

      lua_pushstring(L, dir_entry->d_name);
      lua_rawseti(L, -2,
                  i + 1); /* made sure to normalise to 1 based indexing */
      i++;
    }

    closedir(dir_fd);

  } else {
    luaL_error(L, "unable to get directory contents of %s", path);
    return 0;
  }

  return 1;
}

int os_chdir(lua_State *L) {
  const char *path = luaL_checkstring(L, 1);
  int status = chdir(path);
  lua_pushinteger(L, status);
  return 1;
}

int os_getcwd(lua_State *L) {
  char cwd[4096];

  if (getcwd(cwd, sizeof(cwd) - 1) == NULL) {
    luaL_error(L, "could not get current working directory with errno %d",
               errno);
    return 0;
  }

  lua_pushstring(L, cwd);
  return 1;
}

static const luaL_Reg os_extensions[] = {{"status", os_status},
                                         {"rmdir", os_removedir},
                                         {"createdir", os_createdir},
                                         {"exists", os_exists},
                                         {"sleep", os_sleep},
                                         {"listdir", os_dircontents},
                                         {"exit", os_exit},
                                         {"on_exit", os_register_exit_handler},
                                         {"chdir", os_chdir},
                                         {"getcwd", os_getcwd},
                                         {NULL, NULL}};

/* -- to open the extension into the lua state provided -- */
walrus_status open_os_extension(lua_State *L) {
  lua_getglobal(L, LUA_OSLIBNAME);

  /* originally we could (and did) do a for loop
   * but realised L_setfuncs exist so.. */
  luaL_setfuncs(L, os_extensions, 0);

  lua_pop(L, 1);
  return OK;
}
