// A header that compiles only after <string>: what build.header_self_contained must refuse.
#pragma once
inline std::string greeting() { return "hello"; }
