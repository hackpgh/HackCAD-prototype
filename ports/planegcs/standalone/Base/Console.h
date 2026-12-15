// Stands in for FreeCAD's Base/Console.h. PlaneGCS writes its diagnosis there for FreeCAD's report view; HackCAD
// keeps no such log, so every message is dropped. HackCAD's own file, MIT.
#pragma once

namespace Base
{
class ConsoleSingleton
{
public:
    template<typename... Args>
    void log(const Args&... /*args*/)
    {}
    template<typename... Args>
    void warning(const Args&... /*args*/)
    {}
};

inline ConsoleSingleton& Console()
{
    static ConsoleSingleton console;
    return console;
}
}  // namespace Base
