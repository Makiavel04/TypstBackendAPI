#pragma once
#include <filesystem>
#include <vector>
#include <mutex>

class DockerHandler {
public:
    DockerHandler(const int& id, const std::filesystem::path& workDir, const std::filesystem::path& outDir);
    ~DockerHandler();

    void startContainer();
    void stopContainer();
    void startWatching(const std::filesystem::path& mainFile);
    void restartWatching(const std::filesystem::path& mainFile);
    void stopWatching();

    bool runDockerCommand(const std::vector<std::string>& command);

    std::vector<std::string> getStartCommand() const;
    std::vector<std::string> getStopCommand() const;
    std::vector<std::string> getWatchCommand(const std::filesystem::path& mainFile) const;
    std::vector<std::string> getStopWatchCommand() const;

    std::string getContainerName() const;
private:
    int _containerId;
    std::filesystem::path _workDir;
    std::filesystem::path _outDir;

    bool _isStarted;
    bool _isWatching;

    std::recursive_mutex _mutex;
};