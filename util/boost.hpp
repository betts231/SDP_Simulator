#ifndef BOOST
#define BOOST

#include "FEHImages.h"
#include "FEHUtility.h"
#include "FEHKeyboard.h"

void updateboost1(float x, float y, float *t, std::vector<FEHImage> b) {
    if (TimeNow() - *t < 1.0) {
        b[0].Draw(x, y);
    }
    else if (TimeNow() - *t < 2.0) {
        b[1].Draw(x, y);
    }
    else if (TimeNow() - *t < 3.0) {
        b[2].Draw(x, y);
    }
    else if (TimeNow() - *t < 4.0) {
        b[3].Draw(x, y);
    }
    else if (TimeNow() - *t < 5.0) {
        b[4].Draw(x, y);
    }
    else if (TimeNow() - *t < 10000000000.0) {
        b[5].Draw(x, y);
        if (Keyboard.isPressed(KEY_SHIFT)) {
            *t = TimeNow();
        }
    }
}

void updateboost2(float x, float y, float *t, std::vector<FEHImage> b) {
    if (TimeNow() - *t < 1.0) {
        b[0].Draw(x, y);
    }
    else if (TimeNow() - *t < 2.0) {
        b[1].Draw(x, y);
    }
    else if (TimeNow() - *t < 3.0) {
        b[2].Draw(x, y);
    }
    else if (TimeNow() - *t < 4.0) {
        b[3].Draw(x, y);
    }
    else if (TimeNow() - *t < 5.0) {
        b[4].Draw(x, y);
    }
    else if (TimeNow() - *t < 10000000000.0) {
        b[5].Draw(x, y);
        if (Keyboard.isPressed(KEY_CONTROL)) {
            *t = TimeNow();
        }
    }
}

#endif