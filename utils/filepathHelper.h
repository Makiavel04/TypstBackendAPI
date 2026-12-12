#pragma once
#include <filesystem>
#include <iostream>

class FilepathHelper {
public :
    static bool verifyPathTraversal(std::filesystem::path const & rootPath, const std::filesystem::path & targetPath);
    static std::string normalizeRelativePath(const std::filesystem::path& relPath);
    static bool isParentOf(const std::filesystem::path& parent, const std::filesystem::path& child);
};