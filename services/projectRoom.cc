#include "services/projectRoom.h"
#include "controllers/socketRoomController.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include "utils/jsonHelper.h"
ProjectRoom::ProjectRoom(int id)
    :_roomId(id),_path(ProjectRoom::PROJECTS_PATH / std::to_string(id)),_mainFile("main.typst"),_diffs(),_mutex_diffs(),_timerId(),_mutex_idfile(),_idToFile(),_fileToId(),_lastIdFile(0),_mutex_tree(),_actualTree(){
    
    
    try{
        if (!std::filesystem::exists(_path)) {

        
            
            throw std::runtime_error("Le projet demandé n'existe pas. Veuillez créer le projet avant de rejoindre la room.");


        }else if(!std::filesystem::is_directory(_path)){

            throw std::runtime_error("L'élément voulu existe mais n'est pas un dossier et donc pas un projet");
        }

    }catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "[Filesystem Error] Erreur lors de la création du projet " << id << " : " << e.what() << std::endl;
        throw; // Relance l'exception pour bloquer la création de la room
    }
    catch (const std::exception& e) {
        std::cerr << "[ProjectRoom Error] " << e.what() << std::endl;
        throw; // Relance l'exception
    }

    _actualTree = createProjectTreeJson(_path);

    _timerId = drogon::app().getLoop()->runEvery(1, [this](){
        this->applyDiffs();
    });
}

ProjectRoom::~ProjectRoom() {
    drogon::app().getLoop()->invalidateTimer(_timerId);
}

void ProjectRoom::addUser(const drogon::WebSocketConnectionPtr& user){
    _usersConnection.insert(user);
    auto context = user->getContext<UserContext>();
    std::cout << "The room ("<<_roomId<<") was joined by "<<context->name<<"."<<std::endl;
}

void ProjectRoom::removeUser(const drogon::WebSocketConnectionPtr& user){
    _usersConnection.erase(user);
    auto context = user->getContext<UserContext>();
    std::cout << "The room ("<<_roomId<<") was quitted by "<<context->name<<"."<<std::endl;
}

void ProjectRoom::broadcastDiff(TextDiff const & diff){
    std::cout << "Project "<<_roomId<<": Broadcasting diff from user "<<diff.userId<<", for file "<<diff.filename<<"."<<std::endl;
    for(auto user : _usersConnection){
        auto context = user->getContext<UserContext>();
        if((context->id != diff.userId) && (context->workingFile == diff.filename)){
            user->send(JsonHelper::jsonToString(JsonHelper::buildDiffMessage(diff.diff)));
        }
    }
}

void ProjectRoom::broadcastTreechangeNotification(){
    std::cout << "Project "<<_roomId<<": Broadcasting tree change notification."<<std::endl;
    for(auto user : _usersConnection){
        user->send(JsonHelper::jsonToString(JsonHelper::buildTreeChangeNotif()));
    }
}

void ProjectRoom::addDiff(int userId, std::string filename, std::string diff){
    std::lock_guard<std::mutex> lock(_mutex_diffs);
    TextDiff td;
    td.userId = userId;
    td.filename = filename;
    td.diff = diff;
    _diffs.push(td);
    //fin de block détruit le lock_guard et libère le mutex
}

void ProjectRoom::applyDiffs(){
    std::queue<TextDiff> batchQueue;
    {
        std::lock_guard<std::mutex> lock(_mutex_diffs);
        if(_diffs.empty()) return;
        std::swap(batchQueue, _diffs);
    }


    std::string combinedPatch = "";
    std::vector<TextDiff> diffList;

    while(!batchQueue.empty()){
        TextDiff td = batchQueue.front();
        batchQueue.pop();
        diffList.push_back(td);
        combinedPatch += td.diff+"\n";
    }

    // apply patch
    if(applyPatchToProject(combinedPatch)){
        for(auto const & diff : diffList){
            broadcastDiff(diff);
        }
        std::cout << "Project "<<_roomId<<": Applied and broadcasted "<<diffList.size()<<" diffs."<<std::endl;
    }else{
        std::cerr << "Project "<<_roomId<<": Failed to apply patch."<<std::endl;
    }

}

bool ProjectRoom::applyPatchToProject(std::string const & patch){
    std::string tempPatchPath = _path / "temp.patch";
    std::ofstream patchFile(tempPatchPath);
    if (!patchFile.is_open()) return false;
    patchFile << patch;
    patchFile.close();


    std::string command = "patch -f -N --fuzz=3 --no-backup-if-mismatch -V never -d " + _path.string() + " -p0 -s -u < " + tempPatchPath;
    int result = std::system(command.c_str());

    std::filesystem::remove(tempPatchPath);

    return (result == 0);
}

bool ProjectRoom::fileExists(std::string const & filename) const{
    return std::filesystem::exists(_path / filename);
}

void ProjectRoom::createDirectory(const std::string& relativePath) {
    try {
        // create_directories (avec un 's') crée aussi les dossiers parents s'ils manquent (ex: "A/B/C")
        std::filesystem::create_directories(_path / relativePath);

        {
            std::lock_guard<std::mutex> lock(_mutex_tree);
            _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après la création du dossier
        }    
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "[ProjectRoom " << _roomId << "] Erreur création dossier : " << e.what() << std::endl;
        throw;
    }
}

