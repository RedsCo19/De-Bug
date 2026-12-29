// Tests for the puzzle logic (no raylib needed).
// Run from the repo root so the asset paths resolve:
//   ./build/puzzle_tests
#include "CommandParser.h"
#include "GameState.h"
#include "PuzzleLoader.h"
#include "terminal/PuzzleFile.h"

#include <iostream>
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

static bool hasLine(const CommandResult& r, const std::string& text) {
    for (const auto& l : r.lines)
        if (l.find(text) != std::string::npos) return true;
    return false;
}

static GameState loadGame() {
    GameState gs;
    PuzzleLoader::loadAll(gs, "src/assets/puzzles", "src/assets/commands.txt");
    return gs;
}

// Puts the puzzle's own stored answer in, the way the editors' sync does.
static void enterCorrectAnswer(PuzzleState& ps) {
    if (ps.type == PuzzleType::Typing) {
        ps.playerCode = ps.correctCode;
        return;
    }
    for (size_t i = 0; i < ps.dropdowns.size() && i < ps.correctSequence.size(); i++) {
        Dropdown& d = ps.dropdowns[i];
        for (size_t j = 0; j < d.options.size(); j++)
            if (d.options[j] == ps.correctSequence[i]) d.selectedIndex = (int)j;
    }
}

// main.cpp looks rooms up as "challenge" + level, levels 1..5.
static void test_all_levels_load() {
    GameState gs = loadGame();
    for (int n = 1; n <= 5; n++) {
        std::string id = "challenge" + std::to_string(n);
        Room* room = gs.rooms.count(id) ? &gs.rooms[id] : nullptr;
        CHECK(room != nullptr);
        if (room) CHECK(room->puzzle.status == PuzzleStatus::Locked);
    }
}

// Every puzzle must be solvable with its own answer, and solving unlocks the door.
static void test_every_puzzle_solvable() {
    GameState gs = loadGame();
    for (auto& [id, room] : gs.rooms) {
        gs.activeRoomId = id;
        room.puzzle.status = PuzzleStatus::Active;
        enterCorrectAnswer(room.puzzle);
        if (room.puzzle.type == PuzzleType::Dropdown)
            CHECK(room.puzzle.allDropdownsSelected());

        CommandParser parser(gs);
        CommandResult r = parser.submit("run");
        if (!r.solved) std::cerr << "  not solvable: " << id << "\n";
        CHECK(r.solved);
        CHECK(hasLine(r, "Correct. The door is now unlocked."));
        CHECK(room.doorUnlocked);
        CHECK(room.puzzle.status == PuzzleStatus::Solved);
    }
}

static void test_wrong_answer_keeps_door_locked() {
    GameState gs = loadGame();
    for (auto& [id, room] : gs.rooms) {
        gs.activeRoomId = id;
        room.puzzle.status = PuzzleStatus::Active;
        if (room.puzzle.type == PuzzleType::Typing) {
            room.puzzle.playerCode = "definitely wrong";
        } else {
            enterCorrectAnswer(room.puzzle);
            Dropdown& d = room.puzzle.dropdowns[0];
            d.selectedIndex = (d.selectedIndex + 1) % (int)d.options.size();
        }
        CommandParser parser(gs);
        CommandResult r = parser.submit("run");
        CHECK(!r.solved);
        CHECK(hasLine(r, "Output is incorrect. Try again."));
        CHECK(!room.doorUnlocked);
        CHECK(room.puzzle.status == PuzzleStatus::Active);
    }
}

// Typing answers ignore case and extra whitespace.
static void test_typing_is_forgiving() {
    GameState gs;
    Room& room = gs.rooms["t"];
    room.puzzle.type = PuzzleType::Typing;
    room.puzzle.status = PuzzleStatus::Active;
    room.puzzle.correctCode = "print(a + b)";
    room.puzzle.playerCode = "  PRINT(a   +  b)  ";
    gs.activeRoomId = "t";

    CommandParser parser(gs);
    CHECK(parser.submit("run").solved);
}

static void test_dropdown_needs_every_slot() {
    GameState gs = loadGame();
    std::string id;
    for (auto& [rid, room] : gs.rooms)
        if (room.puzzle.type == PuzzleType::Dropdown) { id = rid; break; }
    CHECK(!id.empty());
    if (id.empty()) return;

    gs.activeRoomId = id;
    gs.rooms[id].puzzle.status = PuzzleStatus::Active;
    CommandParser parser(gs);
    CommandResult r = parser.submit("run");
    CHECK(!r.solved);
    CHECK(hasLine(r, "Select an option"));
}

// A solved puzzle answers "already solved" instead of re-checking.
// (ComputerTerminal::open keeps Solved; that class needs raylib, so this
// covers the parser half of the reopen behaviour.)
static void test_solved_puzzle_stays_solved() {
    GameState gs = loadGame();
    gs.activeRoomId = "challenge1";
    Room& room = gs.rooms["challenge1"];
    room.puzzle.status = PuzzleStatus::Active;
    enterCorrectAnswer(room.puzzle);
    CommandParser parser(gs);
    CHECK(parser.submit("run").solved);

    room.puzzle.dropdowns[0].selectedIndex = -1;  // player fiddles after solving
    CommandResult again = parser.submit("run");
    CHECK(hasLine(again, "already solved"));
    CHECK(room.doorUnlocked);
    CHECK(room.puzzle.status == PuzzleStatus::Solved);
}

// Reopening the computer rebuilds blank files; syncing one must not wipe the answer.
static void test_blank_file_keeps_solved_answer() {
    PuzzleState ps;
    ps.type = PuzzleType::Typing;
    ps.playerCode = "answer";
    PuzzleFile blank = PuzzleFile::fromPuzzleState(ps, "door.py");

    ps.status = PuzzleStatus::Solved;
    blank.syncToPuzzleState(ps);
    CHECK(ps.playerCode == "answer");

    ps.status = PuzzleStatus::Active;
    blank.syncToPuzzleState(ps);
    CHECK(ps.playerCode.empty());
}

static void test_locked_and_missing_room() {
    GameState gs = loadGame();
    CommandParser parser(gs);

    gs.activeRoomId = "challenge1";  // loaded rooms start Locked
    CHECK(hasLine(parser.submit("run"), "locked"));

    gs.activeRoomId = "nope";
    CHECK(hasLine(parser.submit("run"), "no active room"));
}

static void test_basic_commands() {
    GameState gs = loadGame();
    gs.activeRoomId = "challenge1";
    CommandParser parser(gs);
    CHECK(parser.submit("  EXIT ").exit);
    CHECK(parser.submit("clear").clear);
    CHECK(!parser.submit("hint").lines.empty());
    CHECK(!parser.submit("help").lines.empty());
    CHECK(!parser.submit("dance").solved);
    CHECK(parser.submit("").lines.empty());
}

int main() {
    test_all_levels_load();
    test_every_puzzle_solvable();
    test_wrong_answer_keeps_door_locked();
    test_typing_is_forgiving();
    test_dropdown_needs_every_slot();
    test_solved_puzzle_stays_solved();
    test_blank_file_keeps_solved_answer();
    test_locked_and_missing_room();
    test_basic_commands();

    if (failures) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "All puzzle tests passed\n";
    return 0;
}
