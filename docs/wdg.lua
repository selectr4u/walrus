--[[
whats weird doc gen?
generate documentation from lua scripts
its important to note that it doesn't generate from definitions..
but rather generate from what you input. why? because i like granular
control over what i document and how. if you wanted to automate definitions
you could technically create another automation for this. me however, not
needed.

definitions are defined as collections
collections contain references
a reference is :
{
    title = title
    contents = {
        "text",
        code("add 1")
    }
}

a collection is : {
    title = "text",
    summary = "summary",
    children
}

you might ask, whats the difference between a reference and a collection.
a collection can have children. a reference should only reference a specific
piece of code or a specific scenario where there are no sub-scenarios.
children come AFTER references as standard

also not saying it outputs things in a pretty manner. its just html.
]]

local function heading_tag(depth)
    local level = math.min(math.max(depth, 1), 6)
    return "h" .. level
end

local function transform(tbl, transform_fn)
    local new_tbl = {}
    for i, item in ipairs(tbl) do
        new_tbl[i] = transform_fn(item)
    end
    return new_tbl
end

local function build_reference(reference, root_depth)
    -- reference is quite easy to build
    local tag = heading_tag(root_depth + 1)
    local id_attribute = ""

    if reference.id then
        id_attribute = string.format([[id="%s"]], tostring(reference.id))
    end

    local reference_title = string.format([[<%s class="ref-title" %s>%s</%s>]], tag, id_attribute,
        reference.title,
        tag) -- + 1 of course!!

    local contents = table.concat(transform(reference.contents, function(item)
        assert(type(item) == "string")
        return string.format("%s", item)
    end), "")

    return string.format([[%s<div>%s</div>]], reference_title, contents)
end

local function build_collection(collection, depth)
    assert(collection.title, "expected a collection")
    -- a collection is a little more complicated to build than a reference
    -- first we build the references
    if depth == nil then
        depth = 1
    end

    local collection_page = {}
    local id_attribute = ""

    if collection.id then
        id_attribute = string.format([[id="%s"]], tostring(collection.id))
    end

    if collection.summary then
        table.insert(collection_page, string.format([[<p class="summary">%s</p>]], collection.summary))
    end

    if collection.references then
        for _, ref in ipairs(collection.references) do
            table.insert(collection_page, build_reference(ref, depth))
        end
    end

    -- then we build children
    if collection.children then
        for _, child_collection in ipairs(collection.children) do
            table.insert(collection_page, build_collection(child_collection, depth + 1))
        end
    end

    local tag = heading_tag(depth)

    return string.format([[<%s %s>%s</%s><div>%s</div>]], tag, id_attribute, collection.title, tag,
        table.concat(collection_page, " "))
end

local wdg = {}

wdg.esc = function(s)
    s = tostring(s)
    return s:gsub("&", "&amp;")
        :gsub("<", "&lt;")
        :gsub(">", "&gt;")
        :gsub('"', "&quot;")
end

wdg.build = function(definitions, start_depth)
    return build_collection(definitions, start_depth)
end


--[[ these are simply helper functions in ensuring things exist so you don't get broken html (or.. however you decide to do things )]]
wdg.collection = function(definition)
    assert(definition.title ~= nil, "expected title in definition")
    assert(definition.references or definition.children, "expected at least references or children to be defined")

    return definition
end

wdg.reference = function(reference)
    assert(reference.title, "expected title in reference")
    assert(type(reference.contents) == "table", "expected table for content in reference")
    assert(#reference.contents > 0, "expected table to not be empty for content in reference")

    return reference
end

return wdg
