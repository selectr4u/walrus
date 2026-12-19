---@meta

---@class walrus.Status
---@field size integer
---@field last_status_change integer
---@field last_file_access integer
---@field last_file_modification integer
---@field type string
---@field permissions integer

---@param path string
---@return walrus.Status|nil
function os.status(path) end

---@param path string
function os.rmdir(path) end

---@param path string
function os.createdir(path) end

---@param path string
---@return boolean
function os.exists(path) end

---@param milliseconds integer
function os.sleep(milliseconds) end

---@param path string
---@return string[]
function os.listdir(path) end

--[[
os.exit() not included as we don't change anything
]]

---@param handler fun()
---@return integer
function os.on_exit(handler) end

---@param path string
---@return integer
function os.chdir(path) end

---@return string
function os.getcwd() end
