#pragma once
#include "types.hpp"
enum class Strategy { MaxValue, MinWeight, MaxRatio };
ResultFrac greedyFractional(const Instance&, Strategy);