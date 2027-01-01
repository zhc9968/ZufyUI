#pragma once
// Shared precompiled header for all ZufyUI module test executables.
// The expensive ZufyUI headers and STL dependencies are parsed once per
// platform/configuration; each test module only compiles its own source file.

#define ZUFYUI_EXPERIMENTAL_DIRTY_RECT_OVERLAY 1
#include "ZufyUIWindowTool.h"
#include "ZufyUIDsl.h"
#include "ZufyUIInput.h"
#include "ZufyUIProfessional.h"
#include "ZufyUIDraw.h"
#include "ZufyUIVector.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <future>
#include <latch>
#include <random>
#include <stdexcept>
#include <thread>

namespace d = ZufyUI::dsl;
using namespace ZufyUI;
