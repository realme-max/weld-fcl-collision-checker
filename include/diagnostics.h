#pragma once

#include "config_types.h"

#include <string>
#include <vector>

BBox3D makeBBoxFromPoints(const std::vector<std::vector<double>>& points);
BBox3D translateBBox(const BBox3D& bbox, const Pose6D& pose);

SceneDiagnostics buildSceneDiagnostics(
    const ToolModelConfig& tool_model,
    const std::vector<TrajectoryPoint>& trajectory,
    const std::vector<SceneObjectConfig>& scene_objects,
    bool verbose);

void printDiagnosticsSummary(const SceneDiagnostics& diagnostics);
