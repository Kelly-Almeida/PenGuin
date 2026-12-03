#include "som.h"

#include <stdio.h>
#include <string.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>

/* Estado do módulo: só existe uma música tocando por vez. */
static bool audio_ok = false;
static ALLEGRO_AUDIO_STREAM *musica = NULL;
static char musica_atual[256] = "";

bool som_init(void) {
    if (!al_install_audio()) {
        fprintf(stderr, "Aviso: não foi possível iniciar o áudio, o jogo vai rodar sem som.\n");
        return false;
    }
    if (!al_init_acodec_addon()) {
        fprintf(stderr, "Aviso: não foi possível iniciar os codecs de áudio, o jogo vai rodar sem som.\n");
        al_uninstall_audio();
        return false;
    }
    /* Cria a "voz" e o mixer padrão; as músicas e os efeitos são ligados nesse mixer. */
    if (!al_reserve_samples(SOM_MAX_EFEITOS)) {
        fprintf(stderr, "Aviso: não foi possível abrir o dispositivo de áudio, o jogo vai rodar sem som.\n");
        al_uninstall_audio();
        return false;
    }
    audio_ok = true;
    return true;
}

void musica_parar(void) {
    if (musica) {
        al_destroy_audio_stream(musica);   /* também desliga do mixer */
        musica = NULL;
    }
    musica_atual[0] = '\0';
}

void musica_tocar(const char *caminho, bool loop) {
    if (!audio_ok) return;

    /* mesma música e ainda tocando: deixa continuar */
    if (musica && strcmp(musica_atual, caminho) == 0 && al_get_audio_stream_playing(musica))
        return;

    musica_parar();

    /* stream: lê o arquivo aos pouquinhos (4 buffers de 2048 amostras) em vez de carregar
     * a música inteira na memória, que é o certo para arquivos longos. */
    musica = al_load_audio_stream(caminho, 4, 2048);
    if (!musica) {
        fprintf(stderr, "Aviso: não foi possível abrir a música %s\n", caminho);
        return;
    }

    al_set_audio_stream_playmode(musica, loop ? ALLEGRO_PLAYMODE_LOOP : ALLEGRO_PLAYMODE_ONCE);
    if (!al_attach_audio_stream_to_mixer(musica, al_get_default_mixer())) {
        fprintf(stderr, "Aviso: não foi possível tocar a música %s\n", caminho);
        al_destroy_audio_stream(musica);
        musica = NULL;
        return;
    }
    snprintf(musica_atual, sizeof(musica_atual), "%s", caminho);
}

void som_destroy(void) {
    if (!audio_ok) return;
    musica_parar();
    al_uninstall_audio();
    audio_ok = false;
}
