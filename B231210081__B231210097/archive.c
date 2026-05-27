/*
 * Modul: archive.c
 * Gelistiren: Umut Arda Vural
 * Amac: -b parametresi ile birden fazla metin dosyasini .sau formatinda birlestirme.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include "archive.h"

// Abdullah Anil: Binary (zararli) dosyalari engellemek icin ASCII kontrol fonksiyonu yazildi.
int is_ascii_file(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) return 0;
    
    int ch;
    while ((ch = fgetc(f)) != EOF) {
        if (ch > 127 || ch == '\0') {
            fclose(f);
            return 0; 
        }
    }
    fclose(f);
    return 1; 
}

int archive_files(int argc, char *argv[]) {
    char *output_filename = "a.sau"; // Umut Arda: Varsayilan arsiv adi atandi.
    char *input_files[32];           
    int file_count = 0;

    // Umut Arda: Argumanlar arasindan dosyalar ve -o parametresi ayiklandi.
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 < argc) {
                output_filename = argv[i + 1];
                break;
            } else {
                printf("Hata: -o parametresinden sonra arsiv adi girilmedi!\n");
                return 1;
            }
        } else {
            if (file_count < 32) {
                input_files[file_count] = argv[i];
                file_count++;
            } else {
                // Abdullah Anil: 32 dosya siniri asilirsa program durdurulur.
                printf("Hata: Maksimum 32 dosya eklenebilir!\n");
                return 1; 
            }
        }
    }

    if (file_count == 0) {
        printf("Hata: Arsivlenecek hicbir dosya belirtilmedi!\n");
        return 1;
    }

    struct stat file_stat;
    long total_size = 0;
    char metadata[8192] = ""; 
    char temp[256];

    // Umut Arda: Dosya izinleri, isimleri ve boyutlari cekilip metadata formatina isleniyor.
    for (int i = 0; i < file_count; i++) {
        if (stat(input_files[i], &file_stat) == 0) {
            if (!is_ascii_file(input_files[i])) {
                printf("\"%s giris dosyasinin formati uyumsuzdur!\"\n", input_files[i]);
                return 1; 
            }
            mode_t perms = file_stat.st_mode & 0777; 
            long size = file_stat.st_size;
            total_size += size;

            sprintf(temp, "|%s,%04o,%ld", input_files[i], perms, size);
            strcat(metadata, temp);
        } else {
            printf("Hata: '%s' dosyasi bulunamadi!\n", input_files[i]);
            return 1;
        }
    }
    strcat(metadata, "|"); 

    // Abdullah Anil: Toplam boyut 200 MB kontrolu yapildi.
    if (total_size > 200 * 1024 * 1024) {
        printf("Hata: Giris dosyalarinin toplam boyutu 200 MB'i gecemez!\n");
        return 1;
    }

    int out_fd = open(output_filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out_fd < 0) {
        perror("Hata: Arsiv dosyasi olusturulamadi");
        return 1;
    }

    // Umut Arda: İlk 10 bayta uzunluk yazildi ve metadata arsive eklendi.
    char header[11];
    int metadata_size = strlen(metadata);
    sprintf(header, "%010d", metadata_size); 
    write(out_fd, header, 10);
    write(out_fd, metadata, metadata_size);

    char buffer[4096];
    int bytes_read;
    
    // Abdullah Anil: Dosya icerikleri ayiracsiz sekilde peş peşe arsive eklendi.
    for (int i = 0; i < file_count; i++) {
        int in_fd = open(input_files[i], O_RDONLY);
        if (in_fd >= 0) {
            while ((bytes_read = read(in_fd, buffer, sizeof(buffer))) > 0) {
                write(out_fd, buffer, bytes_read);
            }
            close(in_fd);
        }
    }

    close(out_fd);
    printf("Basarili! %s arsivi olusturuldu.\n", output_filename);
    return 0;
}
