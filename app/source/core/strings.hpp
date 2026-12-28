// Interface text. English is the default; the choice is saved in settings.ini.
#pragma once
#include <string>

enum class Language { English, Italian };

#define TEXTS(X) \
    X(Status, "Status", "Stato") \
    X(Controllers, "Controllers", "Controller") \
    X(Test, "Controller test", "Prova controller") \
    X(Bluetooth, "Bluetooth", "Bluetooth") \
    X(Usb, "Wired (USB)", "Via cavo (USB)") \
    X(Logs, "Logs and report", "Log e diagnostica") \
    X(BackupsPage, "Backups", "Backup") \
    X(Updates, "Updates", "Aggiornamenti") \
    X(SettingsPage, "Settings", "Impostazioni") \
    X(On, "On", "Sì") \
    X(Off, "Off", "No") \
    X(Yes, "Yes", "Sì") \
    X(No, "No", "No") \
    X(Ok, "OK", "OK") \
    X(Cancel, "Cancel", "Annulla") \
    X(HintSelect, "Select", "Scegli") \
    X(HintOpen, "Open", "Apri") \
    X(HintBack, "Back", "Indietro") \
    X(HintExit, "Exit", "Esci") \
    X(HintChange, "Change", "Cambia") \
    X(HintScroll, "Scroll", "Scorri") \
    X(HintPage, "Page", "Pagina") \
    X(SdError, "Cannot write to the SD card.", "Non riesco a scrivere sulla SD.") \
    X(RebootNeeded, "Restart the console to apply the changes.", "Riavvia la console per applicare le modifiche.") \
    X(Firmware, "Firmware", "Firmware") \
    X(Atmosphere, "Atmosphère", "Atmosphère") \
    X(Unknown, "Unknown", "Sconosciuto") \
    X(FirmwareTooNew, "This firmware is newer than the Bluetooth patches in this version (up to %s). Bluetooth controllers may not work: check for an update.", \
      "Questo firmware è più recente delle patch Bluetooth di questa versione (fino alla %s). I controller Bluetooth potrebbero non funzionare: cerca un aggiornamento.") \
    X(AtmosphereTooOld, "Firmware %s needs Atmosphère %s or later. Update Atmosphère, or the console may not boot.", \
      "Il firmware %s richiede Atmosphère %s o successivo. Aggiorna Atmosphère, altrimenti la console potrebbe non avviarsi.") \
    X(FirmwareOk, "Your firmware is supported", "Il tuo firmware è supportato") \
    X(BluetoothModule, "Mission Control (Bluetooth)", "Mission Control (Bluetooth)") \
    X(UsbModule, "sys-con (USB)", "sys-con (USB)") \
    X(ModuleRunning, "Running", "In funzione") \
    X(ModuleStopped, "Stopped", "Fermo") \
    X(ModuleMissing, "Not installed", "Non installato") \
    X(ModulePaused, "Paused", "In pausa") \
    X(BluetoothActiveHelp, "Off: disconnects controllers not made for the Switch", "No: scollega i controller non fatti per la Switch") \
    X(UsbActiveHelp, "Off: lets go of all wired controllers", "No: lascia andare tutti i controller via cavo") \
    X(ModuleOn, "On. Reconnect the controllers if they do not respond.", "Attivo. Ricollega i controller se non rispondono.") \
    X(ModuleOff, "Paused until you turn it on again or restart.", "In pausa finché non lo riattivi o riavvii la console.") \
    X(ModuleNoAnswer, "The module did not answer. Restart the console.", "Il modulo non risponde. Riavvia la console.") \
    X(ActiveNow, "Active now", "Attivi adesso") \
    X(StartsWithConsole, "Start with the console", "Avvio con la console") \
    X(ReconnectToApply, "Saved. Reconnect the controller to apply.", "Salvato. Ricollega il controller per applicare.") \
    X(AfterReconnect, "After reconnecting the controller", "Dopo aver ricollegato il controller") \
    X(AfterRestart, "After restarting the console", "Dopo il riavvio della console") \
    X(Modules, "Modules", "Moduli") \
    X(ConsoleOptions, "Console", "Console") \
    X(Wired, "Pro Controller Wired Communication", "Comunicazione via cavo del Pro Controller") \
    X(WiredHelp, "Same as the setting in System Settings", "Come l'opzione nelle Impostazioni della console") \
    X(WiredChanged, "Changed. Unplug and reconnect the controller.", "Fatto. Scollega e ricollega il controller.") \
    X(WiredError, "The console setting was not changed.", "L'impostazione della console non è cambiata.") \
    X(Pair, "Pair or reorder controllers", "Abbina o riordina i controller") \
    X(PairHelp, "Opens the console's own pairing screen", "Apre la schermata di abbinamento della console") \
    X(PairError, "Could not open the pairing screen. Use the HOME Menu.", "Schermata di abbinamento non aperta. Usa il menu HOME.") \
    X(Connected, "Connected", "Collegati") \
    X(NoControllers, "No controllers connected", "Nessun controller collegato") \
    X(Player, "Player %d", "Giocatore %d") \
    X(Handheld, "Handheld", "Portatile") \
    X(Charging, "charging", "in carica") \
    X(BatteryUnknown, "Battery: not reported", "Batteria: non indicata") \
    X(Battery, "Battery %d%%", "Batteria %d%%") \
    X(OtherController, "Other", "Altro") \
    X(Rails, "Rails", "Binari") \
    X(TestHelp, "Press every button. Tested buttons stay lit.", "Premi tutti i tasti. Quelli provati restano accesi.") \
    X(TestExit, "Hold + and - to go back", "Tieni premuti + e - per uscire") \
    X(TestRumble, "Click both sticks: rumble", "Premi i due stick: vibrazione") \
    X(TestSwitch, "Other controller: press a button on it, or touch here", "Altro controller: premi un suo tasto, o tocca qui") \
    X(LeftStick, "Left stick", "Stick sinistro") \
    X(RightStick, "Right stick", "Stick destro") \
    X(DriftMeasuring, "Release it to check drift", "Rilascialo per la deriva") \
    X(DriftNone, "At rest: %d%% - no drift", "A riposo: %d%% - nessuna deriva") \
    X(DriftSome, "At rest: %d%% - slight drift", "A riposo: %d%% - deriva lieve") \
    X(DriftHigh, "At rest: %d%% - drift", "A riposo: %d%% - deriva") \
    X(Motion, "Motion", "Movimento") \
    X(MotionNone, "No motion data", "Nessun dato di movimento") \
    X(Rumble, "Rumble", "Vibrazione") \
    X(MotionControls, "Motion controls", "Controlli di movimento") \
    X(ButtonCombos, "Button combos for HOME and Capture", "Combinazioni per HOME e Cattura") \
    X(TriggerThreshold, "Trigger threshold", "Soglia dei grilletti") \
    X(TriggerThresholdHelp, "How far analog triggers must travel to count as ZL and ZR", "Quanto premere i grilletti analogici perché valgano ZL e ZR") \
    X(BluetoothLog, "Bluetooth log", "Log Bluetooth") \
    X(UsbLog, "USB log", "Log USB") \
    X(General, "General", "Generali") \
    X(Lightbar, "Light bar brightness", "Luminosità della barra") \
    X(PollingRate, "Polling rate", "Frequenza di lettura") \
    X(PollingRateHelp, "0 is the fastest, 16 the slowest", "0 è la più veloce, 16 la più lenta") \
    X(PlayerLeds, "Player indicator lights", "Luci del numero giocatore") \
    X(RumbleStrength, "Rumble strength", "Intensità della vibrazione") \
    X(TriggerTravel, "Limit trigger travel", "Limita la corsa dei grilletti") \
    X(TriggerTravelHelp, "Uses the adaptive triggers. 0% turns it off", "Usa i grilletti adattivi. 0% lo disattiva") \
    X(LedMode, "Player light pattern", "Schema delle luci") \
    X(LedHybrid, "Hybrid", "Ibrido") \
    X(UsbPairing, "Pair by plugging in the USB cable", "Abbina collegando il cavo USB") \
    X(UsbRumble, "USB controller rumble", "Vibrazione dei controller USB") \
    X(UsbRumbleHelp, "Turn it off if a wired controller misbehaves", "Disattivala se un controller via cavo dà problemi") \
    X(UsbNintendo, "Let sys-con handle wired Switch pads", "Pad per Switch via cavo gestiti da sys-con") \
    X(UsbNintendoHelp, "Try it if one connects but its buttons do nothing", "Prova se un pad si collega ma i tasti non fanno nulla") \
    X(UsbConfigMissing, "The sys-con configuration was not found.", "Configurazione di sys-con non trovata.") \
    X(RemapButtons, "Remap buttons", "Rimappa i tasti") \
    X(RemapHelp, "One profile for each wired controller model", "Un profilo per ogni modello di controller via cavo") \
    X(RemapPick, "Choose the controller", "Scegli il controller") \
    X(RemapNoPads, "Plug in a wired controller once, then come back here.", "Collega una volta un controller via cavo, poi torna qui.") \
    X(RemapShowAll, "Show all known models (%d)", "Mostra tutti i modelli conosciuti (%d)") \
    X(RemapRemapped, "Remapped", "Rimappato") \
    X(RemapSeen, "Used on this console", "Usato su questa console") \
    X(RemapDoes, "%s does", "%s fa") \
    X(RemapButton, "Button %s", "Tasto %s") \
    X(RemapChoose, "What should %s do?", "Cosa deve fare %s?") \
    X(RemapSwap, "The two buttons swap functions", "I due tasti si scambiano la funzione") \
    X(RemapReset, "Restore the original buttons", "Ripristina i tasti originali") \
    X(RemapSave, "Save", "Salva") \
    X(RemapSaved, "Saved. Unplug and reconnect the controller.", "Salvato. Scollega e ricollega il controller.") \
    X(RemapDiscard, "Leave without saving?", "Uscire senza salvare?") \
    X(RemapCustom, "Custom", "Personalizzato") \
    X(RemapNoButtons, "This model has no button list in the configuration.", "Questo modello non ha un elenco tasti nella configurazione.") \
    X(ReadBluetoothLog, "Read the Bluetooth log", "Leggi il log Bluetooth") \
    X(ReadUsbLog, "Read the USB log", "Leggi il log USB") \
    X(LogMissing, "Log not found.", "Log non trovato.") \
    X(ExportReport, "Export a report", "Esporta la diagnostica") \
    X(ExportReportHelp, "One file with versions, options and logs, to attach to a GitHub issue", "Un file con versioni, opzioni e log, da allegare a una segnalazione su GitHub") \
    X(ReportSaved, "Report saved to the SD card:", "Diagnostica salvata sulla SD:") \
    X(BackupCreate, "Create a backup", "Crea un backup") \
    X(BackupHelp, "Saves the settings of both modules, your remaps and this app", "Salva le impostazioni dei due moduli, le rimappature e quest'app") \
    X(BackupCreated, "Backup created.", "Backup creato.") \
    X(BackupSaved, "Saved backups", "Backup salvati") \
    X(BackupNone, "No backups yet", "Ancora nessun backup") \
    X(BackupRestore, "Restore", "Ripristina") \
    X(BackupDelete, "Delete", "Elimina") \
    X(BackupRestoreAsk, "Replace the current settings with the backup of %s?", "Sostituire le impostazioni attuali con il backup del %s?") \
    X(BackupDeleteAsk, "Delete the backup of %s? This cannot be undone.", "Eliminare il backup del %s? Non si può annullare.") \
    X(BackupRestored, "Settings restored.", "Impostazioni ripristinate.") \
    X(BackupDeleted, "Backup deleted.", "Backup eliminato.") \
    X(InstalledVersion, "Installed version", "Versione installata") \
    X(CheckUpdates, "Check for updates", "Cerca aggiornamenti") \
    X(CheckUpdatesHelp, "Connects to GitHub", "Si collega a GitHub") \
    X(Connecting, "Connecting to GitHub...", "Collegamento a GitHub...") \
    X(UpToDate, "You have the latest version.", "Hai già l'ultima versione.") \
    X(UpdateAsk, "Version %s is available. Download and install it?\n\nYour settings are kept. Do not turn off the console during the installation.", \
      "È disponibile la versione %s. Scaricarla e installarla?\n\nLe tue impostazioni restano. Non spegnere la console durante l'installazione.") \
    X(Downloading, "Downloading...", "Scarico...") \
    X(Installing, "Installing. Do not turn off the console.", "Installo. Non spegnere la console.") \
    X(UpdateDone, "Version %s installed. Restart the console to use it.", "Versione %s installata. Riavvia la console per usarla.") \
    X(UpdateRecovered, "An interrupted update was undone: the previous version is back.", "Un aggiornamento interrotto è stato annullato: è tornata la versione precedente.") \
    X(UpdateNoNetwork, "Could not reach GitHub. Check the internet connection and the console's date.", "GitHub non raggiungibile. Controlla la connessione a Internet e la data della console.") \
    X(UpdateBadReply, "GitHub sent an unexpected reply. Try again later.", "Risposta inattesa da GitHub. Riprova più tardi.") \
    X(UpdateNoPackage, "The latest release has no package to install.", "L'ultima release non contiene un pacchetto da installare.") \
    X(UpdateBadFile, "The downloaded file is damaged. Nothing was changed.", "Il file scaricato è danneggiato. Non è cambiato nulla.") \
    X(UpdateSdError, "The SD card could not be written. The previous version was restored.", "Scrittura sulla SD non riuscita. La versione precedente è stata ripristinata.") \
    X(UpdateCancelled, "Cancelled. Nothing was changed.", "Annullato. Non è cambiato nulla.") \
    X(LanguageOption, "Language", "Lingua") \
    X(OverlayTitle, "In-game overlay", "Overlay in gioco") \
    X(OverlayReady, "Ready. Open your overlay menu in a game and choose JoyNexus.", "Pronto. In gioco apri il menu degli overlay e scegli JoyNexus.") \
    X(OverlayMissing, "Needs an overlay loader, such as Ultrahand Overlay. See the README.", "Serve un caricatore di overlay, come Ultrahand Overlay. Vedi il README.") \
    X(About, "About", "Informazioni") \
    X(AboutText, "Based on Mission Control by ndeadly and sys-con by o0Zz", "Basato su Mission Control di ndeadly e sys-con di o0Zz")

enum class Text {
#define X(id, en, it) id,
    TEXTS(X)
#undef X
    Count,
};

void UseLanguage(Language language);
Language GetLanguage();
void LoadLanguage();
bool SaveLanguage(Language language);

const char *Tr(Text text);
std::string Trf(Text text, ...); // The text is used as a printf format
const char *TrIn(Text text, Language language);
