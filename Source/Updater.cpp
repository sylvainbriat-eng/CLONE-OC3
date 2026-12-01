#include "Updater.h"
#include <juce_cryptography/juce_cryptography.h>

namespace briat
{
namespace
{
    std::atomic<bool> alreadyStarted { false };
    juce::CriticalSection statusLock;
    juce::String statusText;
    Updater::Kind statusKind = Updater::Kind::none;

    const char* const productName = "BriatOctaver";

    // Texte français (accents en UTF-8)
    juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    juce::File home() { return juce::File::getSpecialLocation (juce::File::userHomeDirectory); }

    juce::File updateFolder()
    {
        return home().getChildFile ("pCloud Drive/CLAUDE/APPS STUDIO/MISES-A-JOUR").getChildFile (productName);
    }

    // Version écrite dans Contents/Info.plist d'un bundle installé ("" si absent).
    juce::String bundleVersion (const juce::File& bundle)
    {
        const auto plist = bundle.getChildFile ("Contents/Info.plist").loadFileAsString();
        const auto key = plist.indexOf ("<key>CFBundleShortVersionString</key>");
        if (key < 0) return {};
        const auto start = plist.indexOf (key, "<string>");
        const auto end = plist.indexOf (start, "</string>");
        if (start < 0 || end < 0) return {};
        return plist.substring (start + 8, end).trim();
    }

