/*
 * Modul: tarsau.c (Ana Giris Noktasi)
 * Gelistiren: Umut Arda Vural & Abdullah Anil Cobaner
 * Amac: Terminal parametrelerini yakalama ve ilgili modullere yonlendirme.
 */

#include <stdio.h>
#include <string.h>
#include "archive.h"
#include "extract.h"

int main(int argc, char *argv[]) {
    // Umut Arda: Arguman sayisi en az 2 olmali, yoksa kullanim bilgisi basilir.
    if (argc < 2) {
        printf("Kullanim: %s -b [dosyalar] -o [arsiv_adi] VEYA %s -a [arsiv.sau] [dizin]\n", argv[0], argv[0]);
        return 1;
    }

    // Abdullah Anil: Parametreye gore arsivleme veya cikarma islemine dallanma yapildi.
    if (strcmp(argv[1], "-b") == 0) {
        return archive_files(argc, argv);
    } 
    else if (strcmp(argv[1], "-a") == 0) {
        return extract_archive(argc, argv);
    } 
    else {
        printf("Hata: Bilinmeyen parametre '%s'\n", argv[1]);
        return 1;
    }
}
