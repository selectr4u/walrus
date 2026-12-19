--[[
returns a function that builds a string allowing file embedding in .h files

would look something like below. _wef prefix just means walrus embedded file
const unsigned char _wef_NAME[] = { ... };
const unsigned int _wef_NAME_size = 100;
]]

local function embed_file_to_str(name, path)
    local file = io.open(path, "rb")
    assert(file ~= nil, "could not open file " .. path)

    local template = [[

const unsigned char _wef_]] .. name .. [[[] = {%s};
const unsigned int _wef_]] .. name .. [[_size = %s;

    ]]

    local size = file:seek("end")
    file:seek("set", 0)

    local contents = file:read("a")

    file:close()

    local out = {}
    for i = 1, #contents do
        local b = string.unpack("B", contents, i)
        out[i] = string.format("0x%02x", b)
    end

    local raw_hex = table.concat(out, ",")

    return string.format(template, raw_hex, size)
end

return embed_file_to_str
