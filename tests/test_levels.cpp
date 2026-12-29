// Tests for the room file reader (links raylib for its types, opens no window).
// Run from the repo root so the asset paths resolve:
//   ./build/level_tests
#include "LevelLoader.h"

#include <iostream>
#include <sstream>
#include <string>

static int failures = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  "    \
                      << #cond << "\n";                                    \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// The loader reports bad lines only on std::cerr, so capture it during the load.
static bool loadCaptured(const std::string& path, LevelData& level, std::string& errors) {
    std::ostringstream captured;
    std::streambuf* old = std::cerr.rdbuf(captured.rdbuf());
    bool ok = loadLevelFile(path, level);
    std::cerr.rdbuf(old);
    errors = captured.str();
    return ok;
}

static void test_all_rooms_load_cleanly() {
    for (int n = 1; n <= 5; n++) {
        std::string path = "src/assets/rooms/room" + std::to_string(n) + ".txt";
        LevelData level;
        std::string errors;
        bool loaded = loadCaptured(path, level, errors);
        if (!errors.empty()) std::cerr << path << ":\n" << errors;
        CHECK(loaded);
        CHECK(!level.name.empty());
        CHECK(errors.empty());
        if (n == 3) CHECK(!level.bridgeBoxes.empty());
        if (n == 4) CHECK(!level.papers.empty());
    }
}

static void test_missing_file_fails() {
    LevelData level;
    std::string errors;
    CHECK(!loadCaptured("src/assets/rooms/no_such_room.txt", level, errors));
}

int main() {
    test_all_rooms_load_cleanly();
    test_missing_file_fails();

    if (failures) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "All level tests passed\n";
    return 0;
}
