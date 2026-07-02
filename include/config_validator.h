#pragma once

#include "config_types.h"

#include <vector>

void validateRuntimeConfig(
    const ToolModelConfig& tool_model,
    const std::vector<TrajectoryPoint>& trajectory,
    const std::vector<SceneObjectConfig>& scene_objects,
    double safety_margin);
