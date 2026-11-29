#ifndef WATCHY_JSON_H
#define WATCHY_JSON_H

#include <Watchy.h>
#include "Px437_IBM_BIOS5pt7b.h"

class WatchyJSON : public Watchy{
    using Watchy::Watchy;
    public:
        void drawWatchFace();
    private:
        void printLine(int line, const char *text);
        void printKeyValue(int line, const char *indent, const char *key,
                           const String &value, bool quoted, bool trailingComma);
        const char *activityName();
        void chimeHourMorse();
        void morsePulse(uint16_t ms);
};

#endif
