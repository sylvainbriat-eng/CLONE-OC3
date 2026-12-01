#pragma once

#include <juce_core/juce_core.h>

// Mise à jour automatique de BriatOctaver depuis pCloud.
//
// Une fois par processus (Live), sur un thread de fond (jamais le thread audio) :
//  1. lit ~/pCloud Drive/CLAUDE/APPS STUDIO/MISES-A-JOUR/BriatOctaver/version.json
//     { "version": "1.0.1", "files": { "BriatOctaver.vst3.zip": "<md5>", "BriatOctaver.component.zip": "<md5>" }, "notes": "..." }
//  2. si la version est plus récente que celle chargée ET que celle installée sur le disque,
//     vérifie les md5 (sinon : « pCloud n'a pas fini de synchroniser », on réessaiera au prochain lancement) ;
//  3. décompresse (ditto) dans un dossier temporaire à côté des plug-ins, retire la quarantaine ;
//  4. déplace l'ancien bundle vers ~/Library/Application Support/BriatOctaver/secours/<ancienne version>/
//     puis renomme le nouveau à sa place : jamais d'écrasement en place d'un binaire chargé.
// Verrou entre instances/processus. pCloud absent ou hors ligne : ne fait rien.
namespace briat
{
class Updater : private juce::Thread
{
public:
    Updater();
    ~Updater() override;

    // À appeler depuis prepareToPlay : ne lance la vérification qu'une seule fois par processus.
    void startOnce();

    enum class Kind { none, installed, warning };
    // Message pour le bandeau de l'interface (vide s'il n'y a rien à dire).
    static juce::String getStatus (Kind& kind);

    // Comparaison de versions "1.2.3" : > 0 si a est plus récente que b.
    static int compareVersions (const juce::String& a, const juce::String& b);

private:
    void run() override;
    bool runChecked();
    static void setStatus (Kind, const juce::String&);
    bool runTool (const juce::StringArray& args, int timeoutMs);
};
} // namespace briat
