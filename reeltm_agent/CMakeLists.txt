cmake_minimum_required(VERSION 3.9)
project(reeltm_agent)

set(CMAKE_CXX_STANDARD 11)

add_executable(reeltm agent.cpp core/comms.cpp core/comms.h agent/lua.cpp agent/lua.h core/core_include.h core/core.h core/lock.cpp core/lock.h core/malloc.cpp core/malloc.h core/shared_memory.cpp core/shared_memory.h core/misc.cpp core/misc.h simple/simple_include.h simple/simple.h simple/storage.cpp simple/storage.h simple/list.cpp simple/list.h agent/agent_include.h agent/agent.h agent/lua.h complex/complex_include.h complex/complex.h complex/storage_pool.cpp complex/storage_pool.h test/testcase.cpp test/testcase.h test/test.h complex/table.cpp complex/table.h test/testcase.h test/test_include.h level1/level1_include.h level1/level1.h level1/packet.cpp level1/packet.h core/timer.cpp core/timer.h)
target_link_libraries(reeltm lua5.3 pthread rt)


add_executable(reeltm_server server.cpp core/comms.cpp core/comms.h core/core_include.h core/core.h server/UDP_Thread.cpp server/UDP_Thread.h core/lock.cpp core/lock.h core/malloc.cpp core/malloc.h core/shared_memory.cpp core/shared_memory.h core/misc.cpp core/misc.h simple/simple_include.h simple/simple.h simple/storage.cpp simple/storage.h simple/list.cpp simple/list.h server/server.h server/server_include.h complex/complex_include.h complex/complex.h complex/storage_pool.cpp complex/storage_pool.h complex/table.cpp complex/table.h level1/level1_include.h level1/level1.h level1/packet.cpp level1/packet.h core/timer.cpp core/timer.h)
target_link_libraries(reeltm_server pthread rt)