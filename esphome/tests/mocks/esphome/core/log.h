#pragma once

// No-op logging macros for native testing
#define ESP_LOGE(tag, ...) do {} while(0)
#define ESP_LOGW(tag, ...) do {} while(0)
#define ESP_LOGI(tag, ...) do {} while(0)
#define ESP_LOGD(tag, ...) do {} while(0)
#define ESP_LOGV(tag, ...) do {} while(0)
#define ESP_LOGVV(tag, ...) do {} while(0)
#define ESP_LOGCONFIG(tag, ...) do {} while(0)
#define ESP_LOG_BUFFER_HEXDUMP(tag, buf, len, level) do {} while(0)

// ESP log levels (referenced by ESP_LOG_BUFFER_HEXDUMP)
#define ESP_LOG_INFO 0
