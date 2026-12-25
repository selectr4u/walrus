--[[
build system using walrus itself (yay)
]]

local CC = "cc"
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
        return
    end
end


local function generate_compile_commands(dir, files, args)
    local template = [[
        [
        %s
        ]
    ]]
    local individual_template = [[
        {
        "directory": "%s",
        "arguments": [
          %s
        ],
        "file": "%s"
        }
    ]]

    local combined = {}

    -- apply edits to the args table so its in "%s" form
    local transformed_args = {}
    for i, argfound in ipairs(args) do
        transformed_args[i] = string.format("\"%s\"", argfound)
    end

    for _, file in ipairs(files) do
        local filled_individual_template =
            string.format(individual_template, dir, table.concat(transformed_args, ","),
                file)
        table.insert(combined, filled_individual_template)
    end

    local filled_full_template = string.format(template, table.concat(combined, ", "))

    -- open file and overwrite
    local file = io.open("compile_commands.json", "w+")
    if not file then
        perror("could not open/create compile_commands.json")
        return
    end

    file:write(filled_full_template):close()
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

local function contains(tbl, search_item)
    for i, item in ipairs(tbl) do
        if (search_item == item) then
            return i
        end
    end

    return false
end

local function transform(tbl, transformation_func)
    local new_tbl = {}
    for _, item in ipairs(tbl) do
        table.insert(new_tbl, transformation_func(item))
    end
    return new_tbl
end

--[[
** allow flags/args to be passed to cc before hand **
note: means we can target platforms (-ish)
]]
if contains(arg, "--cc-args") then
    local loc = contains(arg, "--cc-args") + 1
    if arg[loc] then
        CC = CC .. " " .. arg[loc]
    end
end

--[[
** build lua if does not exist **
]]

if #os.listdir(LUA_DIR) == 0 then
    perror("lua directory empty, please do 'git submodule update --init --recursive'")
end

if not os.exists(LIBLUA_PATH) then
    local succ, msg = os.execute("cd " .. LUA_DIR .. " && make CC=" .. CC .. " && make clean")

    if not succ then
        perror(msg)
    end

    if not os.exists(LIBLUA_PATH) then
        perror("liblua.a still does not exist despite doing make")
        return
    end
end

-- build all provided files
local files = add_build_files_relative_to_src(
    {
        "main.c",
        "extensions/os/os.c",
        "extensions/threads/threads.c",
        "extensions/sockets/sockets.c",
        "extensions/http/http.c",
        "extensions/globals/globals.c"
    }
)

local build_args = {
    "-I" .. SRC_DIR,
    "-I" .. LUA_DIR,
    "-L" .. LUA_DIR,
    "-llua",
    "-std=c11",
    "-lpthread",
    "-lcurl"
}

if contains(arg, "--debug") or contains(arg, "-d") then
    table.insert(build_args, "-DDEBUG")
    table.insert(build_args, "-g")
end

loadfile("tools/create_eh.lua")() -- does the creation of embedded files

--[[ embedding version ]]
do
    local version = loadfile("version.lua")()
    local file = io.open("src/version.h", "w+")
    assert(file ~= nil, "could not open src/version.h")
    file:write(string.format("#define WALRUS_VERSION \"%s\"", version))
    file:close()
end

-- so we can have intellisense support (-fsyntax-only)
generate_compile_commands(os.getcwd(), files, join_tables(build_args, { "-fsyntax-only" }));

build(join_tables(files, build_args))

print("built walrus in " .. BIN_PATH)
