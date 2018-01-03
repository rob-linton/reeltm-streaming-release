//
// Created by rob on 18/12/17.
//

#ifndef REELTM_AGENT_LUA_H
#define REELTM_AGENT_LUA_H

#include "agent_include.h"

namespace reeltm_agent {

    class lua {

    public:
        lua();
        ~lua();

	    // hello world examples
        int static test(lua_State* state);
        int static howdy(lua_State* state);

	    // inbuilt tests
        int static test_locks(lua_State* state);
        int static test_sharedlocks(lua_State* state);
        int static test_sharedmemory(lua_State* state);
        int static test_list(lua_State* state);
        int static test_storage(lua_State* state);
        int static test_storagepool(lua_State* state);
	    int static test_table(lua_State* state);

	    int static test_machine(lua_State* state);

	    //
	    // packet functions
	    //

	    // send some data
	    int static send_numeric_64(lua_State* state);
	    int static send_numeric_32(lua_State* state);
	    int static send_numeric_16(lua_State* state);
	    int static send_numeric_8(lua_State* state);

	    int static send_string(lua_State* state);

	    int static flush(lua_State* state);

	    // cleanup
	    int static cleanup(lua_State* state);


	    // misc functions
        std::vector<std::string> static get_lua_tokens(lua_State* state);

	    // test functions
	    int static start_test(lua_State* state);
	    int static show_test(lua_State* state);

    };
}

#endif //REELTM_AGENT_LUA_H
