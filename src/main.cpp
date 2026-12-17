#include "SandboxApp.h"

#include <cstdio>

int main(int argc, char **argv)
{
    // Engine options (--screenshot <path>, --frames N, --fixed-dt) can come
    // before or after the app's own arguments
    Sald::ApplicationOptions options = Sald::ApplicationOptions::FromCommandLine(argc, argv);
    if (!options.Error.empty())
    {
        std::fprintf(stderr, "sald-sandbox3d: %s\n", options.Error.c_str());
        return 2;
    }

    // `sald-sandbox3d demo` shows the lighting demo even when a town model exists
    bool forceDemo = options.HasPositional("demo");

    // On the stack so ~Application runs: it frees the layers and GL resources
    // and terminates GLFW
    SandboxApp sandboxApp(forceDemo, options);
    return sandboxApp.Run();
}
