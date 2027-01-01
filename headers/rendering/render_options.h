#pragma once
#include <array>

enum class Backend { cpu, opengl, metal, cuda };

inline constexpr std::array backendNames = { "cpu", "opengl", "metal", "cuda" };

enum class DebugMode
{
    none,
    normals,
    albedo,
    uv,
    depth,
    box_tests,
    triangle_tests,
    combined_tests
};

inline constexpr std::array debugModeNames = {
    "None",
    "Normals",
    "Albedo",
    "UV",
    "Depth",
    "Box tests",
    "Triangle tests",
    "Combined tests"
};