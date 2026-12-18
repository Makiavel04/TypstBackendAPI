#pragma once
#include <filesystem>

class Constants {
public:
    inline static const std::filesystem::path PROJECTS_PATH = "data/projects";

    inline static const std::filesystem::path EXPORT_PATH = "data/exports";
    inline static const std::filesystem::path EXPORT_FILE = "project.pdf";
    inline static const std::filesystem::path LOG_FILE = "watch.log";

    inline static const std::filesystem::path TMP_PATH = "data/tmp"; 


};