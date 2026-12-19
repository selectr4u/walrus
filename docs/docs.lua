local wdg = require("docs.wdg")

-- basic template
local template = [[
    <!doctype html>
    <html>
        <head>
            <link rel="stylesheet" href="styles.css" />
        </head>
        <body>
            <h1>%s</h1>
            <p>runtime providing extensions on top of Lua 5.5</p>
            %s
            <hr />
            %s
        </body>
    </html>
    ]]

local function code(text)
    return string.format("<code>%s</code>", wdg.esc(text))
end

local function p(text)
    return string.format("<p>%s</p>", text)
end

local intro = wdg.collection({
    title = "introduction",
    summary = "a brief introduction to walrus",
    references = {
        wdg.reference({
            title = "usage",
            contents = {
                p(
                    "walrus is a host runtime and provides extensions to the lua runtime, targetting lua 5.5 in particular."),
                p("running a file using walrus is relatively simple:"),
                code("walrus run myfile.lua"),
                p("and arguments can be passed to it as well:"),
                code("walrus run myfile.lua -a another_argument"),
                p("If you want type definitions for your language server (assuming its the lualsp), you can do:"),
                code("walrus init")
            }
        })
    }
})

-- *os*
local os_docs = wdg.collection({
    title = code("os"),
    id = "os",
    summary = "extensions to the built in " .. code("os") .. " facilities",
    references = {
        wdg.reference({
            title = code("os.status(path)"),
            contents = {
                p(
                    "Inspects a filesystem path with " ..
                    code("stat") ..
                    " and returns a table with " ..
                    code("size") ..
                    ", " ..
                    code("type") ..
                    ", " ..
                    code("permissions") ..
                    ", " ..
                    code("last_status_change") ..
                    ", " ..
                    code("last_file_access") ..
                    ", and " ..
                    code("last_file_modification") .. ", or " .. code("nil") .. " if the path cannot be accessed."),
                code("local info = os.status(\"page\")")
            }
        }),
        wdg.reference({
            title = code("os.rmdir(path)"),
            contents = {
                p("Removes an empty directory at " .. code("path") .. " and raises an error if removal fails."),
                code("os.rmdir(\"empty_dir\")")
            }
        }),
        wdg.reference({
            title = code("os.createdir(path)"),
            contents = {
                p("Creates a directory at " ..
                    code("path") .. " with permissions " .. code("0755") .. " and raises an error if creation fails."),
                code("os.createdir(\"page\")")
            }
        }),
        wdg.reference({
            title = code("os.exists(path)"),
            contents = {
                p("Returns " ..
                    code("true") ..
                    " if " ..
                    code("path") .. " is accessible via " .. code("stat") .. ", or " .. code("false") .. " otherwise."),
                code("if not os.exists(\"page\") then os.createdir(\"page\") end")
            }
        }),
        wdg.reference({
            title = code("os.sleep(milliseconds)"),
            contents = {
                p("Pauses execution for the given duration in milliseconds."),
                code("os.sleep(250)")
            }
        }),
        wdg.reference({
            title = code("os.listdir(path)"),
            contents = {
                p("Returns a list of directory entry names in " ..
                    code("path") ..
                    " excluding " ..
                    code(".") .. " and " .. code("..") .. ", or raises an error if the directory cannot be opened."),
                code("local entries = os.listdir(\"src\")")
            }
        }),
        wdg.reference({
            title = code("os.exit([code [, close_state]])"),
            contents = {
                p("Runs registered exit handlers, optionally closes the Lua state when " ..
                    code("close_state") .. " is true, and exits the process with an integer code or boolean status."),
                code("os.exit(0, true)")
            }
        }),
        wdg.reference({
            title = code("os.onexit(fn)"),
            contents = {
                p("Registers a callback function to run during " ..
                    code("os.exit()") .. " and returns its registry reference integer."),
                code("local ref = os.on_exit(function() cleanup() end)")
            }
        }),
        wdg.reference({
            title = code("os.chdir(path)"),
            contents = {
                p("Changes the current working directory to " ..
                    code("path") .. " and returns the underlying " .. code("chdir") .. " status integer."),
                code("local status = os.chdir(\"page\")")
            }
        }),
        wdg.reference({
            title = code("os.getcwd()"),
            contents = {
                p("Returns the current working directory path string, or raises an error with " ..
                    code("errno") .. " on failure."),
                code("local cwd = os.getcwd()")
            }
        })
    }
})

-- *threads*
local threads_docs = wdg.collection({
    title = code("threads"),
    id = "threads",
    summary = "background script execution via POSIX threads",
    references = {
        wdg.reference({
            title = code("threads.spawn(path)"),
            contents = {
                p("Spawns a background thread running the Lua script at " ..
                    code("path") ..
                    " in its own " ..
                    code("lua_State") ..
                    " with standard libraries and registered extensions loaded, returning a thread handle userdata. Raises an error if called from inside a child thread or if thread creation fails."),
                code("local t = threads.spawn(\"worker.lua\")")
            }
        }),
        wdg.reference({
            title = code("thread:join()"),
            contents = {
                p("Waits for the thread associated with the userdata handle to finish executing and marks it as joined."),
                code("t:join()")
            }
        })
    }
})