void ProjectRoom::createFile(const std::string& relativePath) {
    try {
        std::filesystem::path p(_path / relativePath);

        if (p.has_parent_path()) {
            std::filesystem::create_directories(p.parent_path());
        }

        if (std::filesystem::exists(p)) {
            throw std::runtime_error("Le fichier existe déjà : " + relativePath);
        }

        std::ofstream file(p);
        if (!file.is_open()) {
            throw std::runtime_error("Impossible d'ouvrir le fichier en écriture : " + relativePath);
        }
        file.close();
        {
            std::lock_guard<std::mutex> lock(_mutex_tree);
            _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après la création du fichier
        }

    } catch (const std::exception& e) {
        std::cerr << "[ProjectRoom " << _roomId << "] Erreur création fichier : " << e.what() << std::endl;
        throw;
    }
}

void ProjectRoom::deleteFileOrDirectory(int fileId) {
    try {
        std::string relativePath = _idToFile.at(fileId); 
        std::filesystem::path p(_path / relativePath);

        if (!std::filesystem::exists(p)) {
            throw std::runtime_error("Le fichier ou dossier n'existe pas : " + relativePath);
        }

        std::filesystem::remove_all(p); // Supprime le fichier ou le dossier et son contenu

        {
            std::lock_guard<std::mutex> lock(_mutex_idfile);
            _fileToId.erase(relativePath);
            _idToFile.erase(fileId);
        }

        {
            std::lock_guard<std::mutex> lock(_mutex_tree);
            _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après la suppression
        }
        
    } catch (const std::exception& e) {
        std::cerr << "[ProjectRoom " << _roomId << "] Erreur suppression fichier/dossier : " << e.what() << std::endl;
        throw;
    }
}

void ProjectRoom::renameFileOrDirectory(int fileId, const std::string& newFilename) {
    try {
        std::string oldRelativePath = _idToFile.at(fileId); 
        std::filesystem::path oldPath(_path / oldRelativePath);
        std::filesystem::path newPath(oldPath.parent_path() / newFilename);

        if (!std::filesystem::exists(oldPath)) {
            throw std::runtime_error("Le fichier ou dossier n'existe pas : " + oldRelativePath);
        }

        if (std::filesystem::exists(newPath)) {
            throw std::runtime_error("Le nouveau nom existe déjà : " + newFilename);
        }

        std::filesystem::rename(oldPath, newPath);

        std::string newRelativePath = std::filesystem::relative(newPath, _path).string();
        {
            std::lock_guard<std::mutex> lock(_mutex_idfile);
            std::string oldPrefix = oldRelativePath + "/";
            std::string newPrefix = newRelativePath + "/";

            std::vector<std::pair<int, std::string>> updates;

            // Trouver tous les enfants impactés
            for (auto it = _idToFile.begin(); it != _idToFile.end(); ++it) {
                if (it->second.rfind(oldPrefix, 0) == 0) { // Commence par oldPrefix
                    std::string updatedPath = newPrefix + it->second.substr(oldPrefix.length());
                    updates.push_back({it->first, updatedPath});
                }
            }

            // Mettre à jour le dossier 
            _fileToId.erase(oldRelativePath);
            _fileToId[newRelativePath] = fileId;
            _idToFile[fileId] = newRelativePath;

            // Mettre à jour les enfants
            for (const auto& [childId, updatedPath] : updates) {
                std::string oldChildPath = _idToFile[childId];
                _fileToId.erase(oldChildPath);
                _fileToId[updatedPath] = childId;
                _idToFile[childId] = updatedPath;
            }
        }

        {
            std::lock_guard<std::mutex> lock(_mutex_tree);
            _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après le renommage
        }
        
    } catch (const std::exception& e) {
        std::cerr << "[ProjectRoom " << _roomId << "] Erreur renommage fichier/dossier : " << e.what() << std::endl;
        throw;
    }
}

Json::Value ProjectRoom::createProjectTreeJson(const std::filesystem::path & p){
    Json::Value node;
    node["name"] = p.filename().string();


    std::string relativePath = std::filesystem::relative(p, _path).string();//Chemin relatif par rapport au projet
    if (relativePath == ".") relativePath = "";
    {
        std::lock_guard<std::mutex> lock(_mutex_idfile);
        if(_fileToId.find(relativePath) == _fileToId.end()) { //Si pas d'id pour l'élément on le crée
            _lastIdFile++;
            _fileToId[relativePath] = _lastIdFile;
            _idToFile[_lastIdFile] = relativePath;
        }
        node["id"] = _fileToId[relativePath];

    }

    if(std::filesystem::is_directory(p)){
        node["type"] = "directory";
        //Récuperation des enfants
        Json::Value children(Json::arrayValue);
        for(const auto & entry : std::filesystem::directory_iterator(p)){
            // Filtrage des fichiers temporaires / cachés (.patch, .rej, .orig, etc.)
            std::string filename = entry.path().filename().string();
            if (filename.rfind(".", 0) == 0 || 
                filename.find(".patch") != std::string::npos ||
                filename.find(".rej") != std::string::npos ||
                filename.find(".orig") != std::string::npos) {
                continue;
            }

            children.append(createProjectTreeJson(entry.path()));
        }
        node["children"] = children;
    }else{
        node["type"] = "file";
    }

    return node;
}



Json::Value ProjectRoom::getProjectTreeJson(){
    return _actualTree;
}
std::optional<std::string> ProjectRoom::getFilenameFromId(int id) const {
    auto it = _idToFile.find(id);
    if (it != _idToFile.end()) {
        return it->second; // Converti implicitement en std::optional<std::string>
    }
    return std::nullopt;   // Ok car le type de retour est std::optional
}