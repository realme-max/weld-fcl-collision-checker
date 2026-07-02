#include "cli_options.h"
#include "collision_checker.h"
#include "config_validator.h"
#include "json_io.h"

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

void printSummary(const CollisionReport& report, const std::string& report_path) {
    std::cout << "total_points = " << report.summary.total_points << '\n'
              << "safe_points = " << report.summary.safe_points << '\n'
              << "warning_points = " << report.summary.warning_points << '\n'
              << "collision_points = " << report.summary.collision_points << '\n'
              << "global_min_distance = " << report.global_min_distance << '\n'
              << "first_collision_index = " << report.first_collision_index << '\n'
              << "report written to " << report_path << '\n';
}

void printVerboseResults(const CollisionReport& report) {
    for (const auto& result : report.results) {
        std::cout << "point[" << result.point_index << "] "
                  << "status=" << result.safety_status
                  << ", collision=" << (result.collision ? "true" : "false")
                  << ", min_distance=" << result.min_distance
                  << ", nearest_object=" << result.nearest_object
                  << ", collided_object=" << result.collided_object << '\n';
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::cout << std::boolalpha << std::fixed << std::setprecision(3);

    try {
        const auto options = parseCliOptions(argc, argv);
        if (options.help) {
            printCliHelp(argv[0]);
            return 0;
        }

        std::cout << "Step 5: primitive + mesh trajectory collision checker\n";

        const auto tool_model = readToolModelConfig(options.tool_path);
        const auto trajectory = readTrajectory(options.trajectory_path);
        const auto scene_objects = readSceneObjects(options.scene_path);
        validateRuntimeConfig(tool_model, trajectory, scene_objects, options.safety_margin);

        const FclCollisionChecker checker;
        auto report = checker.checkTrajectory(tool_model, trajectory, scene_objects, options.safety_margin, options.verbose);
        report.metadata.tool_config = options.tool_path;
        report.metadata.trajectory_config = options.trajectory_path;
        report.metadata.scene_config = options.scene_path;

        writeCollisionReport(options.output_path, report);

        printSummary(report, options.output_path);
        if (options.verbose) {
            printVerboseResults(report);
        }
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        printCliHelp(argv[0]);
        return 1;
    }
}
