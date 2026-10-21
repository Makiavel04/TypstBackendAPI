#include "controllers/projectRoom.h"
#include "controllers/socketRoomController.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include "utils/jsonHelper.h"
ProjectRoom::ProjectRoom(int id)
    :_roomId(id),_path(ProjectRoom::PROJECTS_PATH + "/" + std::to_string(id)),_mainFile("main.typst"),_diffs(),_mutex(),_timerId(){
    
    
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
            user->send(JsonHelper::buildDiffMessage(diff.diff));
        }
    }
}

void ProjectRoom::addDiff(int userId, std::string filename, std::string diff){
    std::lock_guard<std::mutex> lock(_mutex);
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
        std::lock_guard<std::mutex> lock(_mutex);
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
    std::string tempPatchPath = _path + "/temp.patch";
    std::ofstream patchFile(tempPatchPath);
    if (!patchFile.is_open()) return false;
    patchFile << patch;
    patchFile.close();


    std::string command = "patch -f -N --fuzz=3 --no-backup-if-mismatch -V never -d " + _path + " -p0 -s -u < " + tempPatchPath;
    int result = std::system(command.c_str());

    std::filesystem::remove(tempPatchPath);

    return (result == 0);
}

bool ProjectRoom::fileExists(std::string const & filename) const{
    return std::filesystem::exists(_path+"/"+filename);
}
