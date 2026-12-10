#include "sockets.h"
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <stdlib.h>

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "../debug.h"

typedef struct {
  int fd;
  int passive;
  int port;
  int socket_type;
  int closed;
  const char *host;
} socket_fd_handle;

#define SOCKET_FD_MT_NAME "_WALRUS_SOCKET_FD"

/* generalisation */
int create_socket(const char *host, const char *port, int socket_type,
                  int passive, lua_State *L) {
  struct addrinfo hints, *res, *rp;
  int sfd, status;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET; /* only ipv4 */
  hints.ai_socktype = socket_type;
  if (passive) {
    hints.ai_flags = AI_PASSIVE;
  }

  status = getaddrinfo(host, port, &hints, &res);
  if (status != 0) {
    luaL_error(L, "failed to get address info for socket: %s",
               gai_strerror(status));
    return -1; /* not that we would get to this point when we error (i believe)
                */
  }

  sfd = -1;
  /* for loop allows us to traverse the linked list ie for when host is NULL  */
  for (rp = res; rp != NULL; rp = rp->ai_next) {
    sfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sfd == -1) {
      continue;
    }

    if (passive) {
      if (bind(sfd, rp->ai_addr, rp->ai_addrlen) == 0) {
        break;
      }
    } else {
      if (connect(sfd, rp->ai_addr, rp->ai_addrlen) == 0) {
        break;
      }
    }

    close(sfd);
    sfd = -1;
  }

  freeaddrinfo(res);
  return sfd;
}

/* -- lua functions -- */

int socket_open(lua_State *L) {
  /* take a configuration determining host, port, and socket type, and if its a
   * listening one or not */
  const char *stype_config = luaL_checkstring(L, 1);

  const char *host;
  char port[6];
  int passive;

  int socket_type;
  if (strcmp("tcp", stype_config) == 0) {
    socket_type = SOCK_STREAM;
  } else if (strcmp("udp", stype_config) == 0) {
    socket_type = SOCK_DGRAM;
  } else {
    luaL_error(L, "expected \"udp\" or \"tcp\"");
    return 0;
  }

  if (lua_type(L, 2) == LUA_TTABLE) {
    /* process table config */
    lua_getfield(L, 2, "hostname");
    host = luaL_optstring(L, -1, "127.0.0.1");
    lua_pop(L, 1);

    lua_getfield(L, 2, "port");
    int port_num = luaL_optnumber(L, -1, 8080);
    printf("PORT NUM: %d\n", port_num);
    lua_pop(L, 1);

    snprintf(port, sizeof(port), "%d", port_num);

    lua_getfield(L, 2, "passive");
    int passive = !lua_toboolean(L, -1);
    lua_pop(L, 1);

  } else {
    passive = 1; /* we'll assume passive */
    host = NULL;
    snprintf(port, sizeof(port), "%s", "8080");
  }

  int fd = create_socket(host, port, socket_type, passive, L);
  if (fd == -1) {
    luaL_error(L, "could not create socket");
    return 0;
  }

  socket_fd_handle *handle = lua_newuserdata(L, sizeof(socket_fd_handle));
  luaL_setmetatable(L, SOCKET_FD_MT_NAME);

  handle->socket_type = socket_type;
  handle->closed = FALSE;
  handle->fd = fd;
  handle->passive = passive;
  if (host == NULL) {
    handle->host = "127.0.0.1";
  } else {
    handle->host = host;
  }
  handle->port =
      atoi(port); /* guaranteed to not be a string so easily convertable */

  return 1;
}

/* for the fd */
int socket_fd_object_recv(lua_State *L) {
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);

  if (handle->socket_type != SOCK_STREAM) {
    luaL_error(L, "failed to recieve data (use recvfrom for udp sockets)");
    return 0;
  }

  int bytes_to_receive = luaL_checkinteger(L, 2);
  int flags = luaL_optnumber(L, 3, 0);

  char buffer[bytes_to_receive];

  ssize_t bytes_received = recv(handle->fd, buffer, bytes_to_receive, flags);

  if (bytes_received < 0) {
    luaL_error(L, "failed to recieve data");
    return 0;
  }

  lua_pushlstring(L, buffer, bytes_received);
  lua_pushinteger(L, bytes_received);

  return 1;
}

