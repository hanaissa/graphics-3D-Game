#include "engine/Application.h"
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    bool windowed = false, smokeTest = false, lightingAudit = false;
    for (int i = 1; i < argc; ++i) {
        std::string option = argv[i];
        if (option == "--windowed") windowed = true;
        else if (option == "--smoke-test") smokeTest = true;
        else if (option == "--lighting-audit") lightingAudit = true;
        else {
            std::cout << "Usage: StrangerThings [--windowed] [--smoke-test] [--lighting-audit]\n";
            return 1;
        }
    }
    stranger_things::Application application;
    return application.run(windowed, smokeTest, lightingAudit);
}
