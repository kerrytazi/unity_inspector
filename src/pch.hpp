#pragma once

#include <cstddef>
#include <cstdint>
#include <cassert>
#include <string>
#include <string_view>
#include <algorithm>
#include <utility>
#include <type_traits>
#include <thread>
#include <vector>
#include <memory>
#include <functional>
#include <mutex>
#include <atomic>
#include <fstream>
#include <filesystem>
#include <charconv>
#include <ranges>
#include <unordered_map>
#include <map>
#include <unordered_set>
#include <set>

#include "common/MyWindows.hpp"

#include "nlohmann/json.hpp"
#include "simdutf.h"

#ifdef ICMF_ENABLE_IMGUI
#include "imgui.h"
#include "imgui_internal.h"
#endif // ICMF_ENABLE_IMGUI

#include "static_lambda/detour_lambda.hpp"
