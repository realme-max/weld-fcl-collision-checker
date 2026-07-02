#include "collision_checker.h"
#include "json_io.h"

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

void printUsage(const char* program) {
    std::cout << "Usage:\n"
              << "  " << program << " [tool_model.json] [trajectory.json] [scene_objects.json] [collision_report.json] [safety_margin]\n\n"
              << "Defaults:\n"
              << "  tool_model:    config/tool_model.json\n"
              << "  trajectory:    config/trajectory.json\n"
              << "  scene_objects: config/scene_objects.json\n"
              << "  report:        output/collision_report.json\n"
              << "  safety_margin: 5.0\n";
}

void printSummary(const CollisionReport& report, const std::string& report_path) {
    std::cout << "total_points = " << report.summary.total_points << '\n'
              << "safe_points = " << report.summary.safe_points << '\n'
              << "warning_points = " << report.summary.warning_points << '\n'
              << "collision_points = " << report.summary.collision_points << '\n'
              << "global_min_distance = " << report.global_min_distance << '\n'
              << "first_collision_index = " << report.first_collision_index << '\n'
              << "report written to " << report_path << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    std::cout << std::boolalpha << std::fixed << std::setprecision(3);

    if (argc > 1 && std::string(argv[1]) == "--help") {
        printUsage(argv[0]);
        return 0;
    }

    const std::string tool_model_path = argc > 1 ? argv[1] : "config/tool_model.json";
    const std::string trajectory_path = argc > 2 ? argv[2] : "config/trajectory.json";
    const std::string scene_objects_path = argc > 3 ? argv[3] : "config/scene_objects.json";
    const std::string report_path = argc > 4 ? argv[4] : "output/collision_report.json";
    const double safety_margin = argc > 5 ? std::stod(argv[5]) : 5.0;

    try {
        std::cout << "Step 3: JSON trajectory collision check\n";

        const auto tool_model = readToolModelConfig(tool_model_path);
        const auto trajectory = readTrajectory(trajectory_path);
        const auto scene_objects = readSceneObjects(scene_objects_path);

        const FclCollisionChecker checker;
        const auto report = checker.checkTrajectory(tool_model, trajectory, scene_objects, safety_margin);
        writeCollisionReport(report_path, report);

        printSummary(report, report_path);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        printUsage(argv[0]);
        return 1;
    }
}
