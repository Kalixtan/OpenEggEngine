#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Input rows follow glReadPixels order.
bool EncodeSaveScreenshot(const std::vector<std::uint8_t>& rgb, int width, int height,
                          int divisor, std::string& output);
