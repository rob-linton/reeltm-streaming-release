//
// Created by rob on 18/12/17.
//

#include "lua.h"

namespace reeltm_agent {

    // ----------------------------------------------------------------------------------------------------------------
    lua::lua()  {

    };
    // ----------------------------------------------------------------------------------------------------------------
    lua::~lua() {

    };
    // ----------------------------------------------------------------------------------------------------------------
    int lua::test(lua_State* state) {
        std::cout << "Hello Test!\n";

        return 0;
    };
    // ----------------------------------------------------------------------------------------------------------------
    int lua::howdy(lua_State* state) {
        // The number of function arguments will be on top of the stack.
        int args = lua_gettop(state);

        printf("howdy() was called with %d arguments:\n", args);

        for ( int n=1; n<=args; ++n) {
            printf("  argument %d: '%s'\n", n, lua_tostring(state, n));
        }

        // Push the return value on top of the stack. NOTE: We haven't popped the
        // input arguments to our function. To be honest, I haven't checked if we
        // must, but at least in stack machines like the JVM, the stack will be
        // cleaned between each function call.

        lua_pushnumber(state, 123);

        // Let Lua know how many return values we've passed
        return 1;
    };
	// -----------------------------------------------------------------------------------------------------------------
	int lua::start_test(lua_State* state)
	{
		std::string msg = lua_tostring(state, 1);

		reeltm_core::misc *o_misc = new reeltm_core::misc();
		long tick = o_misc->get_millisecs_since_epoch();

		reeltm_core::misc::show_test_static(msg.c_str());

		lua_pushnumber(state, tick);

		return 1;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int lua::show_test(lua_State* state)
	{
		std::string msg = lua_tostring(state, 1);
		long tick = lua_tonumber(state, 2);
		std::string units = lua_tostring(state, 3);


		reeltm_core::misc *o_misc = new reeltm_core::misc();
		long tick_now = o_misc->get_millisecs_since_epoch();

		long tick_diff = tick_now - tick;

		reeltm_core::misc::show_test_static(msg.c_str(), tick_diff, units.c_str());


		return 0;
	};
    // -----------------------------------------------------------------------------------------------------------------
    int lua::test_locks(lua_State* state) {

        std::vector<std::string> tokens = get_lua_tokens(state);

        reeltm_core::misc *o_misc = new reeltm_core::misc();
        reeltm_test::testcase *o_test = new reeltm_test::testcase();

        int result = o_test->test_locks(tokens, o_misc);

        return 0;

    };
    // -----------------------------------------------------------------------------------------------------------------
    int lua::test_sharedlocks(lua_State* state) {

        std::vector<std::string> tokens = get_lua_tokens(state);

        reeltm_core::misc *o_misc = new reeltm_core::misc();
        reeltm_test::testcase *o_test = new reeltm_test::testcase();

        int result = o_test->test_sharedlocks(tokens, o_misc);

        return 0;

    };
    // -----------------------------------------------------------------------------------------------------------------
    int lua::test_sharedmemory(lua_State* state) {

        std::vector<std::string> tokens = get_lua_tokens(state);

        reeltm_core::misc *o_misc = new reeltm_core::misc();
	    reeltm_test::testcase *o_test = new reeltm_test::testcase();

        int result = o_test->test_sharedmemory(tokens, o_misc);

        return 0;
    };
    // -----------------------------------------------------------------------------------------------------------------
    int lua::test_list(lua_State* state) {

        std::vector<std::string> tokens = get_lua_tokens(state);

        reeltm_core::misc *o_misc = new reeltm_core::misc();
	    reeltm_test::testcase *o_test = new reeltm_test::testcase();

	    int result = o_test->test_list(tokens, o_misc);

	    return 0;
    };
    // -----------------------------------------------------------------------------------------------------------------
    int lua::test_storage(lua_State* state) {

        std::vector<std::string> tokens = get_lua_tokens(state);

        reeltm_core::misc *o_misc = new reeltm_core::misc();
	    reeltm_test::testcase *o_test = new reeltm_test::testcase();

		int result = o_test->test_storage(tokens, o_misc);

	    return 0;
    };
    // -----------------------------------------------------------------------------------------------------------------
    int lua::test_storagepool(lua_State* state) {

        std::vector<std::string> tokens = get_lua_tokens(state);

        reeltm_core::misc *o_misc = new reeltm_core::misc();
	    reeltm_test::testcase *o_test = new reeltm_test::testcase();

	    int result = o_test->test_storagepool(tokens, o_misc);

	    return 0;
    };
	// -----------------------------------------------------------------------------------------------------------------
	int lua::test_table(lua_State* state) {

		std::vector<std::string> tokens = get_lua_tokens(state);

		reeltm_core::misc *o_misc = new reeltm_core::misc();
		reeltm_test::testcase *o_test = new reeltm_test::testcase();

		int result = o_test->test_table(tokens, o_misc);

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int lua::test_machine(lua_State* state) {

		std::vector<std::string> tokens = get_lua_tokens(state);

		reeltm_core::misc *o_misc = new reeltm_core::misc();
		reeltm_test::testcase *o_test = new reeltm_test::testcase();

		int result = o_test->test_machine(tokens, o_misc);

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
    std::vector<std::string> lua::get_lua_tokens(lua_State* state) {

        int args = lua_gettop(state);

        std::vector<std::string> tokens;

		tokens.push_back("");
		tokens.push_back("");

        for (int i = 1; i <= args; i++)
        {
            std::string token = lua_tostring(state, i);

            tokens.push_back(token);
        }

        return tokens;
    };
	// -----------------------------------------------------------------------------------------------------------------
	int lua::send_numeric_64(lua_State* state)
	{
		long data = lua_tonumber(state, 1);
		int tag   = lua_tointeger(state,2);
		std::string host = lua_tostring(state, 3);
		std::string port = lua_tostring(state, 4);
		int frame_rate   = lua_tointeger(state,5);

		// create a packet object
		reeltm_level1::packet *packet = new reeltm_level1::packet();


		// and send the data
		packet->send_numeric_64(data, tag, host, port, frame_rate);

		delete packet;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int lua::send_numeric_32(lua_State* state)
	{
		long data = lua_tonumber(state, 1);
		int tag   = lua_tointeger(state,2);
		std::string host = lua_tostring(state, 3);
		std::string port = lua_tostring(state, 4);
		int frame_rate   = lua_tointeger(state,5);

		// create a packet object
		reeltm_level1::packet *packet = new reeltm_level1::packet();


		// and send the data
		packet->send_numeric_32(data, tag, host, port, frame_rate);

		delete packet;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int lua::send_numeric_16(lua_State* state)
	{
		long data = lua_tonumber(state, 1);
		int tag   = lua_tointeger(state,2);
		std::string host = lua_tostring(state, 3);
		std::string port = lua_tostring(state, 4);
		int frame_rate   = lua_tointeger(state,5);


		// create a packet object
		reeltm_level1::packet *packet = new reeltm_level1::packet();


		// and send the data
		packet->send_numeric_16(data, tag, host, port, frame_rate);

		delete packet;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int lua::send_numeric_8(lua_State* state)
	{
		long data = lua_tonumber(state, 1);
		int tag   = lua_tointeger(state,2);
		std::string host = lua_tostring(state, 3);
		std::string port = lua_tostring(state, 4);
		int frame_rate   = lua_tointeger(state,5);

		// create a packet object
		reeltm_level1::packet *packet = new reeltm_level1::packet();


		// and send the data
		packet->send_numeric_8(data, tag, host, port, frame_rate);

		delete packet;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int lua::send_string(lua_State* state)
	{
		std::string data = lua_tostring(state, 1);

		if (data.length() > 500)
		{
			throw "String must be <= 500 bytes";
		}

		int tag   = lua_tointeger(state,2);
		std::string host = lua_tostring(state, 3);
		std::string port = lua_tostring(state, 4);
		int frame_rate   = lua_tointeger(state,5);

		// create a packet object
		reeltm_level1::packet *packet = new reeltm_level1::packet();


		// and send the data
		packet->send_string(data, tag, host, port, frame_rate);

		delete packet;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int lua::flush(lua_State* state)
	{
		std::string host = lua_tostring(state, 1);
		std::string port = lua_tostring(state, 2);

		// create a packet object
		reeltm_level1::packet *packet = new reeltm_level1::packet();


		// and flush the data
		packet->flush_data(host, port);

		delete packet;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
	int lua::cleanup(lua_State* state)
	{
		// create a packet object
		reeltm_level1::packet *packet = new reeltm_level1::packet();

		// and send the data
		packet->cleanup();

		delete packet;

		return 0;
	};
	// -----------------------------------------------------------------------------------------------------------------
}