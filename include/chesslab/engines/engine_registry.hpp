#pragma once

#include "chesslab/uci/protocol.hpp"

#include <QObject>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>

namespace chesslab::engines {

struct EngineProfile {
    QString id;
    QString name;
    QString author;
    QString program;
    QStringList arguments;
    QVector<uci::EngineOption> discoveredOptions;
    QMap<QString, QString> configuredOptions;
    bool metadataDetected = false;
};

class EngineRegistry final : public QObject {
    Q_OBJECT
public:
    explicit EngineRegistry(QObject* parent = nullptr);
    [[nodiscard]] const QVector<EngineProfile>& profiles() const noexcept;
    [[nodiscard]] const EngineProfile* find(const QString& id) const noexcept;
    bool add(const EngineProfile& profile);
    bool remove(const QString& id);
signals:
    void profilesChanged();
private:
    void load();
    void save() const;
    QVector<EngineProfile> profiles_;
};

} // namespace chesslab::engines
