--[[
build system
ensures libliua.a is built
and also builds basically everything else
thank god for lua (definitely no favouritism)
]]

local slbsc = require("slbsc")

local walrus = slbsc.new("walrus", "gcc", "src", "./out", true) -- dnc @ end

-- make sure liblua.a exists!
if not slbsc.exists("src/lua/liblua.a") then
    -- we make it...
    os.execute("cd src/lua | make liblua.a")

    assert(slbsc.exists("src/lua/liblua.a "), "liblua.a does not exist despite doing make!")
end

walrus:add_library_path("lua")
walrus:add_library("lua")
walrus:add_include_path("lua")
walrus:add_file("main.c")

-- rt extensions
walrus:add_file("extensions/os/os.c")
walrus:add_file("extensions/threads/threads.c")

walrus:set_raw_flag("-std=c11")
walrus:set_raw_flag("-DDEBUG")



walrus:create_compile_commands()

local time = walrus:build("walrus")
print("time took: " .. time .. " seconds")
