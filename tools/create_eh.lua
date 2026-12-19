--[[
creates the embedded.h header you see in src
]]

local embed_file = require("tools.embed_file")

-- creates it in src/embedded.h so you dont need to move it! how nice of us
local file = io.open("src/embedded.h", "w+")

assert(file ~= nil, "could not open file")

file:write("/* includes embedded files (generated using create_eh.lua) */\n")

file:write(embed_file("os", "defs/walrus_stubs_os.lua"))
file:write(embed_file("threads", "defs/walrus_stubs_threads.lua"))
file:write(embed_file("sockets", "defs/walrus_stubs_sockets.lua"))
file:write(embed_file("http", "defs/walrus_stubs_http.lua"))
file:write(embed_file("luarc", "defs/.luarc.json"))
file:close()
