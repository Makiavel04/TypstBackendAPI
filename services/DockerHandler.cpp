#include "services/DockerHandler.h"
#include <unistd.h>
#include <drogon/drogon.h>
#include <sys/wait.h>

DockerHandler::DockerHandler(const int& id, const std::filesystem::path& workDir, const std::filesystem::path& outDir) 
    : _containerId(id), _workDir(workDir), _outDir(outDir), _isStarted(false), _isWatching(false) {}

DockerHandler::~DockerHandler() {
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    if(_isWatching) {
        stopWatching();
    }
    if(_isStarted) {
        stopContainer();
    }
}

void DockerHandler::startContainer() {
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    if(!_isStarted && runDockerCommand(getStartCommand())){
        LOG_INFO << "[DOCKER] Starting container for room " << _containerId;
        _isStarted = true;
    }else{
        LOG_ERROR << "[DOCKER] Failed to start container for room " << _containerId;
    }
}


void DockerHandler::stopContainer() {
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    if(_isStarted && runDockerCommand(getStopCommand())){
        LOG_INFO << "[DOCKER] Stopping container for room " << _containerId;
        _isStarted = false;
        _isWatching = false;
    }else{
        LOG_ERROR << "[DOCKER] Failed to stop container for room " << _containerId;
    }
}

void DockerHandler::startWatching(const std::filesystem::path& mainFile) {
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    if(!_isWatching && runDockerCommand(getWatchCommand(mainFile))){
        LOG_INFO << "[DOCKER] Starting watching for room " << _containerId;
        _isWatching = true;
    }else{
        LOG_ERROR << "[DOCKER] Failed to start watching for room " << _containerId;
    }
}

void DockerHandler::restartWatching(const std::filesystem::path& mainFile) {
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    if(_isWatching) {
        stopWatching();
    }
    startWatching(mainFile);
}

void DockerHandler::stopWatching() {
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    if(_isWatching && runDockerCommand(getStopWatchCommand())){
        LOG_INFO << "[DOCKER] Stopping watching for room " << _containerId;
        _isWatching = false;
    }else{
        LOG_ERROR << "[DOCKER] Failed to stop watching for room " << _containerId;
    }
}

std::vector<std::string> DockerHandler::getStartCommand() const{
    /*
    docker run -d --name "typst_room_${ROOM_ID}" \
        --entrypoint sleep \
        --network none --read-only --tmpfs /tmp \
        --cap-drop ALL --security-opt no-new-privileges \
        --pids-limit 128 --memory 512m --cpus 1 \
        --user "$(id -u):$(id -g)" \
        --mount type=bind,src=./in,dst=/work,readonly \
        --mount type=bind,src=./out,dst=/out \
        ghcr.io/typst/typst:latest infinity
    */
    std::vector<std::string> args = {
        "docker", "run", "-d",
        "--name", getContainerName(),
        "--entrypoint", "sleep",
        "--network", "none",
        "--read-only",
        "--tmpfs", "/tmp",
        "--cap-drop", "ALL",
        "--security-opt", "no-new-privileges",
        "--pids-limit", "128",
        "--memory", "512m",
        "--cpus", "1",
        "--user", std::to_string(::getuid()) + ":" + std::to_string(::getgid()),
        "--mount", "type=bind,src=" + std::filesystem::weakly_canonical(_workDir).string() + ",dst=/work,readonly",
        "--mount", "type=bind,src=" + std::filesystem::weakly_canonical(_outDir).string() + ",dst=/out",
        "ghcr.io/typst/typst:latest",
        "infinity"
    };
    return args;
};


std::vector<std::string> DockerHandler::getStopCommand() const{
    /*
    docker rm -f "typst_room_${ROOM_ID}"
    */
    std::vector<std::string> args = {
        "docker", "rm", "-f", getContainerName()
    };

    return args;
}

std::vector<std::string> DockerHandler::getWatchCommand(const std::filesystem::path& mainFile) const{
    /*
    docker exec -d "typst_room_${ROOM_ID}" \
        typst watch --root /work /work/main.typ /out/main.pdf
    */
   std::vector<std::string> args = {
        "docker", "exec", "-d", getContainerName(),
        "sh", "-c",
        //"typst", "watch",
        "exec typst watch --root /work --diagnostic-format short \"$1\" /out/project.pdf > /out/watch.log 2>&1",
        "sh",                          // devient $0
        "/work/" + mainFile.string()   // devient $1
        // "--root", "/work",
        // "/work/" + mainFile.string(),
        // "/out/project.pdf"
    };

    return args;

}

std::vector<std::string> DockerHandler::getStopWatchCommand() const{
    /*
    sudo docker exec "typst_room_${ROOM_ID}" pkill -f "typst watch"
    */
    std::vector<std::string> args = {
        "docker", "exec", getContainerName(),
        "pkill", "-f", "typst watch"
    };

    return args;
}

std::string DockerHandler::getContainerName() const {
    return "typst_container_" + std::to_string(_containerId);
}

bool DockerHandler::runDockerCommand(const std::vector<std::string>& command){
    if(!command.empty()){
        pid_t pid = fork();
        if (pid == 0) {
            // Child process
            std::vector<char*> args;
            for (const auto& arg : command) {
                args.push_back(const_cast<char*>(arg.c_str())); 
            }
            args.push_back(nullptr); //nullptr indique la fin
            execvp(args[0], args.data());
            ::exit(127); // Reprend la main que si erreur dans execvp
        }

        int status = 0;
        if (waitpid(pid, &status, 0) < 0) {
            return false;
        }
        if(WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            return true;
        }else{
            return false;
        }
    }
    return false;
}