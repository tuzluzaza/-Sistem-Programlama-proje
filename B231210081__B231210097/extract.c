/*
 * Modul: extract.c
 * Gelistiren: Abdullah Anil Cobaner
 * Amac: -a parametresi ile arsivi okumak ve dosyalari orijinal izinleriyle disari aktarmak.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include "extract.h"

int extract_archive(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Hata: -a parametresinden sonra arsiv dosyasi adi girilmelidir!\n");
        return 1;
    }

    char *archive_name = argv[2];
    char *target_dir = NULL;

    // Umut Arda: Dizin belirtilmisse once o dizin var mi diye bakilir, yoksa olusturulur.
    if (argc >= 4) {
        target_dir = argv[3];
        struct stat st = {0};
        if (stat(target_dir, &st) == -1) {
            mkdir(target_dir, 0700);
        }
    }

    // Abdullah Anil: Girilen dosyanin .sau uzantili olup olmadigi kontrol edildi.
    char *ext = strrchr(archive_name, '.');
    if (!ext || strcmp(ext, ".sau") != 0) {
        printf("'Arsiv dosyasi uygunsuz veya bozuk!'\n");
        return 1;
    }

    int in_fd = open(archive_name, O_RDONLY);
    if (in_fd < 0) {
        printf("'Arsiv dosyasi uygunsuz veya bozuk!'\n");
        return 1;
    }

    // Umut Arda: Ilk 10 bayt okunarak organizasyon(metadata) metninin uzunlugu hesaplandi.
    char header[11] = {0};
    if (read(in_fd, header, 10) != 10) {
        printf("'Arsiv dosyasi uygunsuz veya bozuk!'\n");
        close(in_fd);
        return 1;
    }
    int metadata_size = atoi(header);

    if (metadata_size <= 0) {
        printf("'Arsiv dosyasi uygunsuz veya bozuk!'\n");
        close(in_fd);
        return 1;
    }

    char *metadata = malloc(metadata_size + 1);
    if (read(in_fd, metadata, metadata_size) != metadata_size) {
        printf("Hata: Metadata okunamadi!\n");
        free(metadata); close(in_fd); return 1;
    }
    metadata[metadata_size] = '\0';

    char *ptr = metadata;
    if (*ptr == '|') ptr++;

    // Abdullah Anil: String ayiklama islemleri basliyor, virguller ve cizgiler parse ediliyor.
    while (*ptr != '\0') {
        char filename[256] = {0};
        mode_t perms;
        long size;

        char *comma1 = strchr(ptr, ',');
        if (!comma1) break;
        strncpy(filename, ptr, comma1 - ptr);

        char *comma2 = strchr(comma1 + 1, ',');
        if (!comma2) break;
        char perm_str[16] = {0};
        strncpy(perm_str, comma1 + 1, comma2 - (comma1 + 1));
        perms = strtol(perm_str, NULL, 8);

        char *pipe = strchr(comma2 + 1, '|');
        if (!pipe) break;
        char size_str[32] = {0};
        strncpy(size_str, comma2 + 1, pipe - (comma2 + 1));
        size = atol(size_str);

        char full_path[512];
        if (target_dir) {
            sprintf(full_path, "%s/%s", target_dir, filename);
        } else {
            strcpy(full_path, filename);
        }

        // Umut Arda: Orijinal izinlerle dosya olusturuldu (fchmod ile ekstra guvenlik saglandi).
        int out_fd = open(full_path, O_WRONLY | O_CREAT | O_TRUNC, perms);
        if (out_fd >= 0) {
            fchmod(out_fd, perms); 
            
            char buffer[4096];
            long bytes_left = size;
            while (bytes_left > 0) {
                int to_read = (bytes_left < (long)sizeof(buffer)) ? bytes_left : (long)sizeof(buffer);
                int bytes_read = read(in_fd, buffer, to_read);
                if (bytes_read <= 0) break;
                write(out_fd, buffer, bytes_read);
                bytes_left -= bytes_read;
            }
            close(out_fd);
        }

        ptr = pipe + 1; 
    }

    free(metadata);
    close(in_fd);
    printf("Basarili! %s arsivindeki dosyalar cikarildi.\n", archive_name);
    return 0;
}
