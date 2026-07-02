#pragma once

#include <string>

struct CliOptions {
    std::string tool_path{"config/tool_model.json"};
    std::string trajectory_path{"config/trajectory.json"};
    std::string scene_path{"config/scene_objects.json"};
    std::string output_path{"output/collision_report.json"};
    double safety_margin{5.0};
    bool verbose{false};
    bool help{false};
};

CliOptions parseCliOptions(int argc, char** argv);
void printCliHelp(const char* program);
