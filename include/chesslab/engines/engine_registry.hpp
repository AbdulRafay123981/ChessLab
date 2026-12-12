#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

namespace chesslab::engines {

struct EngineProfile {
    QString id;
    QString name;
    QString program;
    QStringList arguments;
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