int socket_fd_object_send(lua_State *L) {
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);

  if (handle->socket_type != SOCK_STREAM) {
    luaL_error(L, "failed to send data (use sendto for udp sockets)");
    return 0;
  }

  if (handle->closed == TRUE) {
    luaL_error(L, "failed to send data (socket is closed");
  }

  size_t buf_len;
  const char *buf = luaL_checklstring(L, 2, &buf_len);
  int flags = luaL_optnumber(L, 3, 0);

  ssize_t bytes_sent = send(handle->fd, buf, buf_len, flags);
  if (bytes_sent < 0) {
    luaL_error(L, "failed to send data (socket encountered an error)");
    return 0;
  }

  lua_pushinteger(L, bytes_sent);

  return 1;
}

/* UDP variant for recv */
int socket_fd_object_recvfrom(lua_State *L) {
  /* TODO -> r/v this */
  DEBUG_WARNING("recvfrom has not been tested");
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);

  if (handle->socket_type != SOCK_DGRAM) {
    luaL_error(L, "failed to recieve data (use recv for tcp sockets)");
    return 0;
  }

  int bytes_to_receive = luaL_checkinteger(L, 2);
  int flags = luaL_optnumber(L, 3, 0);

  struct sockaddr_in client_addr;
  socklen_t client_len = sizeof(client_addr);
  char buffer[bytes_to_receive];

  ssize_t bytes_received =
      recvfrom(handle->fd, buffer, bytes_to_receive, flags,
               (struct sockaddr *)&client_addr, &client_len);

  if (bytes_received < 0) {
    luaL_error(L, "failed to recieve data");
    return 0;
  }

  /* push data and bytes received */
  lua_pushlstring(L, buffer, bytes_received);
  lua_pushinteger(L, bytes_received);

  DEBUG_WARNING("returning ip and port is currently untested");
  lua_pushstring(L, inet_ntoa(client_addr.sin_addr));
  lua_pushinteger(L, ntohs(client_addr.sin_port));

  return 4;
}

/* UDP variant for send */
int socket_fd_object_sendto(lua_State *L) {
  /* TODO -> r/v this */
  DEBUG_WARNING("sendto has not been tested");
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);

  if (handle->socket_type != SOCK_DGRAM) {
    luaL_error(L, "failed to send data (use sendto for udp sockets)");
    return 0;
  }

  if (handle->closed == TRUE) {
    luaL_error(L, "failed to send data (socket is closed");
  }

  size_t buf_len;
  const char *buf = luaL_checklstring(L, 2, &buf_len);
  /* populate client details */
  const char *ip_address = luaL_checkstring(L, 3);
  int port = lua_tointeger(L, 4);
  int flags = luaL_optnumber(L, 5, 0);

  DEBUG_WARNING("send to code and client_addr population is untested");

  struct sockaddr_in client_addr;
  socklen_t client_len = sizeof(client_addr);

  memset(&client_addr, 0, client_len);

  client_addr.sin_family = AF_INET;
  client_addr.sin_port = htons(port);

  /* ipv4 only */
  if (inet_pton(AF_INET, ip_address, &client_addr.sin_addr) <= 0) {
    luaL_error(L, "invalid ip address provided");
  }

  /* TODO -> r/v below */
  ssize_t bytes_sent = sendto(handle->fd, buf, buf_len, flags,
                              (struct sockaddr *)&client_addr, client_len);
  if (bytes_sent < 0) {
    luaL_error(L, "failed to send data (socket encountered an error)");
    return 0;
  }

  lua_pushinteger(L, bytes_sent);

  return 1;
}

int socket_fd_object_get_host(lua_State *L) {
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);
  lua_pushstring(L, handle->host);

  return 1;
}

int socket_fd_object_get_port(lua_State *L) {
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);
  lua_pushinteger(L, handle->port);

  return 1;
}

int socket_fd_object_get_type(lua_State *L) {
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);

  if (handle->socket_type == SOCK_DGRAM) {
    lua_pushstring(L, "udp");
  } else if (handle->socket_type == SOCK_STREAM) {
    lua_pushstring(L, "tcp");
  } else {
    /* should NEVER happen.. */
    lua_pushstring(L, "unknown");
  }

  return 1;
}

