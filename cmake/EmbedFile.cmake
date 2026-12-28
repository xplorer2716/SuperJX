# Writes a C++ source file that holds the bytes of INPUT, given by superjx::jx10::SYMBOL() (DEC-PRM-002).
# Use: cmake -DINPUT=<file> -DOUTPUT=<source> -DSYMBOL=<function> -P EmbedFile.cmake
file(READ "${INPUT}" bytes HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
get_filename_component(name "${INPUT}" NAME)
file(WRITE "${OUTPUT}" "// Made from ${name} by EmbedFile.cmake (DEC-PRM-002). Do not edit.
#include \"jx10/EmbeddedDescriptions.hpp\"

namespace superjx::jx10
{

static const unsigned char bytes[] = {${bytes}};

std::string_view ${SYMBOL}() noexcept
{
    return {reinterpret_cast<const char*>(bytes), sizeof(bytes)};
}

} // namespace superjx::jx10
")
