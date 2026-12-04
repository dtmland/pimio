#pragma once

#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QQuickItem>
#include <QStringList>
#include <QVariantMap>

namespace pimio::tests::app_support {

class SyntheticMediaModel final : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        MediaIdRole = Qt::UserRole + 1,
        AbsolutePathRole,
        CaptureTimeStringRole,
        MediaKindRole,
        ThumbnailStatusRole,
        ThumbnailImageRole,
    };

    explicit SyntheticMediaModel(int count, int thumbnailStatus = 0, QString absolutePath = {},
                                  QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void setVisibleRange(int first, int last);
    Q_INVOKABLE void requestThumbnail(int);
    Q_INVOKABLE void refreshThumbnail(int row);

    QList<int> refreshedRows() const;
    void prependRows(int count);
    void removeLeadingRows(int count);
    Q_INVOKABLE QVariantMap itemAt(int row) const;

signals:
    void visibleRangeChanged(int first, int last);

private:
    QStringList m_ids;
    int m_thumbnailStatus;
    QString m_absolutePath;
    QList<int> m_refreshedRows;
    int m_nextPrependedId = 0;
};

class SyntheticLibrarySession final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool hasUnsavedEdits READ hasUnsavedEdits)
    Q_PROPERTY(QString saveStatus READ saveStatus)

public:
    explicit SyntheticLibrarySession(QObject *parent = nullptr);

    bool hasUnsavedEdits() const;
    QString saveStatus() const;
    QVariantMap stagedMetadata() const;
    QString chosenConflictProperty() const;
    int chosenConflictSource() const;

    Q_INVOKABLE void requestMetadataDetails(const QString &mediaId);
    Q_INVOKABLE bool stageMetadataEdit(const QString &mediaId, const QVariantMap &values);
    Q_INVOKABLE bool stageConflictValue(const QString &mediaId, const QString &propertyId,
                                        int sourceIndex);
    Q_INVOKABLE bool stageRotation(const QString &, int);
    Q_INVOKABLE bool saveEdits(const QString &);
    Q_INVOKABLE bool cancelEdits();

signals:
    void metadataDetailsReady(const QString &mediaId, const QVariantMap &details);

private:
    QVariantMap m_details;
    QVariantMap m_stagedMetadata;
    QString m_chosenConflictProperty;
    int m_chosenConflictSource = -1;
    bool m_hasUnsavedEdits = false;
};

QQuickItem *findVisualItem(QQuickItem *root, const QString &objectName);

} // namespace pimio::tests::app_support
