#include "Interno.h"
#include <esp_partition.h>
#include <esp_spiffs.h>

Interno::Consulta Interno::consultar() {
    const auto* particao = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
    if (!particao) return {};

    Consulta resultado = {{}, particao->size};
    const auto* nome = particao->label;
    const bool montado = esp_spiffs_mounted(nome);
    if (!montado) {
        esp_vfs_spiffs_conf_t config = {};
        config.base_path = "/spiffs";
        config.partition_label = nome;
        config.max_files = 1;
        config.format_if_mount_failed = false;
        if (esp_vfs_spiffs_register(&config) != ESP_OK) return resultado;
    }
    size_t total = 0, usado = 0;
    if (esp_spiffs_info(nome, &total, &usado) == ESP_OK && total <= particao->size) {
        resultado.arquivos = {total, usado};
    }
    if (!montado) esp_vfs_spiffs_unregister(nome);
    return resultado;
}
