#include "engine/Application.h"
#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    bool windowed = false;
    for (int i = 1; i < argc; ++i) {
        std::string option = argv[i];
        if (option == "--windowed") windowed = true;
        else {
            std::cout << "Usage: StrangerThings [--windowed]\n";
            return 1;
        }
    }
    stranger_things::Application application;
    return application.run(windowed);
}
