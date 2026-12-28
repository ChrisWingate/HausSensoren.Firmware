#pragma once

struct PresenceReading
{
    bool valid = false;
    bool detected = false;
};

class PresenceSensor
{
public:
    bool begin();
    bool read(PresenceReading& reading);
};
