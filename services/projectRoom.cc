#include "services/projectRoom.h"
#include "controllers/socketRoomController.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include "utils/jsonHelper.h"
#include "utils/filepathHelper.h"
#include <regex>

ProjectRoom::ProjectRoom(int id)
    :_roomId(id),_path(ProjectRoom::PROJECTS_PATH / std::to_string(id)),
    _idMainFile(-1),
    _diffs(),_mutex_diffs(),_timerId(),_mutex_idfile(),
    _idToFile(),_fileToId(),_lastIdFile(0)
    ,_mutex_tree(),_actualTree(),
    _dockerHandler(id, _path, ProjectRoom::EXPORT_PATH / std::to_string(id)){
    
    
    try{
        if (!std::filesystem::exists(_path)) {
            throw std::runtime_error("Le projet demandé n'existe pas. Veuillez créer le projet avant de rejoindre la room.");
        }else if(!std::filesystem::is_directory(_path)){
            throw std::runtime_error("L'élément voulu existe mais n'est pas un dossier et donc pas un projet");
        }

    }catch (const std::filesystem::filesystem_error& e) {
        LOG_ERROR << "[ROOM] Erreur lors de la création du projet " << id << " : " << e.what() ;
        throw; // Relance l'exception pour bloquer la création de la room
    }
    catch (const std::exception& e) {
        LOG_ERROR << "[ROOM] Erreur lors de la création du projet " << id << " : " << e.what() ;
        throw; // Relance l'exception
    }
    


    _actualTree = createProjectTreeJson(_path);

    //Récupération du fichier principal du projet => sql
    auto dbClient = drogon::app().getDbClient("sync");
    std::string query = "SELECT main_file FROM projects WHERE id = $1;";
    auto result = dbClient->execSqlSync(query, _roomId);
    if(result.size() == 0){
        LOG_ERROR << "[ROOM] Project " << id << " not found in database.";
        throw std::runtime_error("Project not found in database.");
    }

    std::string mainFile = result[0]["main_file"].as<std::string>();

    _idMainFile = getIdFromFilename(mainFile);
    if(_idMainFile == -1){
        LOG_ERROR << "[ROOM] Main file " << mainFile << " not found in project " << id << ".";
        throw std::runtime_error("Main file not found in project.");
    }

    // Patch le tree pour marquer le fichier principal sans tout reconstruire
    {
        std::lock_guard<std::mutex> lock(_mutex_tree);
        patchMainInProjectTree(_actualTree);
    }


    _timerId = drogon::app().getLoop()->runEvery(0.250, [this](){
        this->applyDiffs();
    });
    LOG_INFO << "[ROOM] Project room " << id << " created successfully.";




    _dockerHandler.startContainer();
    _dockerHandler.startWatching(mainFile);
}

ProjectRoom::~ProjectRoom() {
    drogon::app().getLoop()->invalidateTimer(_timerId);
    _dockerHandler.stopWatching();
    _dockerHandler.stopContainer();

    {
        std::lock_guard<std::mutex> lock(_mutex_connections);
        for(auto user : _usersConnection){
            user->shutdown(drogon::CloseCode::kNormalClosure, "Project room closed.");
        }
    }
    LOG_INFO << "[ROOM] Project room " << _roomId << " destroyed.";
}

void ProjectRoom::setMainFile(int newId){
    std::optional<std::string> mainFileOpt = getFilenameFromId(newId);
    if(!mainFileOpt.has_value()){
        LOG_ERROR << "[ROOM] Project room " << _roomId << ": File ID "<< newId << " not found in project.";
        throw std::invalid_argument("File ID not found in project.");
    }
    
    std::filesystem::path mainFile(mainFileOpt.value());

    

    if(FilepathHelper::verifyPathTraversal(_path, mainFile)){
        _idMainFile = newId;
        LOG_INFO << "[ROOM] Project room " << _roomId << ": Main file set to " << mainFile.string();
        // Patch le tree pour marquer le fichier principal sans tout reconstruire
        {
            std::lock_guard<std::mutex> lock(_mutex_tree);
            patchMainInProjectTree(_actualTree);
        }
        _dockerHandler.restartWatching(mainFile);
    }else{
        LOG_ERROR << "[ROOM] Project room " << _roomId << ": Invalid main file path " << mainFile.string();
        throw std::invalid_argument("Invalid main file path.");
    }
}

