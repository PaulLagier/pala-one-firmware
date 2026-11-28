#ifndef PALA_SIM_SDL_FRONTEND_H
#define PALA_SIM_SDL_FRONTEND_H
#include <string>
#include "device.h"
namespace sim {
Frontend* makeSdlFrontend(int scale, bool flash, const std::string& fsRoot);
}
#endif
