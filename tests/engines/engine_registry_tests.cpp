#include "chesslab/engines/engine_registry.hpp"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>

#include <cstdlib>
#include <iostream>

namespace {

void require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testProfileRoundTrip()
{
    chesslab::engines::EngineProfile profile;
    profile.id = QStringLiteral("round-trip");
    profile.name = QStringLiteral("Test Engine");
    profile.author = QStringLiteral("ChessLab Tests");
    profile.program = QStringLiteral("/fake/engine");
    profile.arguments = {QStringLiteral("--example")};

    chesslab::uci::EngineOption hash;
    hash.name = "Hash";
    hash.type = chesslab::uci::OptionType::Spin;
    hash.defaultValue = "16";
    hash.minimum = 1;
    hash.maximum = 9007199254740993LL;
    profile.discoveredOptions.push_back(hash);
    profile.configuredOptions.insert(QStringLiteral("Hash"), QStringLiteral("128"));
    profile.metadataDetected = true;

    {
        chesslab::engines::EngineRegistry registry;
        require(registry.add(profile), "profile is accepted by the registry");
    }

    {
        chesslab::engines::EngineRegistry registry;
        const auto* loaded = registry.find(QStringLiteral("round-trip"));
        require(loaded != nullptr, "profile survives registry reload");
        require(loaded->name == profile.name && loaded->author == profile.author,
                "engine identity metadata survives reload");
        require(loaded->arguments == profile.arguments,
                "engine arguments survive reload");
        require(loaded->discoveredOptions.size() == 1,
                "discovered option definitions survive reload");
        require(loaded->discoveredOptions[0].maximum == hash.maximum,
                "64-bit option bounds survive reload exactly");
        require(loaded->configuredOptions.value(QStringLiteral("Hash"))
                    == QStringLiteral("128"),
                "configured option values survive reload");
        require(loaded->metadataDetected,
                "metadata detection state survives reload");
    }
}

void testLegacyProfileCompatibility()
{
    QJsonArray legacyProfiles;
    QJsonObject legacy;
    legacy.insert(QStringLiteral("id"), QStringLiteral("legacy"));
    legacy.insert(QStringLiteral("name"), QStringLiteral("Legacy Engine"));
    legacy.insert(QStringLiteral("program"), QStringLiteral("/legacy/engine"));
    legacy.insert(QStringLiteral("arguments"), QJsonArray{QStringLiteral("--old")});
    legacyProfiles.push_back(legacy);

    QSettings settings;
    settings.setValue(QStringLiteral("engines/profiles"),
                       QJsonDocument(legacyProfiles).toJson(QJsonDocument::Compact));
    settings.sync();

    chesslab::engines::EngineRegistry registry;
    const auto* loaded = registry.find(QStringLiteral("legacy"));
    require(loaded != nullptr, "profiles saved by the old schema still load");
    require(loaded->discoveredOptions.isEmpty()
                && loaded->configuredOptions.isEmpty(),
            "legacy profiles default to no discovered or configured options");
    require(!loaded->metadataDetected,
            "legacy profiles default to metadata not yet detected");
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("ChessLabTests"));
    QCoreApplication::setApplicationName(QStringLiteral("EngineRegistryTests"));

    QTemporaryDir settingsDirectory;
    require(settingsDirectory.isValid(), "temporary settings directory is available");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope,
                       settingsDirectory.path());

    testProfileRoundTrip();
    testLegacyProfileCompatibility();
    std::cout << "All engine registry tests passed.\n";
    return EXIT_SUCCESS;
}
