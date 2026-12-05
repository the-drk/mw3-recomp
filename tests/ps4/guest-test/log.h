// The test's stand-in for runtime/log.h: lines go to the results file.
#pragma once
void report(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
#define LOGI(...) report(__VA_ARGS__)
#define LOGW(...) report(__VA_ARGS__)
#define LOGE(...) report(__VA_ARGS__)
