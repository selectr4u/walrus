--[[
now..
instead we have a project
it gets initialised
you can do add_include_path
remember lua can be used to do custom stuff! just providing basic stuff here and abstracting stuff
from this.. you produce an executable (or optionally produce an object file)
we assume gnu compiler... but ig whack ur own compiler in?
everything is just.. set_raw_flag. but because of the names.. we dont have to worry about specific tags which is something i quite like! :)

also mistyped some tags and now i can generate compile commands for more complex projects!
]]

local function exists(file)
    local ok, err, code = os.rename(file, file)
    if not ok then
        if code == 13 then
            -- permission denied but exists
            return true
        end
    end
    return ok, err
end

local function round(num)
    return math.floor(num * 10000) / 10000
end

local function timer()
    local time_at_start = os.clock()

    return function()
        local diff = os.clock() - time_at_start
        return diff
    end
end

local project = {}
project.__index = project

function project.new(name, compiler, working_directory, output_directory, dnc)
    dnc = dnc or false
    local init = {}

    init.name = name
    init.compiler = compiler
    init.working_directory = working_directory or "."
    init.output_directory = output_directory or "."
    init.flags = {}
    init.include_paths = {}
    init.files = {}
    init.finished = false

    -- create working directory (if not already exists)
    assert(exists(working_directory), "working directory does NOT exist! can not continue")

    -- create output directory
    if not exists(output_directory) then
        local succ, _, code = os.execute("mkdir \"" .. output_directory .. "/\"")
        assert(succ == true, "err: " .. code)
    else
        if not dnc then
            print("warning! overwriting output directory, press enter to continue")
            local _ = io.read() -- your opportunity to cancel
        end
    end


    local self = setmetatable(init, project)
    return self
end

function project:set_raw_flag(flag_str)
    table.insert(self.flags, flag_str)
end

-- everything below this does.. rely on raw_flag lol.

function project:add_file(file_loc)
    file_loc = self.working_directory .. "/" .. file_loc
    assert(exists(file_loc), "file does not exist: " .. file_loc)
    self:set_raw_flag("'" .. file_loc .. "'")
    table.insert(self.files, file_loc)
end

function project:add_include_path(path_loc)
    path_loc = "'" .. self.working_directory .. "/" .. path_loc .. "'" -- the way i forgot single quotes existed
    self:set_raw_flag("-I" .. path_loc)
    table.insert(self.include_paths, path_loc)
end

function project:add_library_path(lib_path)
    self:set_raw_flag("-L'" .. self.working_directory .. "/" .. lib_path .. "'")
end

function project:add_library(lib_name)
    self:set_raw_flag("-l\"" .. lib_name .. "\"")
end

function project:build(executable_name)
    assert(self.finished ~= true, "project already built!")
    local stop_timer = timer()

    local shell_string = self.compiler ..
        " " .. table.concat(self.flags, " ") .. " -o \"" .. self.output_directory .. "/" .. executable_name .. "\""
    local succ, _, code = os.execute(shell_string)
    assert(succ == true, "error: " .. code)

    -- return time it took
    return round(stop_timer())
end

function project:build_as_object(object_name)
    assert(self.finished ~= true, "project already built!")
    local stop_timer = timer()


    local succ, _, code = os.execute(self.compiler ..
        " -c " .. table.concat(self.flags, " ") .. " -o " .. self.output_directory .. "/" .. object_name)
    assert(succ == true, "error: " .. code)


    -- return time it took
    return round(stop_timer())
end

function project:create_compile_commands()
    local handle = io.popen("pwd")
    assert(handle ~= nil, "could not get abs directory")
    local abs_root = handle:read("*a"):gsub("%s+", "") -- gets current absolute path
    handle:close()

    local entries = {}

    for _, file in ipairs(self.files) do
        local cmd_parts = { self.compiler }

        for _, include_path in ipairs(self.include_paths) do
            -- make include path absolute (because relative suck)
            table.insert(cmd_parts, "-I" .. abs_root .. "/" .. include_path)
        end

        table.insert(cmd_parts, abs_root .. "/" .. file)
        table.insert(cmd_parts, "-fsyntax-only")

        local command_str = table.concat(cmd_parts, " ")

        local entry = string.format([[  {
        "directory": "%s",
        "command": "%s",
        "file": "%s/%s"
        }]], abs_root, command_str, abs_root, file)

        table.insert(entries, entry)
    end

    local json_string = "[\n" .. table.concat(entries, ",\n") .. "\n]"
    local f = io.open("compile_commands.json", "w+")
    assert(f ~= nil, "could not create compile_commands.json")
    f:write(json_string)
    f:close()

    print("generated compile_commands.json")
end

function project.exists(file_path)
    return exists(file_path)
end

return project
