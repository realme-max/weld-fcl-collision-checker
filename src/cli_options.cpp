#include "cli_options.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

std::string requireValue(int& index, int argc, char** argv, const std::string& option) {
    if (index + 1 >= argc) {
        throw std::runtime_error("Missing value for CLI option: " + option);
    }
    ++index;
    return argv[index];
}

double parseDouble(const std::string& value, const std::string& option) {
    char* end = nullptr;
    const double parsed = std::strtod(value.c_str(), &end);
    if (end == value.c_str() || *end != '\0') {
        throw std::runtime_error("CLI option " + option + " must be a valid double, got: " + value);
    }
    return parsed;
}

}  // namespace

CliOptions parseCliOptions(int argc, char** argv) {
    CliOptions options;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help") {
            options.help = true;
        } else if (arg == "--verbose") {
            options.verbose = true;
        } else if (arg == "--inspect-scene") {
            options.inspect_scene = true;
        } else if (arg == "--tool") {
            options.tool_path = requireValue(i, argc, argv, arg);
        } else if (arg == "--trajectory") {
            options.trajectory_path = requireValue(i, argc, argv, arg);
        } else if (arg == "--scene") {
            options.scene_path = requireValue(i, argc, argv, arg);
        } else if (arg == "--output") {
            options.output_path = requireValue(i, argc, argv, arg);
        } else if (arg == "--diagnostics-output") {
            options.diagnostics_output_path = requireValue(i, argc, argv, arg);
        } else if (arg == "--safety-margin") {
            options.safety_margin = parseDouble(requireValue(i, argc, argv, arg), arg);
        } else {
            throw std::runtime_error("Unknown CLI option: " + arg);
        }
    }

    if (options.safety_margin < 0.0) {
        throw std::runtime_error("CLI option --safety-margin must be >= 0.");
    }

    return options;
}

void printCliHelp(const char* program) {
    std::cout << "Step 6 coordinate / unit / mesh diagnostics checker\n\n"
              << "Usage:\n"
              << "  " << program << " [options]\n\n"
              << "Options:\n"
              << "  --tool <path>             Tool model JSON. Default: config/tool_model.json\n"
              << "  --trajectory <path>       Trajectory JSON. Default: config/trajectory.json\n"
              << "  --scene <path>            Scene objects JSON. Default: config/scene_objects.json\n"
              << "  --safety-margin <double>  Warning threshold, must be >= 0. Default: 5.0\n"
              << "  --output <path>           Collision report JSON. Default: output/collision_report.json\n"
              << "  --inspect-scene           Generate scene diagnostics without running full collision report.\n"
              << "  --diagnostics-output <path> Scene diagnostics JSON. Default: output/scene_diagnostics.json\n"
              << "  --verbose                 Print per-point result summaries.\n"
              << "  --help                    Show this help message.\n";
}
