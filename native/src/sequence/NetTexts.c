/* The texts of the network battle's screens. */
#include "NetTexts.h"

#include <string.h>

#include "sequence/ScreenManager.h"
#include "system/DiscFiles.h"
#include "system/Language.h"
#include "system/MessageText.h"

enum { LANGUAGES = 5 };

/* English, French, Spanish, German, Italian */
static const char *const s_text[NET_TEXTS][LANGUAGES] = {
    [NT_LOBBY] = { "LOBBY", "SALON", "SALA", "LOBBY", "SALA" },
    [NT_READY] = { "READY", "PRÊT", "LISTO", "BEREIT", "PRONTO" },
    [NT_NOT_READY] = { "NOT READY", "PAS PRÊT", "NO LISTO", "NICHT BEREIT", "NON PRONTO" },
    [NT_START] = { "START RACE", "LANCER COURSE", "EMPEZAR", "RENNEN STARTEN", "AVVIA GARA" },
    [NT_LEAVE] = { "LEAVE", "QUITTER", "SALIR", "VERLASSEN", "ESCI" },
    [NT_LEAVE_GAME] = { "LEAVE GAME", "QUITTER LA PARTIE", "SALIR DE LA PARTIDA", "SPIEL VERLASSEN", "ESCI DALLA PARTITA" },
    [NT_QUIT_RACE] = { "QUIT RACE", "ARRÊTER LA COURSE", "TERMINAR CARRERA", "RENNEN BEENDEN", "TERMINA GARA" },
    [NT_HOST] = { "HOST", "HÔTE", "ANFITRIÓN", "HOST", "HOST" },
    [NT_JOINING] = { "Entering the race...", "Accès à la course...", "Entrando en la carrera...",
                     "Rennen wird betreten...", "Ingresso nella gara..." },
    [NT_OPEN_PLACE] = { "Open", "Libre", "Libre", "Frei", "Libero" },
    [NT_TIME_UP] = { "TIME UP", "TEMPS ÉCOULÉ", "TIEMPO AGOTADO", "ZEIT ABGELAUFEN", "TEMPO SCADUTO" },
    [NT_LEFT] = { "LEFT", "PARTI", "SE FUE", "VERLASSEN", "USCITO" },
    [NT_NOW_RACING] = { "RACING", "EN COURSE", "EN CARRERA", "IM RENNEN", "IN GARA" },
    [NT_FULL_NOW] = { "FULL", "COMPLET", "COMPLETA", "VOLL", "AL COMPLETO" },
    [NT_PLAYERS] = { "Players", "Joueurs", "Jugadores", "Spieler", "Giocatori" },

    [NT_HELP_HOST] = { "Host a race on the local network.", "Héberger une course sur le réseau local.",
                       "Crea una carrera en la red local.", "Ein Rennen im lokalen Netzwerk ausrichten.",
                       "Ospita una gara sulla rete locale." },
    [NT_HELP_SEARCH] = { "Search the local network for a race.", "Rechercher une course sur le réseau local.",
                         "Busca una carrera en la red local.", "Im lokalen Netzwerk nach einem Rennen suchen.",
                         "Cerca una gara sulla rete locale." },
    [NT_HELP_BACK] = { "Return to the previous screen.", "Revenir à l'écran précédent.", "Vuelve a la pantalla anterior.",
                       "Zum vorherigen Bildschirm zurück.", "Torna alla schermata precedente." },
    [NT_HELP_ENTER] = { "Enter this race.", "Participer à cette course.", "Participa en esta carrera.",
                        "An diesem Rennen teilnehmen.", "Partecipa a questa gara." },
    [NT_HELP_RACING] = { "This race is on. It opens again when it is over.",
                         "La course est en cours. Elle rouvrira une fois terminée.",
                         "La carrera está en curso. Se abrirá de nuevo al terminar.",
                         "Das Rennen läuft. Danach ist es wieder offen.",
                         "La gara è in corso. Si riaprirà al termine." },
    [NT_HELP_FULL] = { "This race has four players already.", "Cette course compte déjà quatre joueurs.",
                       "Esta carrera ya tiene cuatro jugadores.", "Dieses Rennen hat schon vier Spieler.",
                       "Questa gara ha già quattro giocatori." },
    [NT_HELP_VERSION] = { "The host has another version of the game.", "L'hôte a une autre version du jeu.",
                          "El anfitrión tiene otra versión del juego.", "Der Host hat eine andere Version des Spiels.",
                          "L'host ha un'altra versione del gioco." },
    [NT_HELP_ALONE] = { "Waiting for other players to enter...", "En attente d'autres joueurs...",
                        "Esperando a otros jugadores...", "Warten auf weitere Spieler...",
                        "In attesa di altri giocatori..." },
    [NT_HELP_NOT_READY] = { "The race can start once every player is ready.",
                            "La course peut commencer quand tous sont prêts.",
                            "La carrera puede empezar cuando todos estén listos.",
                            "Das Rennen kann starten, wenn alle bereit sind.",
                            "La gara può iniziare quando tutti sono pronti." },
    [NT_HELP_START] = { "Every player is ready. Start the race.", "Tous les joueurs sont prêts. Lancez la course.",
                        "Todos están listos. Empieza la carrera.", "Alle sind bereit. Rennen starten.",
                        "Tutti sono pronti. Avvia la gara." },
    [NT_HELP_READY] = { "Tell the host that you are ready to race.", "Indiquer à l'hôte que vous êtes prêt.",
                        "Avisa al anfitrión de que estás listo.", "Dem Host melden, dass du bereit bist.",
                        "Comunica all'host che sei pronto." },
    [NT_HELP_READY_HOST] = { "Tell the others that you are ready to race.", "Indiquer aux autres que vous êtes prêt.",
                             "Avisa a los demás de que estás listo.", "Den anderen melden, dass du bereit bist.",
                             "Comunica agli altri che sei pronto." },
    [NT_HELP_IS_READY] = { "Waiting for the host to start the race...", "En attente du départ donné par l'hôte...",
                           "Esperando a que el anfitrión empiece...", "Warten, bis der Host das Rennen startet...",
                           "In attesa che l'host avvii la gara..." },
    [NT_HELP_MACHINE] = { "Choose your machine.", "Choisir votre véhicule.", "Elige tu máquina.",
                          "Dein Fahrzeug wählen.", "Scegli il tuo veicolo." },
    [NT_HELP_COURSE] = { "Choose the course.", "Choisir le circuit.", "Elige el circuito.", "Die Strecke wählen.",
                         "Scegli il circuito." },
    [NT_HELP_CLASS] = { "Choose the class every machine has to be of.", "Choisir la classe imposée à tous les véhicules.",
                        "Elige el tipo que deben tener todas las máquinas.", "Die Klasse wählen, die für alle gilt.",
                        "Scegli la categoria valida per tutti i veicoli." },
    [NT_HELP_HANDICAP] = { "The further behind a machine is, the faster it gets.",
                           "Plus un véhicule est loin derrière, plus il accélère.",
                           "Cuanto más atrás va una máquina, más corre.",
                           "Je weiter ein Fahrzeug zurückliegt, desto schneller wird es.",
                           "Più un veicolo è indietro, più diventa veloce." },
    [NT_HELP_LEAVE] = { "Leave this race.", "Quitter cette course.", "Sal de esta carrera.", "Dieses Rennen verlassen.",
                        "Esci da questa gara." },
    [NT_HELP_PICK] = { "Take this machine.", "Prendre ce véhicule.", "Toma esta máquina.", "Dieses Fahrzeug nehmen.",
                       "Prendi questo veicolo." },
    [NT_HELP_COLOUR] = { "Change the colour.", "Changer la couleur.", "Cambia el color.", "Die Farbe ändern.",
                         "Cambia il colore." },
    [NT_HELP_GEARS] = { "Automatic or manual transmission.", "Transmission automatique ou manuelle.",
                        "Transmisión automática o manual.", "Automatik oder Schaltgetriebe.",
                        "Cambio automatico o manuale." },
    [NT_HELP_LOBBY] = { "Return to the lobby.", "Revenir au salon.", "Vuelve a la sala.", "Zurück zur Lobby.",
                        "Torna alla sala." },

    /* (on a phone) */
    [NT_HELP_HOST_NEAR] = { "Host a race over Wi-Fi or Bluetooth.", "Héberger une course en Wi-Fi ou Bluetooth.",
                            "Crea una carrera por Wi-Fi o Bluetooth.", "Ein Rennen über WLAN oder Bluetooth ausrichten.",
                            "Ospita una gara via Wi-Fi o Bluetooth." },
    [NT_HELP_SEARCH_NEAR] = { "Search for a race over Wi-Fi and Bluetooth.",
                              "Rechercher une course en Wi-Fi et Bluetooth.",
                              "Busca una carrera por Wi-Fi y Bluetooth.",
                              "Über WLAN und Bluetooth nach einem Rennen suchen.",
                              "Cerca una gara via Wi-Fi e Bluetooth." },

    [NT_NO_NETWORK] = { "There is no network to play on.\nPlease check the connection.",
                        "Aucun réseau disponible.\nVérifiez la connexion.",
                        "No hay ninguna red disponible.\nComprueba la conexión.",
                        "Es ist kein Netzwerk verfügbar.\nBitte überprüfe die Verbindung.",
                        "Nessuna rete disponibile.\nControlla la connessione." },
    [NT_HOST_LEFT] = { "The host has left.", "L'hôte est parti.", "El anfitrión se ha ido.", "Der Host ist gegangen.",
                       "L'host è uscito." },
    [NT_LOST] = { "The connection to the host was lost.", "La connexion avec l'hôte a été perdue.",
                  "Se ha perdido la conexión con el anfitrión.", "Die Verbindung zum Host ist abgebrochen.",
                  "La connessione con l'host è stata persa." },
    [NT_FULL] = { "This race is full.", "Cette course est complète.", "Esta carrera está completa.",
                  "Dieses Rennen ist voll.", "Questa gara è al completo." },
    [NT_RACING] = { "This race has already started.", "Cette course a déjà commencé.", "Esta carrera ya ha empezado.",
                    "Dieses Rennen läuft bereits.", "Questa gara è già iniziata." },
    [NT_VERSION] = { "The host has another version of the game.", "L'hôte a une autre version du jeu.",
                     "El anfitrión tiene otra versión del juego.", "Der Host hat eine andere Version des Spiels.",
                     "L'host ha un'altra versione del gioco." },
    [NT_WAITING] = { "Waiting for the other players...", "En attente des autres joueurs...",
                     "Esperando a los otros jugadores...", "Warten auf die anderen Spieler...",
                     "In attesa degli altri giocatori..." },
};

