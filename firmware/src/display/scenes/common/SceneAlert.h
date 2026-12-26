#pragma once
#include "../../IScene.h"

class TftDriver;

class SceneAlert : public IScene {
public:
    SceneAlert();
    void init(TftDriver* tftDriver);
    void enter() override;
    void update() override;
    void exit() override;

    void setErrorMessage(const String& msg);

private:
    TftDriver* _tftDriver;
    String _errorMsg;
};