int ProjectRoom::getMainFileId() const {
    return _idMainFile;
}

bool ProjectRoom::isMainFile(int fileId) const {
    return fileId == _idMainFile;
}

void ProjectRoom::addUser(const drogon::WebSocketConnectionPtr& user){
    {
        std::lock_guard<std::mutex> lock(_mutex_connections);
        _usersConnection.insert(user);
    }
    
    auto context = user->getContext<UserContext>();
    LOG_INFO << "[ROOM] Room ("<<_roomId<<") joined by "<<context->name;
}

bool ProjectRoom::isUserConnected(const int& idUser)  const{
    LOG_INFO << "[ROOM] Checking if user with ID " << idUser << " is connected to room " << _roomId;
    std::lock_guard<std::mutex> lock(_mutex_connections);
    for(auto user : _usersConnection){
        auto context = user->getContext<UserContext>();
        if(context->id == idUser){
            return true;
        }
    }
    return false;
}

void ProjectRoom::removeUser(const drogon::WebSocketConnectionPtr& user){
    {
        std::lock_guard<std::mutex> lock(_mutex_connections);
        _usersConnection.erase(user);
    }
    auto context = user->getContext<UserContext>();
    LOG_INFO << "[ROOM] Room ("<<_roomId<<") quitted by "<<context->name;
}

void ProjectRoom::broadcastDiff(TextDiff const & diff){
    LOG_INFO << "[ROOM] Project "<<_roomId<<": Broadcasting diff from user "<<diff.userId<<", for file "<<diff.fileId;
    
    {
        std::lock_guard<std::mutex> lock(_mutex_connections);
        for(auto user : _usersConnection){
            auto context = user->getContext<UserContext>();
            if((context->id != diff.userId) && (context->workingFile == diff.fileId)){
                user->send(JsonHelper::jsonToString(JsonHelper::buildDiffMessage(diff.diff)));
            }
        }
    }
}

void ProjectRoom::broadcastTreechangeNotification(){
    LOG_INFO << "[ROOM] Project "<<_roomId<<": Broadcasting tree change notification.";
    {
        std::lock_guard<std::mutex> lock(_mutex_connections);
        for(auto user : _usersConnection){
            user->send(JsonHelper::jsonToString(JsonHelper::buildTreeChangeNotif()));
        }
    }
}

void ProjectRoom::addDiff(int userId, int fileId, std::string diff){
    std::lock_guard<std::mutex> lock(_mutex_diffs);
    TextDiff td;
    td.userId = userId;
    td.fileId = fileId;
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
        LOG_INFO << "Project "<<_roomId<<": Applied and broadcasted "<<diffList.size()<<" diffs.";
    }else{
        LOG_ERROR << "[ROOM] Project "<<_roomId<<": Failed to apply patch.";
    }

}

bool ProjectRoom::applyPatchToProject(std::string const & patch){
    std::filesystem::path tempPatchPath("data/tmp/"+ std::to_string(_roomId) +".patch");
    std::ofstream patchFile(tempPatchPath);
    if (!patchFile.is_open()) return false;
    patchFile << patch;
    patchFile.close();


    std::string command = "patch -f -N --fuzz=3 --no-backup-if-mismatch -V never -r /dev/null -d " + _path.string() + " -p0 -s -u < " + tempPatchPath.string();
    //patch -d data/projects/<id> -p0 -u -s -i data/tmp/<id>.patch \
    //  --no-backup-if-mismatch -r /dev/null
    int result = std::system(command.c_str());


    std::filesystem::remove(tempPatchPath);

    LOG_INFO << "[ROOM] Project "<<_roomId<<": Patch applied with result code: " << result;
    return (result == 0);
}

