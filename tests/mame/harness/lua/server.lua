-- Command server for the generic MAME harness (-autoboot_script).
--
-- Replaces MAME's `-console` stdin protocol, whose console plugin
-- intermittently fails with "[LUA ERROR] in thread: return value must be
-- string" right after reading a line - the line is then silently dropped
-- and the caller waits forever. Here the harness writes numbered files
-- cmd_1.lua, cmd_2.lua, ... (atomic rename) into $MAMECTL_DIR; each is run
-- once, in order, from a periodic callback (emu.wait works inside, like in
-- the console). Replies go to stdout (print), as before.
local dir = os.getenv("MAMECTL_DIR")
local hdir = debug.getinfo(1, "S").source:match("@(.*/)")
local h = dofile(hdir .. "helpers.lua")
-- chunks see the helpers as global `h` (the script has its own globals)
local env = setmetatable({ h = h }, { __index = _G })

local seq = 1
local busy = false
emu.register_periodic(function()
  if busy then return end
  local name = dir .. "/cmd_" .. seq .. ".lua"
  local f = io.open(name, "rb")
  if not f then return end
  local code = f:read("a")
  f:close()
  os.remove(name)
  seq = seq + 1
  busy = true
  local fn, err = load(code, "cmd", "t", env)
  if not fn then
    print("error: " .. tostring(err))
  else
    local ok, e = pcall(fn)
    if not ok then print("error: " .. tostring(e)) end
  end
  busy = false
end)
print("MAMECTL_READY")
