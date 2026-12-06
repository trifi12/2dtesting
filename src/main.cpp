#include "Game.h"

#include <exception>
#include <filesystem>
#include <fstream>

#ifdef _WIN32
#include <windows.h>
#endif

int main(int argc, char* argv[]) {
    try {
#ifdef _WIN32
        char exePath[MAX_PATH]{};
        if (GetModuleFileNameA(nullptr, exePath, MAX_PATH) > 0) {
            std::filesystem::current_path(std::filesystem::path(exePath).parent_path());
        }
#else
        if (argc > 0 && argv[0] != nullptr) {
            auto p = std::filesystem::path(argv[0]).parent_path();
            if (!p.empty()) std::filesystem::current_path(p);
        }
#endif
        (void)argc;
        (void)argv;

        pk::Game game;
        game.run();
    } catch (const std::exception& ex) {
        std::ofstream err("crash_log.txt");
        err << "Unhandled exception: " << ex.what() << '\n';
        return 1;
    } catch (...) {
        std::ofstream err("crash_log.txt");
        err << "Unknown unhandled exception\n";
        return 1;
    }
    return 0;
}
