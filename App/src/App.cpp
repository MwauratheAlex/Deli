#include "Engine/Core/Application.h"
#include "Engine/Core/EntryPoint.h"

namespace Deli
{
class App: public Application
{
public:
    App(const ApplicationSpec& spec)
        : Application(spec)
    {}
};

Application* CreateApplication(ApplicationCmdLineArgs args)
{
    ApplicationSpec spec;
    spec.Name = "Deli";
    spec.CmdLineArgs = args;

    return new App(spec);
}
}  // namespace Deli
