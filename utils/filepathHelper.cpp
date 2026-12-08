#include "utils/filepathHelper.h"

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

        /*
        // Passe les chemins simplifiés en string
        std::string root_str = canonical_root.string();
        std::string target_str = canonical_target.string();

        // Chemin target ne peut pas être plus court que la racine du projet
        if (target_str.size() < root_str.size()) {
            return false;
        }
        // Vérifie que la target à le même préfixe que la racine
        if (target_str.compare(0, root_str.size(), root_str) != 0) {
            return false;
        }
        // Si la target est plus longue, on vérifie qu'elle a bien un séparateur après le préfixe de la root pour éviter de créer des choses en faisant matcher app/doss et app/doss_traversal par erreur
        if (target_str.size() > root_str.size()) {
            if (target_str[root_str.size()] != std::filesystem::path::preferred_separator) {
                return false;
            }
        }
        */
        std::filesystem::path rel = canonical_target.lexically_relative(canonical_root); // Chemin relatif de root vers target en version simplifié.
        if (rel.empty() || rel == "." || *rel.begin() == "..")
        { // Si target est dans root, le chemin relatif ne doit ni être vide ni commencer par ..
            return false;
        }

        return true;
    }
    catch (const std::filesystem::filesystem_error &e)
    {
        std::cerr << "Path validation failed due to filesystem error: " << e.what() << std::endl;
        return false;
    }
}

std::string FilepathHelper::normalizeRelativePath(const std::filesystem::path& relPath) {
    std::string normalizedPath = relPath.lexically_normal().generic_string();
    if(normalizedPath == "." || normalizedPath == "./") return "";
    else return normalizedPath; 
}