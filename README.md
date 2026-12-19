# walrus 🦭

runtime providing extensions on top of Lua 5.5.

_note: only supports UNIX based systems_

_another note: i have not yet documented extensively, on here, the extensions, but browsing through the source code will help in the meantime_

## usage

To use, simply pass the lua file as an argument to the executable:

```sh
./walrus run my_file.lua
```

Passing arguments to lua requires appending arguments towards the end of a command as illustrated:

```sh
./walrus run file.lua -t
```

to init type definitions (stub files) **in current directory** if required:

```sh
./walrus init
```

## building

There is a `build.lua` script that can be run by walrus and it builds walrus for your platform. (_I will add tests to it and defining platform targets soon_)

## brief overview of the extensions

There are extensions for the os (such as sleep and file functions) and threads (so far).

### `os`

These list the extensions to `os` only.

- `status(path) -> table`: returns table with `size`, `last_status_change`, `last_file_access`, `last_file_modification`, `type`, and `permissions`.
- `rmdir(path)`: removes an **empty** directory
- `createdir(path)`: creates a directory
- `exists(path) -> bool`: checks if a path exists
- `sleep(time_in_milliseconds)`: calls sleep on main thread in milliseconds
- `listdir(path) -> table`: returns an array of strings indicating paths
- `onexit(handler)`: sets up an exit handler for when `os.exit()` is called
- `chdir(path)`: changes current working directory
- `getcwd() -> string`: gets the current working directory

### `threads`

Threads are minimal at the moment.

- `spawn(path) -> thread`: spawns a thread to run the specified path to a lua file
- `thread:join()`: joins the thread to the current thread

_note: all `thread`s join on `__gc`._

### `sockets`

Sockets are _heavily untested_ at the moment.

- `open(socket_type, cfg) -> socket`: `socket_type` takes `"udp"` or `"tcp"`, and `cfg` is a table which takes `host` (string), `port` (integer), and `passive` (boolean)
- `listen(socket, handler, backlog)`: listens on a tcp socket and forwards incoming clients to the handler function. `backlog` is for how many requests the socket queues up. only use for tcp sockets.
- `socket:recvfrom(byte_amount) -> string, int, string, int`: returns bytes, bytes received, address, and port. only use for udp sockets
- `socket:sendto(data, address, port) -> int`: returns bytes sent. only use for udp sockets
- `socket:recv(byte_amount) -> string, int`: returns data and bytes received. only use for tcp sockets.
- `socket:send(data) -> int`: returns bytes sent. only use for tcp sockets.
- `socket:close()`: closes socket

### `http`

- `request(method, host, data) -> response`: `method` takes uppercase valid http methods, `host` should also be a valid host, and `data` is an optional table which can contain a key-value `headers` table and/or a string `body`. `response` contains key-value `headers`, a string `body`, and an integer `status`.
- `listen(hostname, port, handler_function)`: `hostname` is a string, `port` is an integer, and `handler_function` should take an `integer` for the server fd (to allow closing) and a `table` for the request. The `request` table contains key-value table of `headers`, `body`, `path`, and `query` as string. **note: the server is blocking**
- `close(server_fd):` closes the server (ideally used from within a request)

## why

I feel like a broken clock when copy and pasting 'workarounds' to work with directories or other niche things in lua using only os.execute. Hence, I thought... why not just make myself a 'runtime' that helps with those features so I can just get into the groove of creating little tools that help my day-to-day work. (and top of that why not open source it!)

Some might also ask: why inject into already present libraries? The answer is because _I feel as if they belong there_. Yes, it could cause confusion down the line for others who look at code using it (and think its apart of the standard), but the primary user is myself, and Lua is quite niche anyways. Worst-case scenario present library 'extensions' gets moved into its own 'extension'.

## todos in the future

- consider allowing windows support (since at the moment stuff such as threads and sockets rely specifically on the OS being UNIX based)
- ensure backwards compatibility whenever we update
- testing
- targets in the build.lua