bool ProjectRoom::fileExists(std::filesystem::path const & filename) const{
    if(!FilepathHelper::verifyPathTraversal(_path, filename)) return false; // Si on tente de vérifier en dehors du projet, on dit false.
    return std::filesystem::exists(_path / filename);
}

void ProjectRoom::createDirectory(const std::filesystem::path& relativePath) {
    try {
        if(!FilepathHelper::verifyPathTraversal(_path, relativePath)) throw std::invalid_argument("La vérification de path traversal à bloquée la création du dossier");

        // create_directories (avec un 's') crée aussi les dossiers parents s'ils manquent
        std::filesystem::create_directories(_path / relativePath);

        {
            std::lock_guard<std::mutex> lock(_mutex_tree);
            _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après la création du dossier
        }    
    } catch (const std::filesystem::filesystem_error& e) {
        LOG_ERROR << "[ROOM] ProjectRoom " << _roomId << ": Erreur création dossier : " << e.what() ;
        throw;
    }
}

void ProjectRoom::createFile(const std::filesystem::path& relativePath) {
    try {
        if(!FilepathHelper::verifyPathTraversal(_path, relativePath)) throw std::invalid_argument("La vérification de path traversal à bloquée la création du fichier");

        std::filesystem::path p(_path / relativePath);

        if (p.has_parent_path()) {
            std::filesystem::create_directories(p.parent_path());
        }

        if (std::filesystem::exists(p)) {
            throw std::runtime_error("Le fichier existe déjà : " + relativePath.string());
        }

        std::ofstream file(p);
        if (!file.is_open()) {
            throw std::runtime_error("Impossible d'ouvrir le fichier en écriture : " + relativePath.string());
        }
        file.close();
        {
            std::lock_guard<std::mutex> lock(_mutex_tree);
            _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après la création du fichier
        }

    } catch (const std::exception& e) {
        LOG_ERROR << "[ROOM] ProjectRoom " << _roomId << ": Erreur création fichier : " << e.what() ;
        throw;
    }
}

void ProjectRoom::deleteFileOrDirectory(int fileId) {
    try {
        auto optPath = getFilenameFromId(fileId);
        if (!optPath.has_value()) {
            throw std::runtime_error("ID de fichier/dossier introuvable");
        }
        std::filesystem::path relativePath(*optPath); 

        if(relativePath.empty()) throw std::invalid_argument("La suppression de la racine du projet n'est pas possible ici.");

        if(!FilepathHelper::verifyPathTraversal(_path, relativePath)) throw std::invalid_argument("La vérification de path traversal à bloquée la suppression du fichier ou du dossier");

        std::filesystem::path p(_path / relativePath);

        if (!std::filesystem::exists(p)) {
            throw std::runtime_error("Le fichier ou dossier n'existe pas : " + relativePath.string());
        }

        std::filesystem::remove_all(p); // Supprime le fichier ou le dossier et son contenu

        // _fileToId.erase(relativePath);
        // _idToFile.erase(fileId);
        {
            std::lock_guard<std::mutex> lock(_mutex_idfile);
            removeFileFromMemory(fileId);
        }

        {
            std::lock_guard<std::mutex> lock(_mutex_tree);
            _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après la suppression
        }
        
    } catch (const std::exception& e) {
        LOG_ERROR << "[ROOM] ProjectRoom " << _roomId << " : Erreur suppression fichier/dossier : " << e.what() ;
        throw;
    }
}

