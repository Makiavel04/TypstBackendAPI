#pragma once
#include <filesystem>

/**
 * @brief Helper class for filepath operations.
 */
class FilepathHelper {
public :
    /**
     * @brief Verifies if the targetPath is under the rootPath to prevent path traversal attacks.
     * 
     * @param rootPath The root directory path.
     * @param targetPath The target path to verify.
     * @return true if the targetPath is under the rootPath, false otherwise.
     */
    static bool verifyPathTraversal(std::filesystem::path const & rootPath, const std::filesystem::path & targetPath);

    /**
     * @brief Normalizes a relative path by removing redundant elements like "." and "..".
     * 
     * @param relPath The relative path to normalize.
     * @return A normalized relative path as a string.
     */
    static std::string normalizeRelativePath(const std::filesystem::path& relPath);
    
    /**
     * @brief Checks if child is a subpath of parent.
     * 
     * @param parent The parent path.
     * @param child The child path.
     * @return true if child is a subpath of parent, false otherwise.
     */
    static bool isParentOf(const std::filesystem::path& parent, const std::filesystem::path& child);
};