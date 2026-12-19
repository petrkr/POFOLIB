-- Copied from POFOSCAB tests/lua/helpers.lua ; generic MAME harness
-- (smartcable/PFTD/file-server specifics dropped, text-entry helper added).
--
-- Loaded into MAME's -console Lua via dofile() by harness/mamectl.py.
-- Keyboard matrix ioport tags are ":keyboard:Yn" (older forks) or ":Yn"
-- (newer); find_field() tries both.

local function find_field(tag, name)
  local port = manager.machine.ioport.ports[tag]
  if not port then
    local bare_tag = ":" .. tag:match("([^:]+)$")
    port = manager.machine.ioport.ports[bare_tag]
  end
  if not port then
    emu.print_error("helpers: no ioport " .. tag)
    return nil
  end
  local field = port.fields[name]
  if not field then
    emu.print_error("helpers: no field '" .. name .. "' on " .. tag)
  end
  return field
end

local function tap(field, hold, gap)
  if field then field:set_value(1) end
  emu.wait(hold)
  if field then field:set_value(0) end
  emu.wait(gap)
end

-- Types a line (text .. Enter) through natkeyboard and waits until the
-- posting queue is drained.
local function type_line(text)
  local nk = manager.machine.natkeyboard
  nk:post(text .. "\n")
  while nk.is_posting do
    emu.wait(0.05)
  end
end

local function soft_reboot()
  manager.machine:soft_reset()
end

-- Hex dump of `length` bytes at `addr` in space `space_name` of device `tag`.
local function dump_memory(tag, space_name, addr, length)
  local dev = manager.machine.devices[tag]
  if not dev then
    emu.print_error("helpers.dump_memory: no " .. tag .. " device")
    return ""
  end
  local mem = dev.spaces[space_name]
  if not mem then
    emu.print_error("helpers.dump_memory: no '" .. space_name .. "' space on " .. tag)
    return ""
  end
  local out = {}
  for i = 0, length - 1 do
    out[#out + 1] = string.format("%02X", mem:read_u8(addr + i))
  end
  return table.concat(out)
end

-- HD61830 device-local VRAM; 320 bytes = 40 cols x 8 rows text mode.
local function dump_vram(length)
  return dump_memory(":hd61830", "videoram", 0, length or 320)
end

local function screenshot(path)
  local screen = manager.machine.screens[":screen"]
  if not screen then
    emu.print_error("helpers.screenshot: no :screen device")
    return
  end
  local err = screen:snapshot(path)
  if err then emu.print_error("helpers.screenshot: " .. tostring(err)) end
end

-- Wall-clock watchdog (replaces -seconds_to_run, which must not be used):
-- exits MAME once `seconds` of real time have passed.
local function watchdog(seconds)
  local deadline = os.time() + seconds
  emu.add_machine_frame_notifier(function()
    if os.time() >= deadline then
      emu.print_error("helpers.watchdog: timeout, exiting MAME")
      manager.machine:exit()
    end
  end)
end

local function shutdown()
  manager.machine:exit()
end

return {
  find_field = find_field,
  tap = tap,
  type_line = type_line,
  soft_reboot = soft_reboot,
  dump_memory = dump_memory,
  dump_vram = dump_vram,
  screenshot = screenshot,
  watchdog = watchdog,
  shutdown = shutdown,
}