void ProjectRoom::moveFileOrDirectory(int fileId, const std::string& newFilename, bool renaming) {
    try {
        auto optPath = getFilenameFromId(fileId);
        if (!optPath.has_value()) {
            throw std::runtime_error("ID de fichier/dossier introuvable");
        }
        std::string oldRelativePath = *optPath; 
        
        if(FilepathHelper::normalizeRelativePath(oldRelativePath).empty()) throw std::invalid_argument("Le renommage de la racine du projet n'est pas possible.");
        

        std::filesystem::path oldPath(_path / oldRelativePath);
        oldPath = std::filesystem::weakly_canonical(oldPath);
        
        if (!std::filesystem::exists(oldPath)) {// Vérification de l'état de l'origine et de la destination
            throw std::runtime_error("Le fichier ou dossier d'origine n'existe pas : " + oldRelativePath);
        }

        std::filesystem::path targetFile(newFilename);
        
        if(renaming){
            auto parent = targetFile.lexically_normal().parent_path();
            if(!parent.empty() && parent!=".")// Vérifie que le renommage ne descend pas dans un sous-dossier (s'il y a parent dans le chemin et différent du courant)
                throw std::invalid_argument("Le renommage ne peut pas déplacer un dossier (descente).");
            if(!FilepathHelper::verifyPathTraversal(oldPath.parent_path(), std::filesystem::path(newFilename))) //Vérifie qu'on ne remonte pas avant le parent en renommage
                throw std::invalid_argument("Le renommage ne peut pas déplacer un dossier (remonté).");
        }else{
            if(!FilepathHelper::verifyPathTraversal(_path, std::filesystem::path(newFilename)))
                throw std::invalid_argument("La vérification de path traversal à bloquée le déplacement du fichier ou du dossier"); // Vérifie qu'on ne déplace pas avant la racine
        }


        std::filesystem::path newPath(renaming
            ? (oldPath.parent_path() / targetFile) // Renommage => on se met par rapport au parent
            : (_path / targetFile)); // Deplacement => on se met par rapport à la racine de projet
        newPath = std::filesystem::weakly_canonical(newPath);

        if (std::filesystem::exists(newPath)) {
            throw std::runtime_error("Le nouveau dossier ou fichier existe déjà : " + newFilename);
        }


        // Vérification de la validité du renommage si dossier
        if(!renaming && std::filesystem::is_directory(oldPath)){// si on déplace un dossier
            auto rel_old_new = newPath.lexically_relative(oldPath);
            if(!rel_old_new.empty() && *rel_old_new.begin()!=".."){// 
                throw std::invalid_argument("Impossible de déplacer un dossier dans lui-même.");
            }
        }

        std::filesystem::rename(oldPath, newPath);


        //Mise à jour des id de fichiers
        {
            std::lock_guard<std::mutex> lock(_mutex_idfile);
            std::string newRelativePath = FilepathHelper::normalizeRelativePath(std::filesystem::relative(newPath, _path));
            std::string oldPrefix = oldRelativePath + "/"; //si on déplace / renomme un fichier, on a doss/fic.ext/ => Cela n'est pas dérengeant car rien ne match apres et updates sera vide.
            std::string newPrefix = newRelativePath + "/"; // Le / évite le clash si des dossiers on un nom proche. si je renomme "doss/" en "test/" et que j'ai "dossb/" sans le /, on match doss avec dossb et on a "testb/"

            std::vector<std::pair<int, std::string>> updates;

                // Trouver tous les enfants impactés
                for (auto it = _idToFile.begin(); it != _idToFile.end(); ++it) {
                    if (it->second.rfind(oldPrefix, 0) == 0) { // Commence par oldPrefix //Relative != .. ?
                        std::string updatedPath = newPrefix + it->second.substr(oldPrefix.length());
                        updates.push_back({it->first, updatedPath});
                    }
                }

            // Mettre à jour le dossier
            updateFileFromMemory(fileId, newRelativePath);

            // Mettre à jour les enfants
            for (const auto &[childId, updatedPath] : updates)        {
                updateFileFromMemory(childId, updatedPath);
            }

        }
        { // Mise à jour de l'arbre
            std::lock_guard<std::mutex> lock(_mutex_tree);
            _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après le renommage
        }
        
    } catch (const std::exception& e) {
        LOG_ERROR << "[ROOM] ProjectRoom " << _roomId << ": Erreur renommage fichier/dossier : " << e.what();
        throw;
    }
}

void ProjectRoom::patchMainInProjectTree(Json::Value& node){
    if (node.isMember("id")) {
        node["isMain"] = (node["id"].asInt() == _idMainFile);
    }
    if (node.isMember("children") && node["children"].isArray()) {
        for (auto& child : node["children"]) {
            patchMainInProjectTree(child);
        }
    }

}

