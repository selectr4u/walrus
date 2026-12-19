---@meta

---@class walrus.Thread
local Thread = {}

function Thread:join() end

---@class walrus.Threads
threads = {}

---@param path string
---@return walrus.Thread
function threads.spawn(path) end

return threads
