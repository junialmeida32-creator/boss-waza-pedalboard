#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <array>
#include <atomic>
#include <functional>
#include <memory>
#include <thread>

namespace BossBD2Sim
{

struct UpdateInfo
{
    bool checkSucceeded  = false;
    bool updateAvailable = false;
    juce::String currentVersion;
    juce::String latestVersion;
    juce::String releaseUrl;
    juce::String dmgDownloadUrl;
};

/**
 * Lightweight, non-blocking GitHub Releases version checker.
 * Queries https://api.github.com/repos/junialmeida32-creator/boss-waza-pedalboard/releases/latest
 * on a background thread and invokes the callback on the JUCE message thread.
 */
class UpdateChecker
{
public:
    static constexpr const char* kLatestReleaseApiUrl =
        "https://api.github.com/repos/junialmeida32-creator/boss-waza-pedalboard/releases/latest";
    static constexpr const char* kReleasesFallbackUrl =
        "https://github.com/junialmeida32-creator/boss-waza-pedalboard/releases/latest";

    static std::array<int, 3> parseSemVer(juce::String version)
    {
        version = version.trim();
        if (version.startsWithIgnoreCase("v"))
            version = version.substring(1);
        const int dash = version.indexOfChar('-');
        if (dash >= 0)
            version = version.substring(0, dash);

        juce::StringArray parts;
        parts.addTokens(version, ".", "");
        std::array<int, 3> out { 0, 0, 0 };
        for (int i = 0; i < std::min(3, parts.size()); ++i)
            out[static_cast<std::size_t>(i)] = parts[i].getIntValue();
        return out;
    }

    static bool isNewerVersion(const juce::String& candidate, const juce::String& current)
    {
        const auto c = parseSemVer(candidate);
        const auto cur = parseSemVer(current);
        for (std::size_t i = 0; i < 3; ++i)
        {
            if (c[i] != cur[i])
                return c[i] > cur[i];
        }
        return false;
    }

    static void checkAsync(const juce::String& currentVersion,
                           bool forceCheck,
                           std::function<void(UpdateInfo)> onComplete)
    {
        static std::atomic<bool> sessionChecked { false };
        if (!forceCheck && sessionChecked.exchange(true, std::memory_order_acq_rel))
            return;
        sessionChecked.store(true, std::memory_order_release);

        std::thread([currentVersion, cb = std::move(onComplete)]() mutable
        {
            UpdateInfo info;
            info.currentVersion = currentVersion;
            info.releaseUrl     = kReleasesFallbackUrl;

            try
            {
                const juce::URL url(kLatestReleaseApiUrl);
                const auto options = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                    .withConnectionTimeoutMs(4500)
                    .withExtraHeaders("User-Agent: BossWazaPedalboard/" + currentVersion + "\r\nAccept: application/vnd.github+json\r\n");

                if (auto stream = url.createInputStream(options))
                {
                    const auto body = stream->readEntireStreamAsString();
                    const auto parsed = juce::JSON::parse(body);
                    if (auto* obj = parsed.getDynamicObject())
                    {
                        const auto tag = obj->getProperty("tag_name").toString().trim();
                        if (tag.isNotEmpty())
                        {
                            info.checkSucceeded  = true;
                            info.latestVersion   = tag.startsWithIgnoreCase("v") ? tag : ("v" + tag);
                            info.updateAvailable = isNewerVersion(tag, currentVersion);

                            const auto htmlUrl = obj->getProperty("html_url").toString().trim();
                            if (htmlUrl.isNotEmpty())
                                info.releaseUrl = htmlUrl;

                            if (auto* assets = obj->getProperty("assets").getArray())
                            {
                                for (const auto& assetVar : *assets)
                                {
                                    if (auto* aObj = assetVar.getDynamicObject())
                                    {
                                        const auto name = aObj->getProperty("name").toString();
                                        const auto dl   = aObj->getProperty("browser_download_url").toString();
#if JUCE_WINDOWS
                                        const bool matchesPlatform = name.endsWithIgnoreCase(".zip") && name.containsIgnoreCase("Windows");
#else
                                        const bool matchesPlatform = name.endsWithIgnoreCase(".dmg");
#endif
                                        if (matchesPlatform && dl.isNotEmpty())
                                        {
                                            info.dmgDownloadUrl = dl;
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            catch (...)
            {
                // Offline or transient network error — fail silently
            }

            if (cb != nullptr)
            {
                juce::MessageManager::callAsync([info = std::move(info), cb = std::move(cb)]() mutable
                {
                    cb(info);
                });
            }
        }).detach();
    }
};

} // namespace BossBD2Sim
