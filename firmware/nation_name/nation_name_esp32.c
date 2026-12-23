/*
 * Wrapper ESP-IDF : lit la MAC WiFi STA du module et délègue à nation_name().
 */
#include "esp_err.h"
#include "esp_mac.h"

#include "nation_name.h"

int nation_name_from_device(char *out, size_t cap)
{
    uint8_t mac[6];
    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) != ESP_OK) {
        return -3;
    }
    return nation_name(mac, out, cap);
}
