#pragma once

#include <juce_core/juce_core.h>

namespace BossBD2Sim::ResourcePaths
{

inline juce::File getAppDataDir()
{
    auto base = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    return base.getChildFile("Application Support/JuniorAlmeidaAudio/BossWazaPedalboard");
#else
    return base.getChildFile("JuniorAlmeidaAudio/BossWazaPedalboard");
#endif
}

inline juce::File getUserNamDir()
{
    return getAppDataDir().getChildFile("NAM");
}

inline juce::File getUserNamPresetsDir()
{
    return getUserNamDir().getChildFile("UserPresets");
}

inline juce::File getUserIrDir()
{
    return getAppDataDir().getChildFile("IR");
}

/**
 * Resolves the bundled Resources/ directory inside the running .app/.vst3/.component
 * bundle first, then falls back to walking up parent directories for local dev builds.
 */
inline juce::File getBundleResourcesDir()
{
    const auto exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    // macOS bundle: <Bundle>/Contents/MacOS/<bin> -> ../Resources
    // Windows VST3: <Bundle>.vst3/Contents/x86_64-win/<bin> -> ../Resources
    // Windows Standalone: <Dir>/Boss Waza Pedalboard.exe -> ./Resources
    const auto siblingRes = exe.getParentDirectory().getChildFile("Resources");
    if (siblingRes.getChildFile("NAM").isDirectory() || siblingRes.getChildFile("IR").isDirectory())
        return siblingRes;

    const auto bundleRes = exe.getParentDirectory().getParentDirectory().getChildFile("Resources");
    if (bundleRes.getChildFile("NAM").isDirectory() || bundleRes.getChildFile("IR").isDirectory())
        return bundleRes;

    // Local dev build fallback: walk up from executable or working directory looking for Resources/NAM or Resources/IR
    for (auto startDir : { exe.getParentDirectory(), juce::File::getCurrentWorkingDirectory() })
    {
        auto cur = startDir;
        for (int depth = 0; depth < 8 && cur.isDirectory(); ++depth)
        {
            const auto candidate = cur.getChildFile("Resources");
            if (candidate.getChildFile("NAM").isDirectory() || candidate.getChildFile("IR").isDirectory())
                return candidate;
            const auto parent = cur.getParentDirectory();
            if (parent == cur)
                break;
            cur = parent;
        }
    }

    return bundleRes.isDirectory() ? bundleRes : juce::File{};
}

inline juce::File getFactoryNamDir()
{
    const auto res = getBundleResourcesDir();
    if (res.isDirectory())
    {
        const auto nam = res.getChildFile("NAM");
        if (nam.isDirectory())
            return nam;
    }
    return {};
}

inline juce::File getFactoryIrDir()
{
    const auto res = getBundleResourcesDir();
    if (res.isDirectory())
    {
        const auto ir = res.getChildFile("IR");
        if (ir.isDirectory())
            return ir;
    }
    return {};
}

/**
 * Writable folder for user-added NAM captures. Uses Application Support on installed
 * builds so the bundle remains read-only and works on every Mac.
 */
inline juce::File getWritableNamPresetsDir()
{
    const auto dir = getUserNamPresetsDir();
    if (!dir.isDirectory())
        dir.createDirectory();
    return dir;
}

inline juce::Array<juce::File> getAllNamSearchDirs()
{
    juce::Array<juce::File> dirs;
    auto addIfValid = [&dirs](const juce::File& d)
    {
        if (d.isDirectory() && !dirs.contains(d))
            dirs.add(d);
    };

    addIfValid(getUserNamPresetsDir());
    addIfValid(getUserNamDir());
    addIfValid(getFactoryNamDir());
    return dirs;
}

inline juce::Array<juce::File> getAllIrSearchDirs()
{
    juce::Array<juce::File> dirs;
    auto addIfValid = [&dirs](const juce::File& d)
    {
        if (d.isDirectory() && !dirs.contains(d))
            dirs.add(d);
    };

    addIfValid(getUserIrDir());
    addIfValid(getUserNamPresetsDir());
    addIfValid(getFactoryIrDir());
    const auto facNam = getFactoryNamDir();
    if (facNam.isDirectory())
        addIfValid(facNam.getChildFile("UserPresets"));
    return dirs;
}

inline juce::Array<juce::File> findAllNamFiles(bool includeDownloads = false)
{
    juce::Array<juce::File> files;
    juce::StringArray seenNames;

    auto scanDir = [&](const juce::File& dir, bool recursive)
    {
        if (!dir.isDirectory())
            return;
        juce::Array<juce::File> found;
        dir.findChildFiles(found, juce::File::findFiles, recursive, "*.nam");
        for (const auto& f : found)
        {
            const auto stem = f.getFileNameWithoutExtension();
            if (!seenNames.contains(stem))
            {
                seenNames.add(stem);
                files.add(f);
            }
        }
    };

    for (const auto& d : getAllNamSearchDirs())
        scanDir(d, true);
    if (includeDownloads)
        scanDir(juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Downloads"), false);

    files.sort();
    return files;
}

inline juce::Array<juce::File> findAllIrFiles()
{
    juce::Array<juce::File> files;
    juce::StringArray seenPaths;

    for (const auto& d : getAllIrSearchDirs())
    {
        juce::Array<juce::File> found;
        d.findChildFiles(found, juce::File::findFiles, true, "*.wav");
        for (const auto& f : found)
        {
            const auto path = f.getFullPathName();
            if (!seenPaths.contains(path))
            {
                seenPaths.add(path);
                files.add(f);
            }
        }
    }

    files.sort();
    return files;
}

} // namespace BossBD2Sim::ResourcePaths
