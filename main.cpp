#include <cstdlib>
#include <winrt/base.h>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "LoggingTests.h"
#include "GameFacade.h"
#include "GameMediator.h"
#include "InputParser.h"
#include "TerrainTypes.h"

static int failedChecks = 0;

void check(bool condition, const char* name) {
    if (condition) std::cout << "[OK]   " << name << "\n";
    else {
        std::cout << "[FAIL] " << name << "\n";
        ++failedChecks;
    }
}

static void runMapChecks() {
    std::ostringstream output;
    GameFacade game(output);
    const auto first = game.getMediator();
    const auto second = first;
    check(first.get() == second.get(), "копирование shared_ptr даёт ссылку на того же посредника");

    const Position cell{ 1, 1 };
    GameMap original(4, 4);
    original.setTerrain(cell, std::make_unique<Forest>());

    GameMap copy = original;
    copy.setTerrain(cell, std::make_unique<Mountains>());
    check(original.getTerrain(cell).getSymbol() == 'f' && copy.getTerrain(cell).getSymbol() == '^',
        "копия карты независима от оригинала");

    GameMap assigned(2, 2);
    assigned = original;
    const bool copied = assigned.getWidth() == 4 && assigned.getTerrain(cell).getSymbol() == 'f';
    assigned.setTerrain(cell, std::make_unique<Swamp>());
    check(copied && original.getTerrain(cell).getSymbol() == 'f' && assigned.getTerrain(cell).getSymbol() == '~',
        "после присваивания карты изменение клетки не затрагивает оригинал");
}

static void runInteractive() {
    GameFacade game(std::cout);
    std::cout << "\n Интерактивный режим \n"
        << "help - список команд, exit - выход\n";
    game.processInput("stats map");
    std::string line;
    while (true) {
        std::cout << "\n> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        const std::string word = InputParser::firstWord(line);
        if (word == "exit" || word == "quit") break;
        game.processInput(line);
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    // --demo: только проверки и сценарии, --play: сразу интерактивный режим
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        winrt::init_apartment();
        if (mode != "--play") {
            runLoggingTests();
            runMapChecks();
            std::cout << "\nПроверок не пройдено: " << failedChecks << "\n";
            if (failedChecks == 0) std::cout << "Все проверки пройдены.\n";
        }
        if (mode != "--demo") runInteractive();
    }
    catch (const std::exception& ex) {
        std::cerr << "[FATAL] " << ex.what() << "\n";
        return EXIT_FAILURE;
    }
    return failedChecks == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