int socket_fd_object_close(lua_State *L) {
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);

  if (handle->closed == TRUE) {
    luaL_error(L, "socket already closed");
    return 0;
  }

  close(handle->fd);
  handle->closed = TRUE;

  return 0;
}

int socket_fd_object_gc(lua_State *L) {
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);

  if (handle->closed == FALSE) {
    close(handle->fd);
  }

  return 0;
}

/* for TCP */
int socket_listen(lua_State *L) {
  /* check for the udata passed */
  socket_fd_handle *handle = luaL_checkudata(L, 1, SOCKET_FD_MT_NAME);

  if (handle->closed == TRUE) {
    luaL_error(L, "cannot listen on socket (socket has been closed)");
    return 0;
  }

  if (handle->socket_type == SOCK_DGRAM) {
    luaL_error(L, "cannot listen on socket (for udp use recvfrom instead)");
    return 0;
  }

  if (handle->passive == FALSE) {
    luaL_error(L, "cannot listen on socket (not a passive tcp socket)");
    return 0;
  }

  luaL_checktype(L, 2, LUA_TFUNCTION);
  /* takes function, and this function is called providing ANOTHER socket file
   * descriptor */
  int backlog = luaL_optnumber(L, 3, 10);
  if (listen(handle->fd, backlog) < 0) {
    /* listening error */
    luaL_error(L, "failed to listen on socket (listen() error)");
    return 0;
  }

  while (1) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    int connection_fd =
        accept(handle->fd, (struct sockaddr *)&client_addr, &addr_len);
    if (connection_fd < 0) {
      /* indicative of a failure */
      if (errno == EBADF || errno == EINVAL) {
        /* usually means the listening socket was closed so we can exit loop
         * cleanly */
        break;
      }

      if (errno == EINTR) {
        continue;
      }

      /* concerning so we throw an error */
      luaL_error(L, "failed to listen on socket (errno %d)", errno);
      break;
    }

    /* create a new socket fd and pass that along */
    socket_fd_handle *handle = lua_newuserdata(L, sizeof(socket_fd_handle));
    luaL_setmetatable(L, SOCKET_FD_MT_NAME);

    handle->socket_type = SOCK_STREAM;
    handle->closed = FALSE;
    handle->fd = connection_fd;
    handle->passive = FALSE;
    handle->host = inet_ntoa(client_addr.sin_addr);
    handle->port = ntohs(client_addr.sin_port); /* guaranteed to not be a string
                                                   so easily convertable */

    DEBUG_WARNING("socket handler not tested");
    lua_pushvalue(L, 2);
    lua_pushvalue(L, -2);
    lua_call(L, 1, 0);
  }

  return 0;
}

static const luaL_Reg sockets_extension[] = {
    {"open", socket_open}, {"listen", socket_listen}, {NULL, NULL}};

void register_socket_fd_table(lua_State *L) {
  luaL_newmetatable(L, SOCKET_FD_MT_NAME);

  /* setting metatable.__index = metatable */
  lua_pushvalue(L, -1);
  lua_setfield(L, -2, "__index");

  static const struct luaL_Reg methods[] = {
      {"recv", socket_fd_object_recv},
      {"send", socket_fd_object_send},
      {"recvfrom", socket_fd_object_recvfrom},
      {"sendto", socket_fd_object_sendto},
      {"close", socket_fd_object_close},
      {"get_port", socket_fd_object_get_port},
      {"get_host", socket_fd_object_get_host},
      {"get_type", socket_fd_object_get_type},
      {"__gc", socket_fd_object_gc},
      {NULL, NULL}};
  luaL_setfuncs(L, methods, 0);
  lua_pop(L, 1);
}

/* this allows it to also be called by require() | note: we only use this
 * for completely new extensions, not extending already existing libs like
 * os */
static int luaopen_sockets(lua_State *L) {
  /* here we do newlib instead of load a present table */
  luaL_newlib(L, sockets_extension);
  return 1;
}

/* -- to open the extension into the lua state provided -- */
walrus_status open_sockets_extension(lua_State *L) {
  register_socket_fd_table(L);
  luaL_requiref(L, "sockets", luaopen_sockets, 1);
  lua_pop(L, 1);
  return OK;
}
