#include "chesslab/engines/engine_registry.hpp"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QUuid>

namespace chesslab::engines {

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
        profile.program = object.value(QStringLiteral("program")).toString();
        for (const auto arg : object.value(QStringLiteral("arguments")).toArray())
            profile.arguments.push_back(arg.toString());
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
        QJsonObject object;
        object.insert(QStringLiteral("id"), profile.id);
        object.insert(QStringLiteral("name"), profile.name);
        object.insert(QStringLiteral("program"), profile.program);
        object.insert(QStringLiteral("arguments"), arguments);
        array.push_back(object);
    }
    QSettings settings;
    settings.setValue(QStringLiteral("engines/profiles"),
                       QJsonDocument(array).toJson(QJsonDocument::Compact));
}

} // namespace chesslab::engines
