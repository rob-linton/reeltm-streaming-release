------------------------------------------------------------------------------------------------------------------------
-- hello world
------------------------------------------------------------------------------------------------------------------------
io.write(string.format("Using Lua Version %s\n", _VERSION))
io.write("\n")

--[[
io.write("Calling test() ...\n")
local value = test()
io.write("\n")

io.write("Calling howdy() ...\n")
value = howdy("First", "Second", 112233)
io.write(string.format("howdy() returned: %s\n", tostring(value)))
--]]

------------------------------------------------------------------------------------------------------------------------
-- calling tests
io.write("Calling tests ...\n")
local value = reeltm_test_machine()
--value = test_locks()
--value = test_sharedlocks("reeltm_lock")
--value = test_sharedmemory("reeltm_memory", "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA")
--value = test_list("reeltm_list", "10000")
--value = test_storage("reeltm_storage", "10000")
--value = test_storagepool("reeltm_storagepool", "1000000", "1000", "0", "0")
--value = test_table("reeltm_table", "1000000", "1000000", "100", "12345", "AAAAA", "0")


--io.write(string.format("start_test() returned: %s\n", tostring(tick)))
------------------------------------------------------------------------------------------------------------------------
--[[
-- send a 64 value
local tick = reeltm_start_test("STARTING INT64 TEST")
for i=1, 1000000 do
    local value = reeltm_send_string("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA", 1, "127.0.0.1", "20000", 24)
    local value = reeltm_send_string("BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB", 2, "127.0.0.1", "20000", 24)
    local value = reeltm_send_string("CCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCCC", 3, "127.0.0.1", "20000", 24)
    local value = reeltm_send_string("DDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDD", 4, "127.0.0.1", "20000", 24)
    local value = reeltm_send_string("EEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEEE", 5, "127.0.0.1", "20000", 24)
    local value = reeltm_send_string("FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF", 6, "127.0.0.1", "20000", 24)
    local value = reeltm_send_numeric_64(12, 7, "127.0.0.1", "20000", 24)
end
local value = reeltm_show_test("FINISHED IN", tick, "ms")

reeltm_flush("127.0.0.1", "20000")
reeltm_cleanup()

do return end
]]
-----------------------------------------------------------------------------------------------------------------------
-- send a 64 value
local tick = reeltm_start_test("STARTING INT64 TEST")
for i=1, 1000 do
    -- data, tag, host, port, frame_rate
    -- only one piece of data per tag per frame
    local value = reeltm_send_numeric_64(12, i, "127.0.0.1", "20000", 48)
end
local value = reeltm_show_test("FINISHED IN", tick, "ms")
------------------------------------------------------------------------------------------------------------------------
-- send a 32 value
local tick = reeltm_start_test("STARTING INT32 TEST")
for i=1, 1000 do
    local value = reeltm_send_numeric_32(12, i, "127.0.0.1", "20000", 48)
end
local value = reeltm_show_test("FINISHED IN", tick, "ms")
------------------------------------------------------------------------------------------------------------------------
-- send a 16 value
local tick = reeltm_start_test("STARTING INT16 TEST")
for i=1, 1000 do
    local value = reeltm_send_numeric_16(12, i, "127.0.0.1", "20000", 48)
end
local value = reeltm_show_test("FINISHED IN", tick, "ms")
------------------------------------------------------------------------------------------------------------------------
-- send a 8 value
local tick = reeltm_start_test("STARTING INT8 TEST")
for i=1, 1000 do
    local value = reeltm_send_numeric_8(12, i, "127.0.0.1", "20000", 48)
end
local value = reeltm_show_test("FINISHED IN", tick, "ms")
-----------------------------------------------------------------------------------------------------------------------
-- send a string
local tick = reeltm_start_test("STARTING STRING TEST")
for i=1, 1000 do
    local value = reeltm_send_string("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABBBBBBBBBBBAAAAAA", i, "127.0.0.1", "20000", 48)
end
local value = reeltm_show_test("FINISHED IN", tick, "ms")
------------------------------------------------------------------------------------------------------------------------
-- flush any remaining data
reeltm_flush("127.0.0.1", "20000")
------------------------------------------------------------------------------------------------------------------------
-- now cleanup
reeltm_cleanup()
------------------------------------------------------------------------------------------------------------------------

