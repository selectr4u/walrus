---@meta

---@class walrus.HttpRequestOptions
---@field body string|nil
---@field headers table<string, string>|nil

---@class walrus.HttpResponse
---@field status integer
---@field body string
---@field headers table<string, string>

---@class walrus.HttpRequest
---@field path string
---@field query string
---@field body string
---@field headers table<string, string>

---@class walrus.HttpResponseOptions
---@field status_code integer|nil
---@field status_message string|nil
---@field headers table<string, string>|nil
---@field body string|nil

---@class walrus.Http
http = {}

---@param method string
---@param url string
---@param options walrus.HttpRequestOptions|nil
---@return walrus.HttpResponse
function http.request(method, url, options) end

---@param hostname string
---@param port integer
---@param handler fun(server_fd: integer, request: walrus.HttpRequest): walrus.HttpResponseOptions
function http.listen(hostname, port, handler) end

---@param server_fd integer
function http.close(server_fd) end

return http
