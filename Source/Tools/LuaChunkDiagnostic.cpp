// Read-only diagnostic: deserialize Lua chunks without executing their code.
#include "../=LuaPlus/src/LuaPlus/src/lua.h"
#include "../=LuaPlus/src/LuaPlus/src/lauxlib.h"
#include <stdio.h>
#include <vector>

static int collect(lua_State*, const void* data, size_t size, void* context)
{
    std::vector<char>& bytes = *static_cast<std::vector<char>*>(context);
    const char* first = static_cast<const char*>(data);
    bytes.insert(bytes.end(), first, first + size);
    return 0;
}

static int nativeChecks()
{
    lua_State* state = luaL_newstate();
    if (!state) return 2;
    std::vector<char> bytes;
    int failed = luaL_loadstring(state, "return 'native x64', function() return 42 end");
    if (!failed) failed = lua_dump(state, collect, &bytes, 0, '=');
    lua_settop(state, 0);
    if (!failed && (bytes.size() < 12 || bytes[8] != 8)) failed = 1;
    if (!failed) failed = luaL_loadbuffer(state, &bytes[0], bytes.size(), "native-x64-roundtrip");
    printf("Native x64 chunk roundtrip: %s\n", failed ? "FAILED" : "OK (not executed)");
    lua_settop(state, 0);
    if (!failed) {
        bytes[8] = 3;
        if (luaL_loadbuffer(state, &bytes[0], bytes.size(), "invalid-width") == 0) failed = 1;
        lua_settop(state, 0);
        bytes[8] = 8;
        bytes[7] = 8;
        if (luaL_loadbuffer(state, &bytes[0], bytes.size(), "invalid-int-width") == 0) failed = 1;
        lua_settop(state, 0);
        bytes[7] = 4;
        if (luaL_loadbuffer(state, &bytes[0], 12, "truncated-chunk") == 0) failed = 1;
        printf("Incompatible/truncated chunk rejection: %s\n", failed ? "FAILED" : "OK");
    }
    lua_close(state);
    return failed != 0;
}

int main(int argc, char** argv)
{
    int failed = argc == 1 ? nativeChecks() : 0;
    for (int i = 1; i < argc; ++i) {
        lua_State* state = luaL_newstate();
        if (!state) return 2;
        int result = luaL_loadfile(state, argv[i]);
        printf("%s: %s\n", argv[i], result ? lua_tostring(state, -1) : "LOAD OK (not executed)");
        failed |= result != 0;
        lua_close(state);
    }
    return failed;
}
