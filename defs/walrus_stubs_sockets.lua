---@meta

---@class walrus.SocketConfig
---@field hostname string|nil
---@field port integer|nil
---@field passive boolean|nil

---@class walrus.Socket
local Socket = {}

---@param bytes integer
---@param flags integer|nil
---@return string
---@return integer
function Socket:recv(bytes, flags) end

---@param data string
---@param flags integer|nil
---@return integer
function Socket:send(data, flags) end

---@param bytes integer
---@param flags integer|nil
---@return string
---@return integer
---@return string
---@return integer
function Socket:recvfrom(bytes, flags) end

---@param data string
---@param ip string
---@param port integer
---@param flags integer|nil
---@return integer
function Socket:sendto(data, ip, port, flags) end

---@return string
function Socket:get_host() end

---@return integer
function Socket:get_port() end

---@return "tcp"|"udp"|"unknown"
function Socket:get_type() end

function Socket:close() end

---@class walrus.Sockets
sockets = {}

---@param socket_type "tcp"|"udp"
---@param config walrus.SocketConfig|nil
---@return walrus.Socket
function sockets.open(socket_type, config) end

---@param socket walrus.Socket
---@param handler fun(client: walrus.Socket)
---@param backlog integer|nil
function sockets.listen(socket, handler, backlog) end

return sockets
