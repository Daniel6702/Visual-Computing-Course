#pragma once

#include "app/config.hpp"
#include <opencv2/core/persistence.hpp>
#include <string>

using namespace std;
using namespace cv;

// Load a YAML file as overrides on top of getConfig() defaults.
// Also accepts session.yml files with settings nested under app_config.
AppConfig loadConfigFile(string filename, AppConfig config);

// Save the settings used for a recording or experiment.
void writeAppConfig(FileStorage& file, AppConfig config);