-- *sockets*
local sockets_docs = wdg.collection({
    title = code("sockets"),
    id = "sockets",
    summary = "IPv4 TCP and UDP sockets with listening and connection handles",
    references = {
        wdg.reference({
            title = code("sockets.open(stype, [config])"),
            contents = {
                p("Creates an IPv4 socket for " ..
                    code("\"tcp\"") ..
                    " or " ..
                    code("\"udp\"") ..
                    " using an optional configuration table with " ..
                    code("hostname") ..
                    " (default " ..
                    code("\"127.0.0.1\"") ..
                    "), " ..
                    code("port") ..
                    " (default " ..
                    code("8080") .. "), and " .. code("passive") .. ", returning a socket handle userdata."),
                code("local sock = sockets.open(\"tcp\", { hostname = \"127.0.0.1\", port = 8080 })")
            }
        }),
        wdg.reference({
            title = code("sockets.listen(sock, handler, [backlog])"),
            contents = {
                p("Listens on a passive TCP socket handle with an optional " ..
                    code("backlog") ..
                    " (default " ..
                    code("10") ..
                    ") and invokes " ..
                    code("handler(client_sock)") .. " with a new socket handle for each accepted connection."),
                code("sockets.listen(server, function(client) client:send(\"hello\") client:close() end)")
            }
        }),
        wdg.reference({
            title = code("sock:recv(bytes, [flags])"),
            contents = {
                p("Receives up to " .. code("bytes") .. " from a TCP socket handle and returns the received string."),
                code("local chunk = sock:recv(1024)")
            }
        }),
        wdg.reference({
            title = code("sock:send(data, [flags])"),
            contents = {
                p("Sends " .. code("data") .. " over an open TCP socket handle and returns the number of bytes sent."),
                code("local sent = sock:send(\"ping\")")
            }
        }),
        wdg.reference({
            title = code("sock:recvfrom(bytes, [flags])"),
            contents = {
                p("Receives up to " ..
                    code("bytes") ..
                    " from a UDP socket handle and returns the payload string, byte count, sender IP string, and sender port number."),
                code("local data, n, ip, port = sock:recvfrom(1024)")
            }
        }),
        wdg.reference({
            title = code("sock:sendto(data, ip, port, [flags])"),
            contents = {
                p("Sends " ..
                    code("data") ..
                    " from an open UDP socket handle to the specified IPv4 " ..
                    code("ip") .. " and " .. code("port") .. ", returning the number of bytes sent."),
                code("local sent = sock:sendto(\"hello\", \"127.0.0.1\", 9000)")
            }
        }),
        wdg.reference({
            title = code("sock:get_host()"),
            contents = {
                p("Returns the host string associated with the socket handle."),
                code("local host = sock:get_host()")
            }
        }),
        wdg.reference({
            title = code("sock:get_port()"),
            contents = {
                p("Returns the port number associated with the socket handle."),
                code("local port = sock:get_port()")
            }
        }),
        wdg.reference({
            title = code("sock:get_type()"),
            contents = {
                p("Returns the socket protocol string " .. code("\"tcp\"") .. " or " .. code("\"udp\"") .. "."),
                code("local proto = sock:get_type()")
            }
        }),
        wdg.reference({
            title = code("sock:close()"),
            contents = {
                p(
                    "Closes the socket file descriptor and marks the handle as closed, or raises an error if already closed."),
                code("sock:close()")
            }
        })
    }
})

-- *http*
local http_docs = wdg.collection({
    title = code("http"),
    id = "http",
    summary = "HTTP client requests via libcurl and HTTP server handling",
    references = {
        wdg.reference({
            title = code("http.request(method, url, [options])"),
            contents = {
                p("Sends an HTTP request using " ..
                    code("method") ..
                    " and " ..
                    code("url") ..
                    " with an optional " ..
                    code("options") ..
                    " table containing " ..
                    code("body") ..
                    " and " ..
                    code("headers") ..
                    " (key-value pairs), returning a response table with " ..
                    code("status") .. ", " .. code("body") .. ", and " .. code("headers") .. "."),
                code(
                    "local res = http.request(\"GET\", \"https://example.com\", { headers = { Accept = \"application/json\" } })")
            }
        }),
        wdg.reference({
            title = code("http.listen(hostname, port, handler)"),
            contents = {
                p("Starts a blocking HTTP server bound to " ..
                    code("hostname") ..
                    " and " ..
                    code("port") ..
                    ", invoking " ..
                    code("handler(server_fd, req)") ..
                    " for incoming requests where " ..
                    code("req") ..
                    " provides " ..
                    code("path") ..
                    ", " ..
                    code("query") ..
                    ", " ..
                    code("body") ..
                    ", and " ..
                    code("headers") ..
                    ", and expecting a response table with optional " ..
                    code("status_code") ..
                    ", " .. code("status_message") .. ", " .. code("headers") .. ", and " .. code("body") .. "."),
                code(
                    "http.listen(\"127.0.0.1\", 8080, function(server_fd, req) return { status_code = 200, body = \"ok\" } end)")
            }
        }),
        wdg.reference({
            title = code("http.close(fd)"),
            contents = {
                p("Closes the given server file descriptor."),
                code("http.close(server_fd)")
            }
        })
    }
})

--[[ add toc ]]
local modules = { "os", "threads", "sockets", "http" }

local items = {}
for _, mod in ipairs(modules) do
    items[#items + 1] = string.format('      <li><a href="#%s">%s</a></li>', mod, mod)
end

local toc = table.concat({
    "<nav>",
    "  <ul>",
    '<li><a href="https://github.com/selectr4u/walrus">github</a></li>',
    table.concat(items, "\n"),
    "  </ul>",
    "</nav>",
}, "\n")


--[[ assemble all the docs ]]
local combined_docs = wdg.build(intro, 2) .. "<hr />" .. wdg.build(os_docs, 2) .. "<hr />" ..
    wdg.build(threads_docs, 2) .. "<hr />" .. wdg.build(sockets_docs, 2) .. "<hr />" .. wdg.build(http_docs, 2)

local file = io.open("docs/static/index.html", "w+")

assert(file ~= nil, "could not create file")

file.write(file, string.format(template, "walrus", toc, combined_docs))
