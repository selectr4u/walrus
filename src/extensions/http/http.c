#include "http.h"
#include <curl/curl.h>
#include <curl/easy.h>
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <stdlib.h>
#include <string.h>

/* http request write callback */
struct response_buffer {
  char *data;
  size_t size;
};

static size_t write_callback(char *contents, size_t size, size_t nmemb,
                             void *ctxptr) {
  size_t actual_size = size * nmemb;
  struct response_buffer *buf = ctxptr;

  char *ptr = realloc(buf->data, buf->size + actual_size +
                                     1); /* + 1 for null terminator */
  if (!ptr) {
    return 0;
  }

  buf->data = ptr;
  memcpy(&(buf->data[buf->size]), contents, actual_size);
  buf->size += actual_size;
  buf->data[buf->size] = '\0';

  return actual_size;
}

static const char *next_line(const char *cur, const char *end,
                             size_t *out_len) {
  if (cur >= end) {
    return NULL;
  }
  const char *nl = memchr(cur, '\n', (size_t)(end - cur));
  if (nl) {
    *out_len = (size_t)(nl - cur);
    return nl + 1;
  }
  *out_len = (size_t)(end - cur);
  return end;
}

static int push_headers_table_from_curl(lua_State *L, CURL *curl) {
  lua_newtable(L);
  int tbl_idx = lua_gettop(L); /* we would easily lose track */

  struct curl_header *h = NULL;
  while ((h = curl_easy_nextheader(curl, CURLH_HEADER, -1, h)) != NULL) {
    lua_pushstring(L, h->name);
    lua_pushstring(L, h->value);
    lua_settable(L, tbl_idx);
  }

  return 1;
}
/* -- lua functions -- */

int http_request(lua_State *L) {
  /* setup curl */
  CURL *curl = curl_easy_init();
  if (!curl) {
    luaL_error(L, "failed to make request (curl handle returned null)");
    return 0;
  }

  const char *method = luaL_checkstring(L, 1);
  const char *url = luaL_checkstring(L, 2);
  struct curl_slist *headers = NULL; /* headers [linked list] */
  const char *data;
  size_t content_length = 0;

  /* if we have a table */
  if (lua_istable(L, 3)) {
    /* get body */
    lua_getfield(L, 3, "body");
    if (!lua_isnil(L, -1)) {
      data = luaL_tolstring(L, -1, &content_length);
    }
    lua_pop(L, 1);

    /* get our headers (presented as an array of strings) */
    lua_getfield(L, 3, "headers");
    if (!lua_isnil(L, -1)) {
      luaL_checktype(L, -1, LUA_TTABLE);
      lua_pushnil(L);
      while (lua_next(L, -2) != 0) {
        const char *key = luaL_checkstring(L, -2);
        const char *value = luaL_checkstring(L, -1);
        char header[512]; /* i dont anticipate anymore than 512 bytes */

        sprintf(header, "%s: %s", key, value);

        headers = curl_slist_append(headers, header);

        lua_pop(L, 1);
      }
    }

    lua_pop(L, 1);
  }

  struct response_buffer buf = {.data = NULL, .size = 0};

  /* append custom user-agent */
  headers = curl_slist_append(headers, "User-Agent: walrus/0.1");

  /* append the header of content-length */
  char header[64];
  sprintf(header, "Content-Length: %lu", content_length);
  headers = curl_slist_append(headers, header);

  /* set all the options */
  curl_easy_setopt(curl, CURLOPT_URL, url);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&buf);
  curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method);

  if (content_length > 0) {
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, (long)content_length);
  }

  if (!headers) {
    curl_easy_cleanup(curl);
    luaL_error(L, "failed to make request (unable to append headers)");
    return 0;
  }

  /* and also set the header option */
  curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

  CURLcode curl_rcode = curl_easy_perform(curl);

  if (curl_rcode != 0) {
    luaL_error(L, "failed to make request (%s)",
               curl_easy_strerror(curl_rcode));
    return 0;
  }

  lua_newtable(L);

  long status = 0;
  curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

  lua_pushinteger(L, status);
  lua_setfield(L, -2, "status");

  lua_pushlstring(L, buf.data, buf.size);
  lua_setfield(L, -2, "body");

  push_headers_table_from_curl(L, curl);
  lua_setfield(L, -2, "headers");

  free(buf.data);
  curl_easy_cleanup(curl);

  return 1;
}

static const luaL_Reg http_extensions[] = {{"request", http_request},
                                           {NULL, NULL}};

static int luaopen_http(lua_State *L) {
  /* here we do newlib instead of load a present table */
  luaL_newlib(L, http_extensions);
  return 1;
}

/* -- to open the extension into the lua state provided -- */
walrus_status open_http_extension(lua_State *L) {
  curl_global_init(CURL_GLOBAL_ALL);
  luaL_requiref(L, "http", luaopen_http, 1);
  lua_pop(L, 1);
  return OK;
}
