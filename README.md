# walrus 🦭

runtime providing extensions on top of Lua 5.5.

_note: only supports UNIX based systems_

_another note: i have not yet documented extensively, on here, the extensions, but browsing through the source code will help in the meantime_

## usage

To use, simply pass the lua file as an argument to the executable:

```sh
./walrus my_file.lua
```

Passing arguments to lua requires appending arguments towards the end of a command as illustrated:

```sh
./walrus file.lua -t
```

## brief overview of the extensions

There are extensions for the os (such as sleep and file functions) and threads (so far).

### os

These list the extensions to `os` only.

- `status(path) -> table`: returns table with `size`, `last_status_change`, `last_file_access`, `last_file_modification`, `type`, and `permissions`.
- `rmdir(path)`: removes an **empty** directory
- `createdir(path)`: creates a directory
- `exists(path) -> bool`: checks if a path exists
- `sleep(time_in_milliseconds)`: calls sleep on main thread in milliseconds
- `listdir(path) -> table`: returns an array of strings indicating paths
- `on_exit(handler)`: sets up an exit handler for when `os.exit()` is called
- `chdir(path)`: changes current working directory
- `getcwd() -> string`: gets the current working directory

### threads

Threads are minimal at the moment.

`spawn(path) -> thread`: spawns a thread to run the specified path to a lua file
`thread:join()`: joins the thread to the current thread

_note: all `thread`s join on `__gc`._

### http

(not yet implemented)

### sockets

(not yet implemented)

## why

I feel like a broken clock when copy and pasting 'workarounds' to work with directories or other niche things in lua using only os.execute. Hence, I thought... why not just make myself a 'runtime' that helps with those features so I can just get into the groove of creating little tools that help my day-to-day work. (and top of that why not open source it!)

## todos in the future

- consider allowing windows support (since at the moment stuff such as threads and sockets rely specifically on the OS being UNIX based)
- ensure backwards compatibility whenever we update
