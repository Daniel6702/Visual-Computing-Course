#pragma once

#include "app/config.hpp"
#include <opencv2/core/persistence.hpp>
#include <string>

// Load a YAML file as overrides on top of getConfig() defaults.
// Also accepts session.yml files with settings nested under app_config.
AppConfig loadConfigFile(std::string filename, AppConfig defaults);

// Used by the session recorder, so config reading and writing share one field list.
void writeAppConfig(cv::FileStorage& file, AppConfig config);