const char *NetTexts_Get(NetText text)
{
    int language = GetLanguage();

    return s_text[text][language >= LANG_FRENCH && language <= LANG_ITALIAN ? language - LANG_ENGLISH : 0];
}

/* ---- the game's messages ---- */
static char *put_char(char *p, const char *end, uint32_t c)
{
    if (end - p < 4)
        return p;
    if (c < 0x80) {
        *p++ = (char)c;
    } else if (c < 0x800) {
        *p++ = (char)(0xc0 | c >> 6);
        *p++ = (char)(0x80 | (c & 0x3f));
    } else {
        *p++ = (char)(0xe0 | c >> 12);
        *p++ = (char)(0x80 | (c >> 6 & 0x3f));
        *p++ = (char)(0x80 | (c & 0x3f));
    }
    return p;
}

/* The character that has the glyph: the font's own table the other way round. */
static uint32_t char_of(const DiscMessageFile *file, int font, int glyph)
{
    const DiscMsgFont *f = &file->font[font];
    const DiscMsgMap *map = (const DiscMsgMap *)((const uint8_t *)file + f->map16);

    for (int i = 0; i < f->map16Num; i++)
        if (map[i].glyph == glyph)
            return map[i].code;
    return '?';
}

/* Reading a message takes a search through all of them, and the screens ask for the same few in every tick. */
const char *NetTexts_Message(int id)
{
    enum { KEPT = 96 };
    static CMessageText s_messages;
    static struct { int id; char text[160]; } s_kept[KEPT];
    static int s_next;
    const DiscMessageFile *file = g_messageText;
    const int16_t *code;
    char *p, *end;
    int font, at;

    if (!file)
        return "";
    if (s_messages.hdr != file) {
        CMessageText_Init(&s_messages);
        AttachMessageFile(&s_messages, file);
        memset(s_kept, 0, sizeof s_kept);
        s_next = 0;
    }
    for (int i = 0; i < KEPT; i++)
        if (s_kept[i].id == id)
            return s_kept[i].text;
    at = s_next++ % KEPT;
    s_kept[at].id = id;
    p = s_kept[at].text;
    end = p + sizeof s_kept[at].text;
    *p = 0;
    if (!HasMessage(&s_messages, id))
        return p;
    code = FindMessageText(&s_messages, id);
    font = *code++;
    if (font < 0 || font >= file->nfont)
        return p;
    for (; *code; code++) {
        if (*code == MSG_NEWLINE)
            p = put_char(p, end, '\n');
        else if (*code > 0)
            p = put_char(p, end, char_of(file, font, *code));
    }
    *p = 0;
    return s_kept[at].text;
}
