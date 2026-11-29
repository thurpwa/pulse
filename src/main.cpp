#include <windows.h>

#include "overlay/Overlay.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
    Overlay pulse(instance);
    return pulse.run();
}
