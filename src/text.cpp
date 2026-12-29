// The words of our own windows, in the languages of the disc.

#include "text.h"

#include <array>
#include <string>

#include <rex/setting.h>
#include <rex/settings_registry.h>

namespace condemned {
namespace {

constexpr std::array<Language, 5> kLanguages = {{
    {"1", "English"},
    {"4", "Français"},
    {"3", "Deutsch"},
    {"5", "Español"},
    {"6", "Italiano"},
}};

using Row = std::array<const char*, kLanguages.size()>;

// In the order of Text, each row in the order of kLanguages.
constexpr Row kTexts[] = {
    {"Play", "Jouer", "Spielen", "Jugar", "Gioca"},
    {"Settings", "Paramètres", "Einstellungen", "Ajustes", "Impostazioni"},
    {"Quit", "Quitter", "Beenden", "Salir", "Esci"},
    {"Back", "Retour", "Zurück", "Volver", "Indietro"},
    {"Cancel", "Annuler", "Abbrechen", "Cancelar", "Annulla"},
    {"Launcher", "Lanceur", "Launcher", "Lanzador", "Launcher"},
    {"Quit the game?", "Quitter le jeu ?", "Spiel beenden?", "¿Salir del juego?",
     "Uscire dal gioco?"},
    {"Choose the disc image (ISO) of your own Xbox 360 copy, USA and Europe version. The game "
     "files are copied once and take 3.4 GB. You will not need the image again.",
     "Choisissez l'image disque (ISO) de votre propre copie Xbox 360, version USA et Europe. Les "
     "fichiers du jeu sont copiés une seule fois et occupent 3,4 Go. L'image ne sera plus "
     "nécessaire ensuite.",
     "Wähle das Disc-Abbild (ISO) deiner eigenen Xbox-360-Kopie, Version USA und Europa. Die "
     "Spieldateien werden einmal kopiert und belegen 3,4 GB. Danach wird das Abbild nicht mehr "
     "gebraucht.",
     "Elige la imagen de disco (ISO) de tu propia copia de Xbox 360, versión de EE. UU. y Europa. "
     "Los archivos del juego se copian una sola vez y ocupan 3,4 GB. Después ya no necesitarás la "
     "imagen.",
     "Scegli l'immagine del disco (ISO) della tua copia per Xbox 360, versione USA ed Europa. I "
     "file del gioco vengono copiati una sola volta e occupano 3,4 GB. Dopo l'immagine non servirà "
     "più."},
    {"Choose disc image", "Choisir l'image disque", "Disc-Abbild wählen", "Elegir imagen de disco",
     "Scegli immagine del disco"},
    {"Xbox 360 disc image", "Image disque Xbox 360", "Xbox-360-Disc-Abbild",
     "Imagen de disco de Xbox 360", "Immagine disco Xbox 360"},
    {"All files", "Tous les fichiers", "Alle Dateien", "Todos los archivos", "Tutti i file"},
    {"Checking the disc", "Vérification du disque", "Disc wird geprüft", "Comprobando el disco",
     "Verifica del disco"},
    {"Copying the game files", "Copie des fichiers du jeu", "Spieldateien werden kopiert",
     "Copiando los archivos del juego", "Copia dei file del gioco"},
    {"Language", "Langue", "Sprache", "Idioma", "Lingua"},
    {"Player name", "Nom du joueur", "Spielername", "Nombre del jugador", "Nome del giocatore"},
    {"Mouse sensitivity", "Sensibilité de la souris", "Mausempfindlichkeit",
     "Sensibilidad del ratón", "Sensibilità del mouse"},
    {"Graphics card", "Carte graphique", "Grafikkarte", "Tarjeta gráfica", "Scheda grafica"},
    {"None found", "Aucune trouvée", "Keine gefunden", "No se encontró ninguna", "Nessuna trovata"},
    {"Resolution", "Résolution", "Auflösung", "Resolución", "Risoluzione"},
    {"Smooth edges", "Lissage des contours", "Kantenglättung", "Suavizar bordes", "Bordi levigati"},
    {"Layered light effects", "Effets de lumière superposés", "Überlagerte Lichteffekte",
     "Efectos de luz superpuestos", "Effetti di luce sovrapposti"},
    {"original", "d'origine", "original", "original", "originale"},
    {"Frame rate", "Images par seconde", "Bildrate", "Fotogramas por segundo",
     "Fotogrammi al secondo"},
    {"If the game stutters, choose a lower resolution or frame rate.",
     "Si le jeu saccade, choisissez une résolution ou un nombre d'images plus bas.",
     "Wenn das Spiel ruckelt, wähle eine niedrigere Auflösung oder Bildrate.",
     "Si el juego va a tirones, baja la resolución o los fotogramas.",
     "Se il gioco va a scatti, abbassa la risoluzione o i fotogrammi."},
    {"Without smooth edges and layered light the game runs faster and the phone stays cooler.",
     "Sans le lissage ni les lumières superposées, le jeu est plus rapide et le téléphone chauffe moins.",
     "Ohne Kantenglättung und überlagertes Licht läuft das Spiel schneller und das Handy bleibt kühler.",
     "Sin suavizar bordes ni luces superpuestas, el juego va más rápido y el móvil se calienta menos.",
     "Senza bordi levigati e luci sovrapposte il gioco va più veloce e il telefono scalda meno."},
    {"Graphics", "Graphismes", "Grafik", "Gráficos", "Grafica"},
    {"Field of view", "Champ de vision", "Sichtfeld", "Campo de visión", "Campo visivo"},
    {"Screen shape", "Format d'écran", "Bildformat", "Formato de pantalla", "Formato schermo"},
    {"For wide screens. The health bar and subtitles look stretched.",
     "Pour les écrans larges. La barre de vie et les sous-titres paraissent étirés.",
     "Für breite Bildschirme. Lebensbalken und Untertitel wirken gestreckt.",
     "Para pantallas anchas. La barra de vida y los subtítulos se ven estirados.",
     "Per schermi larghi. La barra della vita e i sottotitoli appaiono allungati."},
    {"Controls", "Commandes", "Steuerung", "Controles", "Comandi"},
    {"Default keys", "Touches par défaut", "Standardtasten",
     "Teclas originales", "Tasti predefiniti"},
    {"Press a key", "Appuyez sur une touche", "Taste drücken", "Pulsa una tecla", "Premi un tasto"},
    {"Forward", "Avancer", "Vorwärts", "Avanzar", "Avanti"},
    {"Backward", "Reculer", "Rückwärts", "Retroceder", "Indietro"},
    {"Left", "Gauche", "Links", "Izquierda", "Sinistra"},
    {"Right", "Droite", "Rechts", "Derecha", "Destra"},
    {"Run", "Courir", "Rennen", "Correr", "Corri"},
    {"Use", "Utiliser", "Benutzen", "Usar", "Usa"},
    {"Flashlight", "Lampe torche", "Taschenlampe", "Linterna", "Torcia"},
    {"Forensic tools", "Outils d'analyse", "Spurensicherung",
     "Herramientas forenses", "Strumenti forensi"},
    {"Check ammo", "Vérifier les munitions", "Munition prüfen",
     "Ver munición", "Controlla munizioni"},
    {"Attack", "Attaquer", "Angreifen", "Atacar", "Attacca"},
    {"Block", "Parer", "Blocken", "Bloquear", "Para"},
    {"Kick", "Coup de pied", "Tritt", "Patada", "Calcio"},
    {"Taser", "Taser", "Taser", "Táser", "Taser"},
    {"Switch to melee", "Passer au corps à corps", "Zum Nahkampf wechseln",
     "Cambiar a cuerpo a cuerpo", "Passa al corpo a corpo"},
    {"Finishing move 1", "Coup de grâce 1", "Finisher 1", "Remate 1", "Colpo finale 1"},
    {"Finishing move 2", "Coup de grâce 2", "Finisher 2", "Remate 2", "Colpo finale 2"},
    {"Finishing move 3", "Coup de grâce 3", "Finisher 3", "Remate 3", "Colpo finale 3"},
    {"Finishing move 4", "Coup de grâce 4", "Finisher 4", "Remate 4", "Colpo finale 4"},
    {"Left click", "Clic gauche", "Linksklick", "Clic izquierdo", "Clic sinistro"},
    {"Right click", "Clic droit", "Rechtsklick", "Clic derecho", "Clic destro"},
    {"Middle click", "Clic central", "Mittelklick", "Clic central", "Clic centrale"},
    {"Mouse 4", "Souris 4", "Maus 4", "Ratón 4", "Mouse 4"},
    {"Mouse 5", "Souris 5", "Maus 5", "Ratón 5", "Mouse 5"},
    {"Space", "Espace", "Leertaste", "Espacio", "Spazio"},
    {"Enter", "Entrée", "Eingabe", "Intro", "Invio"},
    {"Up arrow", "Flèche haut", "Pfeil hoch", "Flecha arriba", "Freccia su"},
    {"Down arrow", "Flèche bas", "Pfeil runter", "Flecha abajo", "Freccia giù"},
    {"Left arrow", "Flèche gauche", "Pfeil links", "Flecha izquierda", "Freccia sinistra"},
    {"Right arrow", "Flèche droite", "Pfeil rechts", "Flecha derecha", "Freccia destra"},
    {"Fullscreen", "Plein écran", "Vollbild", "Pantalla completa", "Schermo intero"},
    {"Show this window first", "Afficher cette fenêtre au début", "Dieses Fenster zuerst zeigen",
     "Mostrar antes esta ventana", "Mostra prima questa finestra"},
    {"The game will start directly. To come back here, press Escape in its main menu and choose "
     "Launcher.",
     "Le jeu démarrera directement. Pour revenir ici, appuyez sur Échap dans son menu principal et "
     "choisissez Lanceur.",
     "Das Spiel startet direkt. Um hierher zurückzukehren, drücke Esc in seinem Hauptmenü und wähle "
     "Launcher.",
     "El juego empezará directamente. Para volver aquí, pulsa Escape en su menú principal y elige "
     "Lanzador.",
     "Il gioco partirà direttamente. Per tornare qui, premi Esc nel suo menu principale e scegli "
     "Launcher."},
    {"The file window did not open", "La fenêtre de fichiers ne s'est pas ouverte",
     "Das Dateifenster wurde nicht geöffnet", "La ventana de archivos no se abrió",
     "La finestra dei file non si è aperta"},
    {"You can also start the program with the path of the disc image.",
     "Vous pouvez aussi lancer le programme avec le chemin de l'image disque.",
     "Du kannst das Programm auch mit dem Pfad des Disc-Abbilds starten.",
     "También puedes iniciar el programa con la ruta de la imagen de disco.",
     "Puoi anche avviare il programma con il percorso dell'immagine del disco."},
    {"The settings were not saved", "Les paramètres n'ont pas été enregistrés",
     "Die Einstellungen wurden nicht gespeichert", "Los ajustes no se guardaron",
     "Le impostazioni non sono state salvate"},
    {"This file is not an Xbox 360 disc image.",
     "Ce fichier n'est pas une image disque Xbox 360.",
     "Diese Datei ist kein Xbox-360-Disc-Abbild.",
     "Este archivo no es una imagen de disco de Xbox 360.",
     "Questo file non è un'immagine disco Xbox 360."},
    {"This disc is not the supported one. Use Condemned: Criminal Origins for Xbox 360, USA and "
     "Europe version.",
     "Ce disque n'est pas pris en charge. Utilisez Condemned: Criminal Origins pour Xbox 360, "
     "version USA et Europe.",
     "Diese Disc wird nicht unterstützt. Verwende Condemned: Criminal Origins für Xbox 360, Version "
     "USA und Europa.",
     "Este disco no es el compatible. Usa Condemned: Criminal Origins para Xbox 360, versión de "
     "EE. UU. y Europa.",
     "Questo disco non è supportato. Usa Condemned: Criminal Origins per Xbox 360, versione USA ed "
     "Europa."},
    {"The disc image cannot be read. Make a new copy of your disc and try again.",
     "L'image disque est illisible. Refaites une copie de votre disque et réessayez.",
     "Das Disc-Abbild ist nicht lesbar. Erstelle eine neue Kopie deiner Disc und versuche es "
     "erneut.",
     "La imagen de disco no se puede leer. Haz una copia nueva de tu disco e inténtalo de nuevo.",
     "L'immagine del disco non è leggibile. Crea una nuova copia del disco e riprova."},
    {"Not enough disk space. The game needs {0} GB and {1} GB are free.",
     "Espace disque insuffisant. Le jeu a besoin de {0} Go et {1} Go sont libres.",
     "Nicht genug Speicherplatz. Das Spiel braucht {0} GB, frei sind {1} GB.",
     "No hay espacio suficiente. El juego necesita {0} GB y hay {1} GB libres.",
     "Spazio insufficiente. Il gioco richiede {0} GB e ne sono liberi {1} GB."},
    {"Cannot write {0}. Check the free space and the permissions of the folder.",
     "Impossible d'écrire {0}. Vérifiez l'espace libre et les droits du dossier.",
     "{0} kann nicht geschrieben werden. Prüfe den freien Speicher und die Rechte des Ordners.",
     "No se puede escribir {0}. Comprueba el espacio libre y los permisos de la carpeta.",
     "Impossibile scrivere {0}. Controlla lo spazio libero e i permessi della cartella."},
    {"The folder {0} has other files in it. Move them away and try again.",
     "Le dossier {0} contient d'autres fichiers. Déplacez-les et réessayez.",
     "Der Ordner {0} enthält andere Dateien. Verschiebe sie und versuche es erneut.",
     "La carpeta {0} contiene otros archivos. Muévelos e inténtalo de nuevo.",
     "La cartella {0} contiene altri file. Spostali e riprova."},
    {"The disc reader did not start. Restart the program.",
     "Le lecteur de disque n'a pas démarré. Redémarrez le programme.",
     "Der Disc-Leser wurde nicht gestartet. Starte das Programm neu.",
     "El lector de discos no se inició. Reinicia el programa.",
     "Il lettore di dischi non si è avviato. Riavvia il programma."},
    {"Making the game from your disc", "Création du jeu à partir de votre disque",
     "Das Spiel wird aus deiner Disc erstellt", "Creando el juego a partir de tu disco",
     "Creazione del gioco dal tuo disco"},
    {"This happens once and takes 3 to 20 minutes, depending on your processor. The computer will be "
     "busy meanwhile.",
     "Cela n'arrive qu'une fois et prend de 3 à 20 minutes selon votre processeur. L'ordinateur sera "
     "très occupé pendant ce temps.",
     "Das geschieht nur einmal und dauert je nach Prozessor 3 bis 20 Minuten. Der Computer ist "
     "währenddessen stark ausgelastet.",
     "Se hace una sola vez y tarda de 3 a 20 minutos, según tu procesador. Mientras tanto, el "
     "ordenador estará muy ocupado.",
     "Succede una sola volta e richiede da 3 a 20 minuti, secondo il processore. Nel frattempo il "
     "computer sarà molto occupato."},
    {"This happens once and can take a good while. Connect the charger and keep this app open. The phone will "
     "get warm.",
     "Cela n'arrive qu'une fois et peut durer un bon moment. Branchez le chargeur et gardez cette application "
     "ouverte. Le téléphone va chauffer.",
     "Das geschieht nur einmal und kann eine ganze Weile dauern. Schließe das Ladegerät an und lass diese App "
     "geöffnet. Das Handy wird warm.",
     "Esto ocurre una sola vez y puede tardar un buen rato. Conecta el cargador y deja esta aplicación abierta. "
     "El teléfono se calentará.",
     "Succede una sola volta e può richiedere parecchio tempo. Collega il caricabatterie e lascia aperta questa "
     "app. Il telefono si scalderà."},
    {"Make the game", "Créer le jeu", "Spiel erstellen", "Crear el juego", "Crea il gioco"},
    {"The game could not be made. Close other programs to free memory and try again. The details are "
     "in {0}.",
     "Impossible de créer le jeu. Fermez d'autres programmes pour libérer de la mémoire et réessayez. "
     "Les détails sont dans {0}.",
     "Das Spiel konnte nicht erstellt werden. Schließe andere Programme, um Speicher freizugeben, und "
     "versuche es erneut. Einzelheiten stehen in {0}.",
     "No se pudo crear el juego. Cierra otros programas para liberar memoria e inténtalo de nuevo. "
     "Los detalles están en {0}.",
     "Impossibile creare il gioco. Chiudi altri programmi per liberare memoria e riprova. I dettagli "
     "sono in {0}."},
    {"Touch controls",
     "Commandes tactiles",
     "Touch-Steuerung",
     "Controles táctiles",
     "Comandi touch"},
    {"Button size",
     "Taille des boutons",
     "Tastengröße",
     "Tamaño de los botones",
     "Dimensione dei pulsanti"},
    {"Button opacity",
     "Opacité des boutons",
     "Deckkraft der Tasten",
     "Opacidad de los botones",
     "Opacità dei pulsanti"},
    {"Camera speed",
     "Vitesse de la caméra",
     "Kamerageschwindigkeit",
     "Velocidad de la cámara",
     "Velocità della telecamera"},
    {"Move the buttons",
     "Déplacer les boutons",
     "Tasten verschieben",
     "Mover los botones",
     "Sposta i pulsanti"},
    {"Drag each button to where you want it.",
     "Faites glisser chaque bouton où vous le souhaitez.",
     "Ziehe jede Taste an die gewünschte Stelle.",
     "Arrastra cada botón a donde quieras.",
     "Trascina ogni pulsante dove preferisci."},
    {"Done",
     "Terminé",
     "Fertig",
     "Listo",
     "Fatto"},
    {"Default places",
     "Positions par défaut",
     "Standardpositionen",
     "Posiciones originales",
     "Posizioni predefinite"},
    {"Back up progress",
     "Sauvegarder la progression",
     "Fortschritt sichern",
     "Exportar progreso",
     "Esporta progressi"},
    {"Restore progress",
     "Restaurer la progression",
     "Fortschritt wiederherstellen",
     "Importar progreso",
     "Importa progressi"},
    {"Replace the progress on this device with the one in the backup? The saved games on this device will be lost.",
     "Remplacer la progression de cet appareil par celle de la sauvegarde ? Les parties enregistrées sur cet appareil seront perdues.",
     "Den Fortschritt auf diesem Gerät durch die Sicherung ersetzen? Die Spielstände auf diesem Gerät gehen verloren.",
     "¿Reemplazar el progreso de este dispositivo por el de la copia? Se perderán las partidas guardadas en este dispositivo.",
     "Sostituire i progressi di questo dispositivo con quelli del backup? I salvataggi di questo dispositivo andranno persi."},
    {"Replace",
     "Remplacer",
     "Ersetzen",
     "Reemplazar",
     "Sostituisci"},
    {"Progress backed up",
     "Progression sauvegardée",
     "Fortschritt gesichert",
     "Progreso exportado",
     "Progressi esportati"},
    {"The file has your saved games and settings. Keep it to restore them on this or another device.",
     "Le fichier contient vos parties et vos réglages. Conservez-le pour les restaurer sur cet appareil ou un autre.",
     "Die Datei enthält deine Spielstände und Einstellungen. Bewahre sie auf, um sie auf diesem oder einem anderen Gerät wiederherzustellen.",
     "El archivo contiene tus partidas y ajustes. Guárdalo para recuperarlos en este u otro dispositivo.",
     "Il file contiene i tuoi salvataggi e le impostazioni. Conservalo per ripristinarli su questo o un altro dispositivo."},
    {"Progress restored",
     "Progression restaurée",
     "Fortschritt wiederhergestellt",
     "Progreso importado",
     "Progressi importati"},
    {"There is no saved game yet.",
     "Il n'y a pas encore de partie enregistrée.",
     "Es gibt noch keinen Spielstand.",
     "Todavía no hay ninguna partida guardada.",
     "Non c'è ancora nessun salvataggio."},
    {"The progress could not be copied",
     "Impossible de copier la progression",
     "Der Fortschritt konnte nicht kopiert werden",
     "No se pudo copiar el progreso",
     "Impossibile copiare i progressi"},
    {"This file is not a backup of Strange Machine, or it is damaged. Nothing was changed.",
     "Ce fichier n'est pas une sauvegarde de Strange Machine ou il est endommagé. Rien n'a été modifié.",
     "Diese Datei ist keine Sicherung von Strange Machine oder sie ist beschädigt. Es wurde nichts geändert.",
     "Este archivo no es una copia de Strange Machine o está dañado. No se cambió nada.",
     "Questo file non è un backup di Strange Machine o è danneggiato. Non è stato modificato nulla."},
};
static_assert(std::size(kTexts) == static_cast<size_t>(Text::kCount));

}  // namespace

std::span<const Language> GetLanguages() {
  return kLanguages;
}

const char* GetText(Text text) {
  size_t language = 0;
  if (const auto setting = REX_SETTINGS().Find("kernel.user_language")) {
    const std::string id = (*setting)->GetText();
    for (size_t i = 0; i < kLanguages.size(); ++i) {
      language = id == kLanguages[i].id ? i : language;
    }
  }
  return kTexts[static_cast<size_t>(text)][language];
}

}  // namespace condemned
