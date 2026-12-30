#include "headers/ComputerTerminal.h"

#include "headers/PuzzleLoader.h"
#include "headers/PuzzleType.h"
#include "terminal/Dropdwn.h"
#include "terminal/Typing.h"

#include "raylib.h"

ComputerTerminal::ComputerTerminal()
    : openFlag(false),
    terminalFont(LoadFont("src/assets/fonts/terminal.ttf")) {
    SetTextureFilter(terminalFont.texture, TEXTURE_FILTER_BILINEAR); //keeps scaled text readable
    PuzzleLoader::loadAll(gameState, "src/assets/puzzles", "src/assets/commands.txt");
    computerSound = LoadSound("src/assets/sounds/computer.mp3");
    typingSounds[0] = LoadSound("src/assets/sounds/type1.mp3");
    typingSounds[1] = LoadSound("src/assets/sounds/type2.mp3");
    typingSounds[2] = LoadSound("src/assets/sounds/type3.mp3");
    typingSounds[3] = LoadSound("src/assets/sounds/type4.mp3");
}

void ComputerTerminal::rebuildPuzzleFiles() {
    puzzleFiles.clear();

    Room* room = gameState.currentRoom();
    if (!room) return;

    for (const auto& filename : room->puzzle.filenames) {
        puzzleFiles.push_back(PuzzleFile::fromPuzzleState(room->puzzle, filename));
    }
}

void ComputerTerminal::open(const std::string& roomId) {
    PlaySound(computerSound);
    openFlag = true;

    //same computer as last time: keep its files and history
    if (commandPrompt && gameState.activeRoomId == roomId) return;

    gameState.activeRoomId = roomId;
    // gameState.player.currentRoomId = roomId;

    Room* room = gameState.currentRoom();
    if (room && room->puzzle.status != PuzzleStatus::Solved) {
        room->puzzle.status = PuzzleStatus::Active;
    }

    rebuildPuzzleFiles();

    parser = std::make_unique<CommandParser>(gameState);
    commandPrompt = std::make_unique<CommandPrompt>(*parser, &puzzleFiles, terminalFont, *this);
    activeEditor.reset();
}



bool ComputerTerminal::isOpen() const {
    return openFlag;
}

void ComputerTerminal::update() {
    if (!openFlag) return;

    if (IsKeyPressed(KEY_ESCAPE)) {
        close();
        return;
    }

    if (activeEditor) {
        SetMouseScale(1 / Terminal::uiScale(), 1 / Terminal::uiScale());
        activeEditor->update();
        SetMouseScale(1, 1);

        if (activeEditor->isFinished()) {
            Room* room = gameState.currentRoom();
            if (room) {
                for (auto& pf : puzzleFiles) {
                    pf.syncToPuzzleState(room->puzzle);
                }
            }

            activeEditor.reset();
        }

        return;
    }

    if (!commandPrompt) return;

    commandPrompt->update();

    // get the last result from commandPrompt somehow
        if (commandPrompt->wantsToExit()) {
            commandPrompt->clearExitRequest();
            close();
            return;
        }

    if (commandPrompt->wantsToOpenFile()) {
        std::string fname = commandPrompt->getRequestedOpenFile();
        commandPrompt->clearOpenRequest();

        for (auto& pf : puzzleFiles) {
            if (pf.name == fname) {
                if (pf.type == FileType::Dropdwn) {
                    activeEditor = std::make_unique<Dropdwn>(&pf, terminalFont, *this);
                } else {
                    activeEditor = std::make_unique<Typing>(&pf, terminalFont, *this);
                }
                break;
            }
        }
    }
}

void ComputerTerminal::draw() {
    if (!openFlag) return;

    //scale drawing and mouse together so clicks land on what is drawn
    float scale = Terminal::uiScale();
    BeginMode2D((Camera2D){ {0, 0}, {0, 0}, 0, scale });
    SetMouseScale(1 / scale, 1 / scale);

    if (activeEditor) {
        activeEditor->draw();
    } else if (commandPrompt) {
        commandPrompt->draw();
    }

    SetMouseScale(1, 1);
    EndMode2D();
}

void ComputerTerminal::playTypingSound() {
    int index = GetRandomValue(0, 3);
    PlaySound(typingSounds[index]);
}

void ComputerTerminal::close() {
    StopSound(computerSound);
    activeEditor.reset();
    openFlag = false;
}