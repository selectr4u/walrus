#include "http.h"
#include <curl/curl.h>
#include <curl/easy.h>
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SHWS_IMPLEMENTATION
#include "shws/shws.h"

#define HTTP_SERVER_HANDLER "_HTTPSERVERHANDLER"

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

/* http server */
void request_handler(struct shws_request req, void *ctx) {
  lua_State *L = ctx;
  int prior_stack_top = lua_gettop(L);

  if (req.error > 0) {
    DEBUG_PRINT("got error");
    if (errno != EBADF && errno != EINVAL) {
      luaL_error(L, "http server error in receiving request");
      return;
    }
  }

  lua_getfield(L, LUA_REGISTRYINDEX, HTTP_SERVER_HANDLER);
  if (!lua_isfunction(L, -1)) {
    luaL_error(L, "could not get http server handler");
    return;
  }

  /* pass server_fd so it can be closed (yes... i know how bad this is) */
  lua_pushinteger(L, req.server_fd);

  lua_newtable(L);

  /* push path */
  lua_pushstring(L, req.path);
  lua_setfield(L, -2, "path");

  /* push query */
  lua_pushstring(L, req.query);
  lua_setfield(L, -2, "query");

  /* push body */
  lua_pushstring(L, req.raw_body.body);
  lua_setfield(L, -2, "body");

  /* push headers */
  lua_newtable(L);
  for (int i = 0; i < req.headers.size; i++) {
    struct shws_header header = req.headers.headers[i];
    if (header.key == NULL) {
      luaL_error(L, "could not get key for header");
      return;
    }
    lua_pushstring(L, header.value);
    lua_setfield(L, -2, header.key);
  }
  lua_setfield(L, -2, "headers");

  /* call request handler */
  lua_call(L, 2, 1);

  /* results are passed back to http request
   * fortunately we can just send them *as* we read it (ie the tables)
   */
  char buffer[1024]; /* limitation is a header can only be 1024 bytes (i really
                        don't expect anyone to exceed this limit -> your headers
                        are nonsense if they do...) */
  int buffer_len;

  /* we grab status code & message */
  lua_getfield(L, -1, "status_message");
  const char *status_message = luaL_optstring(L, -1, "OK");
  lua_pop(L, 1);

  lua_getfield(L, -1, "status_code");
  int status_code = luaL_optnumber(L, -1, 200);
  lua_pop(L, 1);

  buffer_len = snprintf(buffer, sizeof(buffer), "HTTP/1.1 %d %s\r\n",
                        status_code, status_message);

  send(req.client_fd, buffer, buffer_len,
       0); /* we work under the assumption itll send all.. */

  /* we grab our headers (but.. dont end header sequence yet) */

  lua_getfield(L, -1, "headers");
  if (!lua_isnil(L, -1)) {
    lua_pushnil(L);
    while (lua_next(L, -2) != 0) {
      const char *key = luaL_checkstring(L, -2);
      const char *value = luaL_checkstring(L, -1);

      buffer_len = snprintf(buffer, sizeof(buffer), "%s: %s\r\n", key, value);

      send(req.client_fd, buffer, buffer_len, 0);

      lua_pop(L, 1);
    }
  }
  lua_pop(L, 1);

  buffer_len =
      snprintf(buffer, sizeof(buffer), "%s: %s\r\n", "Connection", "close");
  send(req.client_fd, buffer, buffer_len, 0);

  /* and the body (+ pass content length header) */
  lua_getfield(L, -1, "body");
  if (!lua_isnil(L, -1)) {
    size_t body_len;
    const char *body = luaL_checklstring(L, -1, &body_len);
    buffer_len = snprintf(buffer, sizeof(buffer), "%s: %lu\r\n",
                          "Content-Length", body_len);

    send(req.client_fd, buffer, buffer_len, 0);

    send(req.client_fd, "\r\n", 2,
         0); /* send \r\n sequence then we send body */
    send(req.client_fd, body, body_len, 0);
  } else {
    send(req.client_fd, "\r\n", 2, 0); /* signify end */
  }
  lua_pop(L, 1);

  lua_settop(L, prior_stack_top);
}

int http_listen(lua_State *L) {
  const char *hostname = luaL_checkstring(L, 1);
  int port = luaL_checkinteger(L, 2);

  luaL_checktype(L, 3, LUA_TFUNCTION);

  /*  push our func */
  lua_pushvalue(L, 3);
  lua_setfield(L, LUA_REGISTRYINDEX, HTTP_SERVER_HANDLER);

  struct shws_config *cfg =
      shws_new_config(port, hostname, request_handler, 16, TRUE);

  cfg->ctx = L; /* making sure we set the context */

  /* this blocks main thread */
  shws_setup_and_run(cfg);

  return 0;
}

/* quite an ugly way.. to close a server but it works for me! */
int http_close_server(lua_State *L) {
  int fd = luaL_checkinteger(L, 1);
  close(fd);
  return 0;
}

static const luaL_Reg http_extensions[] = {{"request", http_request},
                                           {"listen", http_listen},
                                           {"close", http_close_server},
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
