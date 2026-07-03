#pragma once

#include "config_types.h"

#include <string>
#include <vector>

ToolModelConfig readToolModelConfig(const std::string& path);
std::vector<TrajectoryPoint> readTrajectory(const std::string& path);
std::vector<SceneObjectConfig> readSceneObjects(const std::string& path);
void writeCollisionReport(const std::string& path, const CollisionReport& report);
void writeSceneDiagnostics(
    const std::string& path,
    const SceneDiagnostics& diagnostics,
    const ReportMetadata& metadata,
    const std::string& mode);
