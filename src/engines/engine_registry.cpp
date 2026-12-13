#include "chesslab/engines/engine_registry.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QUuid>

namespace chesslab::engines {
namespace {

QString optionTypeName(uci::OptionType type)
{
    switch (type) {
    case uci::OptionType::Check: return QStringLiteral("check");
    case uci::OptionType::Spin: return QStringLiteral("spin");
    case uci::OptionType::Combo: return QStringLiteral("combo");
    case uci::OptionType::Button: return QStringLiteral("button");
    case uci::OptionType::String: return QStringLiteral("string");
    case uci::OptionType::Unknown: return QStringLiteral("unknown");
    }
    return QStringLiteral("unknown");
}

uci::OptionType parseOptionType(const QString& value)
{
    if (value == QStringLiteral("check")) return uci::OptionType::Check;
    if (value == QStringLiteral("spin")) return uci::OptionType::Spin;
    if (value == QStringLiteral("combo")) return uci::OptionType::Combo;
    if (value == QStringLiteral("button")) return uci::OptionType::Button;
    if (value == QStringLiteral("string")) return uci::OptionType::String;
    return uci::OptionType::Unknown;
}

QJsonObject optionToJson(const uci::EngineOption& option)
{
    QJsonObject object;
    object.insert(QStringLiteral("name"), QString::fromStdString(option.name));
    object.insert(QStringLiteral("type"), optionTypeName(option.type));
    if (option.defaultValue)
        object.insert(QStringLiteral("default"), QString::fromStdString(*option.defaultValue));
    if (option.minimum)
        object.insert(QStringLiteral("minimum"), QString::number(*option.minimum));
    if (option.maximum)
        object.insert(QStringLiteral("maximum"), QString::number(*option.maximum));
    QJsonArray choices;
    for (const auto& choice : option.choices)
        choices.push_back(QString::fromStdString(choice));
    object.insert(QStringLiteral("choices"), choices);
    return object;
}

uci::EngineOption optionFromJson(const QJsonObject& object)
{
    uci::EngineOption option;
    option.name = object.value(QStringLiteral("name")).toString().toStdString();
    option.type = parseOptionType(object.value(QStringLiteral("type")).toString());
    if (object.contains(QStringLiteral("default")))
        option.defaultValue = object.value(QStringLiteral("default")).toString().toStdString();
    const auto readBound = [&object](const QString& key) -> std::optional<std::int64_t> {
        const auto value = object.value(key);
        if (value.isString()) {
            bool valid = false;
            const auto parsed = value.toString().toLongLong(&valid);
            if (valid) return static_cast<std::int64_t>(parsed);
        } else if (value.isDouble()) {
            // Accept numeric bounds written by the first development version.
            return static_cast<std::int64_t>(value.toDouble());
        }
        return std::nullopt;
    };
    option.minimum = readBound(QStringLiteral("minimum"));
    option.maximum = readBound(QStringLiteral("maximum"));
    for (const auto value : object.value(QStringLiteral("choices")).toArray())
        option.choices.push_back(value.toString().toStdString());
    return option;
}

} // namespace

EngineRegistry::EngineRegistry(QObject* parent) : QObject(parent) { load(); }

const QVector<EngineProfile>& EngineRegistry::profiles() const noexcept { return profiles_; }

const EngineProfile* EngineRegistry::find(const QString& id) const noexcept
{
    for (const auto& profile : profiles_)
        if (profile.id == id) return &profile;
    return nullptr;
}

bool EngineRegistry::add(const EngineProfile& input)
{
    EngineProfile profile = input;
    profile.name = profile.name.trimmed();
    profile.program = profile.program.trimmed();
    if (profile.name.isEmpty() || profile.program.isEmpty()) return false;
    if (profile.id.isEmpty()) profile.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    for (auto& existing : profiles_) {
        if (existing.id == profile.id) { existing = profile; save(); emit profilesChanged(); return true; }
    }
    profiles_.push_back(profile);
    save();
    emit profilesChanged();
    return true;
}

bool EngineRegistry::remove(const QString& id)
{
    for (qsizetype i = 0; i < profiles_.size(); ++i) {
        if (profiles_[i].id == id) {
            profiles_.removeAt(i);
            save();
            emit profilesChanged();
            return true;
        }
    }
    return false;
}

void EngineRegistry::load()
{
    QSettings settings;
    const auto bytes = settings.value(QStringLiteral("engines/profiles")).toByteArray();
    const auto document = QJsonDocument::fromJson(bytes);
    if (!document.isArray()) return;
    for (const auto value : document.array()) {
        const auto object = value.toObject();
        EngineProfile profile;
        profile.id = object.value(QStringLiteral("id")).toString();
        profile.name = object.value(QStringLiteral("name")).toString();
        profile.author = object.value(QStringLiteral("author")).toString();
        profile.program = object.value(QStringLiteral("program")).toString();
        profile.metadataDetected = object.value(QStringLiteral("metadataDetected")).toBool(false);
        for (const auto arg : object.value(QStringLiteral("arguments")).toArray())
            profile.arguments.push_back(arg.toString());
        for (const auto option : object.value(QStringLiteral("discoveredOptions")).toArray())
            profile.discoveredOptions.push_back(optionFromJson(option.toObject()));
        const auto configured = object.value(QStringLiteral("configuredOptions")).toObject();
        for (auto it = configured.begin(); it != configured.end(); ++it)
            profile.configuredOptions.insert(it.key(), it.value().toString());
        if (!profile.id.isEmpty() && !profile.name.isEmpty() && !profile.program.isEmpty())
            profiles_.push_back(profile);
    }
}

void EngineRegistry::save() const
{
    QJsonArray array;
    for (const auto& profile : profiles_) {
        QJsonArray arguments;
        for (const auto& argument : profile.arguments) arguments.push_back(argument);
        QJsonArray discovered;
        for (const auto& option : profile.discoveredOptions)
            discovered.push_back(optionToJson(option));
        QJsonObject configured;
        for (auto it = profile.configuredOptions.cbegin();
             it != profile.configuredOptions.cend(); ++it)
            configured.insert(it.key(), it.value());
        QJsonObject object;
        object.insert(QStringLiteral("id"), profile.id);
        object.insert(QStringLiteral("name"), profile.name);
        object.insert(QStringLiteral("author"), profile.author);
        object.insert(QStringLiteral("program"), profile.program);
        object.insert(QStringLiteral("arguments"), arguments);
        object.insert(QStringLiteral("discoveredOptions"), discovered);
        object.insert(QStringLiteral("configuredOptions"), configured);
        object.insert(QStringLiteral("metadataDetected"), profile.metadataDetected);
        array.push_back(object);
    }
    QSettings settings;
    settings.setValue(QStringLiteral("engines/profiles"),
                       QJsonDocument(array).toJson(QJsonDocument::Compact));
}

} // namespace chesslab::engines
