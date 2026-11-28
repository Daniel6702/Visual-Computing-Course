#include "app/config_file.hpp"
#include "app/config_fields.hpp"
#include <cmath>
#include <limits>
#include <set>
#include <stdexcept>

using namespace std;
using namespace cv;

static int readSetting(FileNode node, string name, int) {
    if (!node.isInt()) throw runtime_error("Expected integer for '" + name + "'");
    return (int)node;
}

static float readSetting(FileNode node, string name, float) {
    if (!node.isInt() && !node.isReal()) throw runtime_error("Expected number for '" + name + "'");
    double value = node.real();
    if (!isfinite(value) || abs(value) > numeric_limits<float>::max())
        throw runtime_error("Invalid numeric value for '" + name + "'");
    return (float)value;
}

static string readSetting(FileNode node, string name, string) {
    if (!node.isString()) throw runtime_error("Expected quoted string for '" + name + "'");
    return (string)node;
}

AppConfig loadConfigFile(string filename, AppConfig defaults) {
    FileStorage file(filename, FileStorage::READ);
    if (!file.isOpened()) throw runtime_error("Cannot open configuration: " + filename);
    FileNode settings = file["app_config"];
    if (settings.empty()) settings = file.root();
    if (!settings.isMap()) throw runtime_error("Configuration must be a YAML mapping: " + filename);

    set<string> allowed;
#define ADD_FIELD(type, name) allowed.insert(#name);
    APP_CONFIG_FIELDS(ADD_FIELD)
#undef ADD_FIELD
    for (auto entry = settings.begin(); entry != settings.end(); ++entry) {
        string name = (*entry).name();
        if (!allowed.count(name)) throw runtime_error("Unknown configuration parameter: " + name);
    }

    AppConfig config = defaults;
#define READ_FIELD(type, name) \
    { FileNode value = settings[string(#name)]; if (!value.empty()) config.name = readSetting(value, #name, config.name); }
    APP_CONFIG_FIELDS(READ_FIELD)
#undef READ_FIELD
    return config;
}

void writeAppConfig(FileStorage& file, AppConfig config) {
    file << "app_config" << "{";
#define WRITE_FIELD(type, name) file << #name << config.name;
    APP_CONFIG_FIELDS(WRITE_FIELD)
#undef WRITE_FIELD
    file << "}";
}
