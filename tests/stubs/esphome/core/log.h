#pragma once
#include <cstdio>
#include <string>
#include <vector>
inline std::vector<std::string> test_logs;
#define ESP_LOGI(tag, fmt, ...) do { char line[1024]; std::snprintf(line,sizeof(line),fmt,##__VA_ARGS__); test_logs.emplace_back(line); } while(0)

#define ESP_LOGE ESP_LOGI

#define ESP_LOGW ESP_LOGI