    struct Target
    {
        juce::String zipName;   // nom dans version.json
        juce::String bundleName;
        juce::File destDir;
        juce::File tmpDir, newBundle;
    };
}

Updater::Updater() : juce::Thread ("BriatOctaver mise a jour") {}

Updater::~Updater() { stopThread (30000); }

void Updater::startOnce()
{
    if (alreadyStarted.exchange (true)) return;
    startThread (juce::Thread::Priority::background);
}

juce::String Updater::getStatus (Kind& kind)
{
    const juce::ScopedLock sl (statusLock);
    kind = statusKind;
    return statusText;
}

void Updater::setStatus (Kind kind, const juce::String& text)
{
    const juce::ScopedLock sl (statusLock);
    statusKind = kind;
    statusText = text;
}

int Updater::compareVersions (const juce::String& a, const juce::String& b)
{
    auto pa = juce::StringArray::fromTokens (a.trim(), ".", {});
    auto pb = juce::StringArray::fromTokens (b.trim(), ".", {});
    for (int i = 0; i < juce::jmax (pa.size(), pb.size()); ++i)
    {
        const int x = i < pa.size() ? pa[i].getIntValue() : 0;
        const int y = i < pb.size() ? pb[i].getIntValue() : 0;
        if (x != y) return x > y ? 1 : -1;
    }
    return 0;
}

bool Updater::runTool (const juce::StringArray& args, int timeoutMs)
{
    juce::ChildProcess p;
    if (! p.start (args, 0)) return false;
    for (int waited = 0; p.isRunning(); waited += 200)
    {
        if (threadShouldExit() || waited > timeoutMs) { p.kill(); return false; }
        p.waitForProcessToFinish (200);
    }
    return p.getExitCode() == 0;
}

void Updater::run()
{
    // Laisse Live finir d'ouvrir le projet avant de toucher au disque.
    wait (5000);
    if (threadShouldExit()) return;

    juce::InterProcessLock lock ("BriatOctaverMiseAJour");
    if (! lock.enter (0)) return; // une autre instance s'en occupe
    runChecked();
    lock.exit();
}

bool Updater::runChecked()
{
   #if JUCE_MAC
    const auto folder = updateFolder();
    const auto jsonFile = folder.getChildFile ("version.json");
    if (! jsonFile.existsAsFile()) return false; // pCloud absent : rien

    const auto json = juce::JSON::parse (jsonFile);
    const auto remote = json.getProperty ("version", {}).toString().trim();
    if (remote.isEmpty()) return false;

    const auto plugins = home().getChildFile ("Library/Audio/Plug-Ins");
    std::vector<Target> targets {
        { "BriatOctaver.vst3.zip",      "BriatOctaver.vst3",      plugins.getChildFile ("VST3"),       {}, {} },
        { "BriatOctaver.component.zip", "BriatOctaver.component", plugins.getChildFile ("Components"), {}, {} } };

    // Déjà à jour ? (version chargée, et version déjà posée sur le disque par une autre instance)
    juce::String newest = JucePlugin_VersionString;
    for (auto& t : targets)
    {
        const auto v = bundleVersion (t.destDir.getChildFile (t.bundleName));
        if (v.isNotEmpty() && compareVersions (v, newest) > 0) newest = v;
    }
    if (compareVersions (remote, newest) <= 0) return false;

    // Les fichiers sont-ils complets ? (md5 de version.json)
    const auto files = json.getProperty ("files", {});
    for (auto& t : targets)
    {
        const auto zip = folder.getChildFile (t.zipName);
        const auto expected = files.getProperty (juce::Identifier (t.zipName), {}).toString().trim().toLowerCase();
        if (expected.isEmpty() || ! zip.existsAsFile()
            || juce::MD5 (zip).toHexString().toLowerCase() != expected)
        {
            setStatus (Kind::warning, fr ("Mise \xc3\xa0 jour ") + remote + fr (" : pCloud n'a pas fini de synchroniser, nouvel essai au prochain lancement"));
            return false;
        }
        if (threadShouldExit()) return false;
    }

    // 1. Préparer les nouveaux bundles à côté des anciens (même disque : renommage instantané)
    auto cleanup = [&targets]
    {
        for (auto& t : targets)
            if (t.tmpDir != juce::File()) t.tmpDir.deleteRecursively();
    };
    for (auto& t : targets)
    {
        t.destDir.createDirectory();
        t.tmpDir = t.destDir.getChildFile (".briatoctaver-maj-" + remote);
        t.tmpDir.deleteRecursively();
        t.tmpDir.createDirectory();
        const auto zip = folder.getChildFile (t.zipName).getFullPathName();
        if (! runTool ({ "/usr/bin/ditto", "-x", "-k", zip, t.tmpDir.getFullPathName() }, 120000))
        {
            cleanup();
            if (! threadShouldExit())
                setStatus (Kind::warning, fr ("Mise \xc3\xa0 jour ") + remote + fr (" : d\xc3\xa9" "compression impossible"));
            return false;
        }
        t.newBundle = t.tmpDir.getChildFile (t.bundleName);
        if (! t.newBundle.isDirectory())
        {
            cleanup();
            setStatus (Kind::warning, fr ("Mise \xc3\xa0 jour ") + remote + fr (" : archive incompl\xc3\xa8te"));
            return false;
        }
        runTool ({ "/usr/bin/xattr", "-dr", "com.apple.quarantine", t.newBundle.getFullPathName() }, 30000);
    }
    if (threadShouldExit()) { cleanup(); return false; }

    // 2. Ancien bundle -> secours/<ancienne version>/, puis nouveau à sa place
    const auto secours = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                             .getChildFile ("Application Support/BriatOctaver/secours");
    for (auto& t : targets)
    {
        const auto installed = t.destDir.getChildFile (t.bundleName);
        juce::File backup;
        if (installed.exists())
        {
            auto oldVersion = bundleVersion (installed);
            if (oldVersion.isEmpty()) oldVersion = "inconnue";
            backup = secours.getChildFile (oldVersion).getChildFile (t.bundleName);
            backup.getParentDirectory().createDirectory();
            backup.deleteRecursively();
            if (! installed.moveFileTo (backup))
            {
                cleanup();
                setStatus (Kind::warning, fr ("Mise \xc3\xa0 jour ") + remote + fr (" : impossible de d\xc3\xa9placer l'ancienne version"));
                return false;
            }
        }
        if (! t.newBundle.moveFileTo (installed))
        {
            if (backup.exists()) backup.moveFileTo (installed); // on remet l'ancienne
            cleanup();
            setStatus (Kind::warning, fr ("Mise \xc3\xa0 jour ") + remote + fr (" : installation impossible"));
            return false;
        }
    }
    cleanup();

    setStatus (Kind::installed, fr ("Mise \xc3\xa0 jour ") + remote + fr (" install\xc3\xa9" "e : rechargez le plugin ou relancez Live"));
    return true;
   #else
    return false;
   #endif
}
} // namespace briat
