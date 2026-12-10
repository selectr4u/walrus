--[[
build system using walrus itself (yay)
]]

local CC = "gcc"
local SRC_DIR = "src/"
local TESTS_DIR = "tests/"
local LUA_DIR = "src/lua/"
local LIBLUA_PATH = LUA_DIR .. "liblua.a"
local OUT_DIR = "out/"
local BIN_PATH = OUT_DIR .. "walrus"

local os = require("os")

-- more graceful error message
local function perror(...)
    print("[failed to build walrus]: " .. ...)
    os.exit(1, true)
end

local function build(args)
    local command = string.format("%s %s -o %s", CC, table.concat(args, " "), BIN_PATH)

    if not os.exists(OUT_DIR) then
        os.createdir(OUT_DIR)
    end

    local succ, msg = os.execute(command)

    if not succ then
        perror(msg)
    end
end

local function add_build_files_relative_to_src(tbl)
    local new_tbl = {}
    for _, item in ipairs(tbl) do
        table.insert(new_tbl, SRC_DIR .. item)
    end
    return new_tbl
end

local function join_tables(tbl1, tbl2)
    local new_tbl = {}

    for _, item in ipairs(tbl1) do
        table.insert(new_tbl, item)
    end

    for _, item in ipairs(tbl2) do
        table.insert(new_tbl, item)
    end
    return new_tbl
end

--[[
** build lua if does not exist **
]]

if not os.exists(LIBLUA_PATH) then
    local succ, msg = os.execute("cd " .. LUA_DIR .. " && make")

    if not succ then
        perror(msg)
    end

    if not os.exists(LIBLUA_PATH) then
        perror("liblua.a still does not exist despite doing make")
    end
end


-- build all provided files
local files = add_build_files_relative_to_src(
    {
        "main.c",
        "extensions/os/os.c",
        "extensions/threads/threads.c",
        "extensions/sockets/sockets.c",
    }
)

local build_args = {
    "-I" .. LUA_DIR,
    "-I" .. SRC_DIR,
    "-L" .. LUA_DIR,
    "-llua",
    "-std=c11",
    "-lpthread",
}

if (arg[2] == "debug") then
    table.insert(build_args, "-DDEBUG")
end

build(join_tables(files, build_args))
