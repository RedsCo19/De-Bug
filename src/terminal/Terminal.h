#ifndef TERMINAL_H
#define TERMINAL_H

#include "raylib.h"
#include <algorithm>

class Terminal {
protected:
    Font terminalFont;

public:
    //the terminal is laid out for 1000x700 and scaled to fit the window
    static float uiScale() {
        return std::max(0.1f, std::min(GetScreenWidth() / 1000.0f, GetScreenHeight() / 700.0f));
    }
    //window size in layout units, never smaller than 1000x700
    static float layoutWidth()  { return GetScreenWidth() / uiScale(); }
    static float layoutHeight() { return GetScreenHeight() / uiScale(); }
protected:
    //both editors draw and click this, bottom right of the window
    static Rectangle saveButtonRect() {
        return { layoutWidth() - 180, layoutHeight() - 80, 120, 40 };
    }
public:
    virtual ~Terminal() = default;
    virtual void update() = 0;
    virtual void draw() = 0;
    virtual bool isFinished() const = 0;
};

#endif