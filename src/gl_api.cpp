#include "gl_api.h"
#include <cstdio>

#define X(ret, name, args) ret(APIENTRY* name) args = nullptr;
GL_FUNCTIONS(X)
#undef X

bool loadGL() {
    bool ok = true;
#define X(ret, name, args) \
    name = reinterpret_cast<ret(APIENTRY*) args>(wglGetProcAddress(#name)); \
    if (!name) { std::fprintf(stderr, "missing GL function %s\n", #name); ok = false; }
    GL_FUNCTIONS(X)
#undef X
    return ok;
}
