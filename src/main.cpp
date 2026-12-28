#include <Arduino.h>

#include "app/App.h"
#include "debug/HausDebug.h"

static App app;

void setup()
{
    DEBUG_BEGIN();
    app.begin();
}

void loop()
{
    app.loop();
}
