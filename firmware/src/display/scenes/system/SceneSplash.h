#pragma once
#include "../../IScene.h"

class TftDriver;

class SceneSplash : public IScene {
public:
    SceneSplash();
    void enter() override;
    void update() override;
    void exit() override;

    static void initTft(TftDriver* tftDriver);
    static void printProgress(int percent, const char* statusMsg = nullptr);

private:
    static TftDriver* _tftDriver;
};
