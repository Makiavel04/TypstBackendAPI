#pragma once
#include <filesystem>
#include <vector>
#include <mutex>

/**
 * @brief Class for handling Docker container operations.
 * This class provides methods to manage the life cycle of the docker container.
 */
class DockerHandler {
public:
    DockerHandler(const int& id, const std::filesystem::path& workDir, const std::filesystem::path& outDir);
    ~DockerHandler();

    /**
     * @brief Starts the docker container.
     */
    void startContainer();
    /**
     * @brief Stops the docker container.
     */
    void stopContainer();
    /**
     * @brief Restarts the docker container.
     */
    void startWatching(const std::filesystem::path& mainFile);
    /**
     * @brief Restarts the docker container with a new main file.
     */
    void restartWatching(const std::filesystem::path& mainFile);
    /**
     * @brief Stops watching the main file in the docker container.
     */
    void stopWatching();

    /**
     * @brief Runs a command in the docker container.
     * 
     * @param command A vector of strings representing the command and its arguments to run in the container.
     * @return true if the command was executed successfully, false otherwise.
     */
    bool runDockerCommand(const std::vector<std::string>& command);

    /**
     * @brief Retrieves the start command for the docker container.
     * 
     * @return A vector of strings representing the start command and its arguments.
     */
    std::vector<std::string> getStartCommand() const;
    /**
     * @brief Retrieves the stop command for the docker container.
     * 
     * @return A vector of strings representing the stop command and its arguments.
     */
    std::vector<std::string> getStopCommand() const;
    /**
     * @brief Retrieves the command to watch the main file in the docker container.
     * 
     * @param mainFile The path to the main file to watch.
     * @return A vector of strings representing the watch command and its arguments.
     */
    std::vector<std::string> getWatchCommand(const std::filesystem::path& mainFile) const;
    /**
     * @brief Retrieves the command to stop watching the main file in the docker container.
     * 
     * @return A vector of strings representing the stop watch command and its arguments.
     */
    std::vector<std::string> getStopWatchCommand() const;

    /**
     * @brief Retrieves the name of the docker container.
     * 
     * @return A string representing the name of the docker container.
     */
    std::string getContainerName() const;
private:
    /// @brief The ID of the docker container.
    int _containerId;
    /// @brief The working directory for the docker container.
    std::filesystem::path _workDir;
    /// @brief The output directory for the docker container.
    std::filesystem::path _outDir;

    /// @brief Indicates whether the docker container has been started.
    bool _isStarted;
    /// @brief Indicates whether the docker container is currently watching the main file.
    bool _isWatching;

    std::recursive_mutex _mutex;
};