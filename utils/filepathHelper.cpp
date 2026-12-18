#include "utils/filepathHelper.h"
#include <trantor/utils/Logger.h>

bool FilepathHelper::verifyPathTraversal(std::filesystem::path const &rootPath, const std::filesystem::path &targetPath){
    try
    {
        if (targetPath.is_absolute())
        { // target doit être relatif (selon le rootpath normalement)
            return false;
        }

        // Transforme les chemins en simplifiant les ./, ../ et les liens => chemin complet direct vers l'élément.
        std::filesystem::path canonical_root = std::filesystem::weakly_canonical(rootPath);
        std::filesystem::path canonical_target = std::filesystem::weakly_canonical(rootPath / targetPath);

        std::filesystem::path rel = canonical_target.lexically_relative(canonical_root); // Chemin relatif de root vers target en version simplifié.
        if (rel.empty() || rel == "." || *rel.begin() == "..")
        { // Si target est dans root, le chemin relatif ne doit ni être vide ni commencer par ..
            return false;
        }

        return true;
    }
    catch (const std::filesystem::filesystem_error &e)
    {
        LOG_ERROR << "Path validation failed due to filesystem error: " << e.what();
        return false;
    }
}

std::string FilepathHelper::normalizeRelativePath(const std::filesystem::path& relPath) {
    std::string normalizedPath = relPath.lexically_normal().generic_string();
    if(normalizedPath == "." || normalizedPath == "./") return "";
    else return normalizedPath; 
}

bool FilepathHelper::isParentOf(const std::filesystem::path& parent, const std::filesystem::path& child){
    std::filesystem::path p = parent.lexically_normal();
    std::filesystem::path c = child.lexically_normal();

    if (p == c) {
        return false; // même chemin, pas un parent strict
    }

    std::filesystem::path rel = c.lexically_relative(p);
    if (rel.empty() || rel == ".") {
        return false;
    }

    // Si rel commence par "..", child n'est pas sous parent
    auto first = rel.begin();
    return first != rel.end() && *first != "..";
}

