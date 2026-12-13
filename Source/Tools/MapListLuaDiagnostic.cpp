// Executes only the supplied map-list data in an isolated state with no libraries.
#include "../=LuaPlus/src/LuaPlus/src/lua.h"
#include "../=LuaPlus/src/LuaPlus/src/lauxlib.h"
#include <stdio.h>

int main(int argc, char** argv)
{
    int failed = 0;
    for (int i = 1; i < argc; ++i) {
        lua_State* state = luaL_newstate();
        int result = luaL_loadfile(state, argv[i]);
        if (!result) result = lua_pcall(state, 0, 0, 0);
        if (result) {
            printf("%s: ERROR %s\n", argv[i], lua_tostring(state, -1));
            failed = 1;
        } else {
            lua_getglobal(state, "VERSION");
            int version = 0;
            if (lua_istable(state, -1)) {
                lua_rawgeti(state, -1, 1);
                version = (int)lua_tointeger(state, -1);
            }
            lua_settop(state, 0);
            lua_getglobal(state, "maplist");
            int count = lua_istable(state, -1) ? (int)lua_objlen(state, -1) : 0;
            int hasStart = 0;
            for (int n = 1; n <= count; ++n) {
                lua_rawgeti(state, -1, n);
                lua_getfield(state, -1, "wMID");
                int mid = (int)lua_tointeger(state, -1);
                lua_pop(state, 1);
                lua_getfield(state, -1, "wSID");
                int sid = (int)lua_tointeger(state, -1);
                lua_pop(state, 1);
                if (mid == 2 && sid == 0) hasStart = 1;
                lua_pop(state, 1);
            }
            printf("%s: VERSION=%d maps=%d start2/0=%s\n", argv[i], version, count, hasStart ? "YES" : "NO");
            if (version != 256 || count != 189 || !hasStart) failed = 1;
        }
        lua_close(state);
    }
    return failed;
}
