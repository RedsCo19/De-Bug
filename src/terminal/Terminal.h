#ifndef TERMINAL_H
#define TERMINAL_H

#include "raylib.h"

class Terminal {
protected:
    Font terminalFont;

    //both editors draw and click this, bottom right of the window
    static Rectangle saveButtonRect() {
        return { GetScreenWidth() - 180.0f, GetScreenHeight() - 80.0f, 120, 40 };
    }
public:
    virtual ~Terminal() = default;
    virtual void update() = 0;
    virtual void draw() = 0;
    virtual bool isFinished() const = 0;
};

#endif