Json::Value ProjectRoom::createProjectTreeJson(const std::filesystem::path & p){
    Json::Value node;
    node["name"] = p.filename().string();


    std::string relativePath = FilepathHelper::normalizeRelativePath(std::filesystem::relative(p, _path));//Chemin relatif par rapport au projet

    {
        std::lock_guard<std::mutex> lock(_mutex_idfile);
        if(_fileToId.find(relativePath) == _fileToId.end()) { //Si pas d'id pour l'élément on le crée
            addFileToMemory(relativePath);
        }
        int id = _fileToId[relativePath];
        node["id"] = id;
        node["isMain"] = (id == _idMainFile); 
    }


    if(std::filesystem::is_directory(p)){
        node["type"] = "directory";
        //Récuperation des enfants
        Json::Value children(Json::arrayValue);
        for(const auto & entry : std::filesystem::directory_iterator(p)){
            std::string filename = entry.path().filename().string();
            if (filename.rfind(".", 0) == 0) {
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
    std::lock_guard<std::mutex> lock(_mutex_tree);
    return _actualTree;
}

std::optional<std::string> ProjectRoom::getFilenameFromId(int id) const {
    std::lock_guard<std::mutex> lock(_mutex_idfile);
    auto it = _idToFile.find(id);
    if (it != _idToFile.end()) {
        return it->second; // Converti implicitement en std::optional<std::string>
    }
    return std::nullopt;   // Ok car le type de retour est std::optional
}

int ProjectRoom::getIdFromFilename(const std::string& filename) const {
    std::lock_guard<std::mutex> lock(_mutex_idfile);
    auto it = _fileToId.find(filename);
    if (it != _fileToId.end()) {
        return it->second;
    }
    return -1; // Retourne -1 si le fichier n'est pas trouvé
}

void ProjectRoom::addFileToMemory(const std::string & relativePath){
    std::string normalizedPath = FilepathHelper::normalizeRelativePath(relativePath);

    _lastIdFile++;
    _fileToId[normalizedPath] = _lastIdFile;
    _idToFile[_lastIdFile] = normalizedPath;
}

void ProjectRoom::removeFileFromMemory(int fileId){
    std::string path = _idToFile[fileId]; // Appel direct car cela évite l'interblocage avec le get publique qui a aussi un mutex, or cet helper privée suppose que l'appelant l'a aussi.
    _fileToId.erase(path);
    _idToFile.erase(fileId);
}

void ProjectRoom::updateFileFromMemory(int fileId, const std::string & newRelativePath){
    std::string normalizedNewPath = FilepathHelper::normalizeRelativePath(newRelativePath);

    std::string oldRelativePath = _idToFile[fileId];
    _fileToId.erase(oldRelativePath);
    _fileToId[normalizedNewPath] = fileId;
    _idToFile[fileId] = normalizedNewPath;
}



void ProjectRoom::updateUserAccess(int userId, bool canWrite){
    {
        std::lock_guard<std::mutex> lock(_mutex_connections);
        for(auto user : _usersConnection){
            auto context = user->getContext<UserContext>();
            if(context->id == userId){ // Ferme tous les onglets 
                context->canWrite = canWrite;
                LOG_INFO << "[ROOM] Project "<<_roomId<<": Updated access for user "<<context->name<<" to "<<(canWrite ? "writeable" : "read-only");
            }
        }
    }
    
}

void ProjectRoom::revokeUserAccess(int userId){
    std::vector<drogon::WebSocketConnectionPtr> usersToRemove;
    {
        std::lock_guard<std::mutex> lock(_mutex_connections);
        for(auto user : _usersConnection){
            auto context = user->getContext<UserContext>();
            if(context->id == userId){
                usersToRemove.push_back(user);
            }
        }
    }

    for(auto user : usersToRemove){
        auto context = user->getContext<UserContext>();
        removeUser(user);
        user->send(JsonHelper::jsonToString(JsonHelper::buildAccessRevokedMessage(context->id, _roomId)));
        LOG_INFO << "[ROOM] Project "<<_roomId<<": Revoked access for user "<<context->name<<" and removed from room.";
        user->shutdown(drogon::CloseCode::kViolation, "L'accès au projet vous a été retiré.");
    }
}

bool ProjectRoom::isEmpty() const {
    std::lock_guard<std::mutex> lock(_mutex_connections);
    return _usersConnection.empty();
}

void ProjectRoom::importFile(const drogon::HttpFile& file){
    std::filesystem::path targetPath = _path / file.getFileName();
    if(!FilepathHelper::verifyPathTraversal(_path, targetPath)) throw std::invalid_argument("Path traversal detected during file import. Import aborted.");

    // std::ofstream outFile(targetPath, std::ios::binary);
    // if (!outFile) {
    //     throw std::runtime_error("Impossible de créer le fichier cible pour l'importation : " + targetPath.string());
    // }

    // outFile.write(file.fileData(), file.fileLength());
    // outFile.close();

    if(file.saveAs(std::filesystem::weakly_canonical(targetPath).string())!=0){
        throw std::runtime_error("Error while importing file : " + targetPath.string());
    }

    {
        std::lock_guard<std::mutex> lock(_mutex_tree);
        _actualTree = createProjectTreeJson(_path); // Mettre à jour l'arborescence du projet après l'importation
    }
}

int64_t ProjectRoom::getRenderTimestampMs(){

    std::filesystem::path pdfPath(EXPORT_PATH / std::to_string(_roomId) / "project.pdf");
    if (!std::filesystem::exists(pdfPath)) {
        LOG_ERROR << "[ROOM] Project "<<_roomId <<": PDF file does not exist at path: " << pdfPath.string();
        return -1;
    }

    std::error_code ec;
    auto ftime = std::filesystem::last_write_time(pdfPath, ec); // basé sur une horloge diffèrente de celle 01011970 - 0:00:00
    if (ec) {
        LOG_ERROR << "[ROOM] Project "<<_roomId<<": Error getting last write time for PDF: " << ec.message();
        return -1;
    }

    auto sctp = std::chrono::time_point_cast<std::chrono::milliseconds>(
        (ftime - std::filesystem::file_time_type::clock::now()) // Délai depuis dernière modification du fichier
        + std::chrono::system_clock::now() // Now + delai (<0)
    );

    return sctp.time_since_epoch().count();
}

LogChunk ProjectRoom::readLogFrom(std::uint64_t cursor) const {
    const auto path = EXPORT_PATH / std::to_string(_roomId) / "watch.log";

    std::error_code ec;
    const std::uint64_t size = std::filesystem::file_size(path, ec);
    if(ec) return {"", 0, true}; // pas encore de log 

    const bool reset = (cursor > size); // fichier recréé
    if(reset) cursor = 0;

    std::ifstream file(path, std::ios::binary);
    if(!file) return {"", cursor, reset};

    std::string chunk(size - cursor, '\0'); //Réserve la taille du chunk à lire
    file.seekg(static_cast<std::streamoff>(cursor)); // Déplace la tête de lecture au curseur
    file.read(chunk.data(), static_cast<std::streamsize>(chunk.size())); // Lis le chunk
    chunk.resize(file.gcount());

    const auto nl = chunk.rfind('\n'); // supprime tout après le dernier retour à la ligne pour ne pas envoyer de ligne incomplète
    chunk.resize(nl == std::string::npos ? 0 : nl + 1); // si pas de \n alors on renvoie rien pour attendre la ligne complète

    const std::uint64_t next = cursor + chunk.size(); // nouveau curseur, sans compter la ligne incomplète
    static const std::regex ansi("\x1B(\\[[0-9;]*[A-Za-z]|c)");
    return {chunk, next, reset};//std::regex_replace(chunk, ansi, ""), next, reset};

}

std::uint64_t ProjectRoom::getLogSize() const {
    const auto path = EXPORT_PATH / std::to_string(_roomId) / "watch.log";
    std::error_code ec;
    const std::uint64_t size = std::filesystem::file_size(path, ec);
    if(ec) return 0; // pas encore de log 
    return size;
}