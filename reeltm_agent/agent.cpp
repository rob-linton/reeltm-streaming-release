#include "agent/agent.h"

// ---------------------------------------------------------------------------------------------------------------------
// Print error to std out
// ---------------------------------------------------------------------------------------------------------------------
void print_error(lua_State* state) {
    // The error message is on top of the stack.
    // Fetch it, print it and then pop it off the stack.
    const char* message = lua_tostring(state, -1);
    puts(message);
    lua_pop(state, 1);
}
// ---------------------------------------------------------------------------------------------------------------------
// execute the program
// ---------------------------------------------------------------------------------------------------------------------
void execute(const char* filename)
{
    lua_State *state = luaL_newstate();

    // ---------------------------------------------------------
    // make these internal calls available to lua
    // ---------------------------------------------------------
    lua_register(state, "reeltm_test", reeltm_agent::lua::test);
    lua_register(state, "reeltm_howdy", reeltm_agent::lua::howdy);
    lua_register(state, "reeltm_test_locks", reeltm_agent::lua::test_locks);
    lua_register(state, "reeltm_test_sharedlocks", reeltm_agent::lua::test_sharedlocks);
    lua_register(state, "reeltm_test_sharedmemory", reeltm_agent::lua::test_sharedmemory);
    lua_register(state, "reeltm_test_list", reeltm_agent::lua::test_list);
    lua_register(state, "reeltm_test_storage", reeltm_agent::lua::test_storage);
	lua_register(state, "reeltm_test_storagepool", reeltm_agent::lua::test_storagepool);
	lua_register(state, "reeltm_test_table", reeltm_agent::lua::test_table);

    lua_register(state, "reeltm_test_machine", reeltm_agent::lua::test_machine);

    // some test functions
    lua_register(state, "reeltm_start_test", reeltm_agent::lua::start_test);
    lua_register(state, "reeltm_show_test", reeltm_agent::lua::show_test);

    // send some data
    lua_register(state, "reeltm_send_numeric_64", reeltm_agent::lua::send_numeric_64);
    lua_register(state, "reeltm_send_numeric_32", reeltm_agent::lua::send_numeric_32);
    lua_register(state, "reeltm_send_numeric_16", reeltm_agent::lua::send_numeric_16);
    lua_register(state, "reeltm_send_numeric_8",  reeltm_agent::lua::send_numeric_8);
	lua_register(state, "reeltm_send_string",  reeltm_agent::lua::send_string);

    lua_register(state, "reeltm_flush",  reeltm_agent::lua::flush);

    // cleanup
    lua_register(state, "reeltm_cleanup", reeltm_agent::lua::cleanup);

    // ---------------------------------------------------------

    // Make standard libraries available in the Lua object
    luaL_openlibs(state);

    int result;

    // Load the program; this supports both source code and bytecode files.
    result = luaL_loadfile(state, filename);

    if ( result != LUA_OK ) {
        print_error(state);
        return;
    }

    // Finally, execute the program by calling into it.
    // Change the arguments if you're not running vanilla Lua code.

    result = lua_pcall(state, 0, LUA_MULTRET, 0);

    if ( result != LUA_OK ) {
        print_error(state);
        return;
    }
}
// ---------------------------------------------------------------------------------------------------------------------
// mainline
// ---------------------------------------------------------------------------------------------------------------------
int main(int argc, char** argv)
{
    if ( argc <= 3 ) {
        //std::cout << "||--||\n";
        std::cout << "\nreeltm agent v1.0\n";
        std::cout << "(The fastest agent in the west ;-)\n\n";
        std::cout << "Loads and executes Lua programs and sends the output to a reeltm server\n";
        std::cout << "Usage:\n";
        std::cout << "  reeltm lua target_ip target_port [shared]\n";
        std::cout << "\n";
        std::cout << "  where:\n";
        std::cout << "         lua          = location of the lua program\n";
        std::cout << "         target_ip    = target host of the reeltm server\n";
        std::cout << "         target_port  = target port of the reeltm server\n";
        std::cout << "         shared       = shared memory location to cache data (optional, defaults to reeltm)\n";
        std::cout << "\n";
        std::cout << "  example:\n";
        std::cout << "         reeltm hello.lua 10.0.0.1 20000\n\n";


        return 1;
    }

    // Execute the lua program
    execute(argv[1]);

    /*
    // now send the data
    std::string host = argv[2];
    std::string s_port = argv[3];

    int port = std::atoi(s_port.c_str());

    reeltm_core::comms *comms = new reeltm_core::comms(host.c_str(), port);

    comms->send("1234");
    */

    return 0;
}
// ---------------------------------------------------------------------------------------------------------------------