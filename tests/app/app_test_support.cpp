#include "app_test_support.h"

#include <QVariant>

#include <utility>

namespace pimio::tests::app_support {
namespace {
constexpr char kFakeCaptureTimeString[] = "2026-01-01T00:00:00";
} // namespace

SyntheticMediaModel::SyntheticMediaModel(int count, int thumbnailStatus, QString absolutePath,
                                         QObject *parent)
    : QAbstractListModel(parent)
    , m_thumbnailStatus(thumbnailStatus)
    , m_absolutePath(std::move(absolutePath))
{
    m_ids.reserve(count);
    for (int row = 0; row < count; ++row) {
        m_ids.append(QStringLiteral("item-%1").arg(row));
    }
}

int SyntheticMediaModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_ids.size();
}

QVariant SyntheticMediaModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_ids.size()) {
        return {};
    }
    switch (role) {
    case MediaIdRole:
        return m_ids.at(index.row());
    case AbsolutePathRole:
        return m_absolutePath.isEmpty() ? QStringLiteral("/library/%1.jpg").arg(m_ids.at(index.row()))
                                        : m_absolutePath;
    case CaptureTimeStringRole:
        return QString::fromLatin1(kFakeCaptureTimeString);
    case MediaKindRole:
        return 1;
    case ThumbnailStatusRole:
        return m_thumbnailStatus;
    default:
        return {};
    }
}

QHash<int, QByteArray> SyntheticMediaModel::roleNames() const
{
    return {
        {MediaIdRole, "mediaId"},
        {AbsolutePathRole, "absolutePath"},
        {CaptureTimeStringRole, "captureTimeString"},
        {MediaKindRole, "mediaKind"},
        {ThumbnailStatusRole, "thumbnailStatus"},
        {ThumbnailImageRole, "thumbnailImage"},
    };
}

void SyntheticMediaModel::setVisibleRange(int first, int last)
{
    emit visibleRangeChanged(first, last);
}

void SyntheticMediaModel::requestThumbnail(int)
{
}

void SyntheticMediaModel::refreshThumbnail(int row)
{
    m_refreshedRows.append(row);
}

QList<int> SyntheticMediaModel::refreshedRows() const
{
    return m_refreshedRows;
}

void SyntheticMediaModel::prependRows(int count)
{
    if (count <= 0) {
        return;
    }
    beginInsertRows({}, 0, count - 1);
    for (int row = 0; row < count; ++row) {
        m_ids.insert(row, QStringLiteral("prepended-%1").arg(m_nextPrependedId++));
    }
    endInsertRows();
}

void SyntheticMediaModel::removeLeadingRows(int count)
{
    const int removed = qBound(0, count, static_cast<int>(m_ids.size()));
    if (removed == 0) {
        return;
    }
    beginRemoveRows({}, 0, removed - 1);
    m_ids.remove(0, removed);
    endRemoveRows();
}

SyntheticLibrarySession::SyntheticLibrarySession(QObject *parent)
    : QObject(parent)
{
    const QVariantMap propertyIds{
            {QStringLiteral("title"), QStringLiteral("iptc.photo.title")},
            {QStringLiteral("description"), QStringLiteral("iptc.photo.description")},
            {QStringLiteral("keywords"), QStringLiteral("iptc.photo.keywords")},
            {QStringLiteral("rating"), QStringLiteral("iptc.photo.imageRating")},
            {QStringLiteral("creator"), QStringLiteral("iptc.photo.creator")},
            {QStringLiteral("dateCreated"), QStringLiteral("iptc.photo.dateCreated")},
            {QStringLiteral("location"), QStringLiteral("iptc.photo.locationCreated")}};
    QVariantMap access;
    for (const QVariant &value : propertyIds) {
        access.insert(value.toString(),
                      QVariantMap{{QStringLiteral("embeddedWritable"), true},
                                  {QStringLiteral("sidecarWritable"), false}});
    }
    access.insert(QStringLiteral("iptc.photo.description"),
                  QVariantMap{{QStringLiteral("embeddedWritable"), false},
                              {QStringLiteral("sidecarWritable"), false},
                              {QStringLiteral("embeddedReason"),
                               QStringLiteral("backend_unavailable")},
                              {QStringLiteral("sidecarReason"),
                               QStringLiteral("backend_unavailable")}});
    m_details = {
        {QStringLiteral("title"), QStringLiteral("Original title")},
        {QStringLiteral("description"), QStringLiteral("Description")},
        {QStringLiteral("keywords"), QStringList{QStringLiteral("one"), QStringLiteral("two")}},
        {QStringLiteral("rating"), 3},
        {QStringLiteral("creator"), QStringLiteral("Photographer")},
        {QStringLiteral("dateCreated"), QStringLiteral("2026-01-02T03:04:05.000")},
        {QStringLiteral("location"), QStringLiteral("37.5, -122.2")},
        {QStringLiteral("propertyIds"), propertyIds},
        {QStringLiteral("access"), access},
        {QStringLiteral("conflicts"),
         QVariantList{QVariantMap{
                 {QStringLiteral("propertyId"), QStringLiteral("iptc.photo.title")},
                 {QStringLiteral("sources"),
                  QVariantList{
                          QVariantMap{{QStringLiteral("origin"), QStringLiteral("embedded")},
                                       {QStringLiteral("value"), QStringLiteral("Embedded title")}},
                          QVariantMap{{QStringLiteral("origin"), QStringLiteral("sidecar")},
                                       {QStringLiteral("value"), QStringLiteral("Sidecar title")}}}}}}},
        {QStringLiteral("families"),
         QVariantList{QVariantMap{
                 {QStringLiteral("family"), QStringLiteral("Exif.Photo")},
                 {QStringLiteral("entries"),
                  QVariantList{QVariantMap{{QStringLiteral("key"), QStringLiteral("LensModel")},
                                           {QStringLiteral("value"),
                                            QStringLiteral("Example lens")}}}}}}}};
}

bool SyntheticLibrarySession::hasUnsavedEdits() const
{
    return m_hasUnsavedEdits;
}

QString SyntheticLibrarySession::saveStatus() const
{
    return m_hasUnsavedEdits ? QStringLiteral("Edits staged.") : QString();
}

QVariantMap SyntheticLibrarySession::stagedMetadata() const
{
    return m_stagedMetadata;
}

void SyntheticLibrarySession::requestMetadataDetails(const QString &mediaId)
{
    emit metadataDetailsReady(mediaId, m_details);
}

bool SyntheticLibrarySession::stageMetadataEdit(const QString &, const QVariantMap &values)
{
    m_stagedMetadata = values;
    m_hasUnsavedEdits = true;
    emit sessionStateChanged();
    return true;
}

bool SyntheticLibrarySession::stageRotation(const QString &, int)
{
    m_hasUnsavedEdits = true;
    emit sessionStateChanged();
    return true;
}

bool SyntheticLibrarySession::stageConflictValue(const QString &, const QString &propertyId,
                                                int sourceIndex)
{
    chosenConflictProperty = propertyId;
    chosenConflictSource = sourceIndex;
    m_hasUnsavedEdits = true;
    emit sessionStateChanged();
    return true;
}

bool SyntheticLibrarySession::saveEdits(const QString &)
{
    for (auto it = m_stagedMetadata.cbegin(); it != m_stagedMetadata.cend(); ++it) {
        m_details.insert(it.key(), it.value());
    }
    if (!chosenConflictProperty.isEmpty()) {
        m_details.insert(QStringLiteral("conflicts"), QVariantList{});
    }
    m_hasUnsavedEdits = false;
    emit sessionStateChanged();
    return true;
}

bool SyntheticLibrarySession::cancelEdits()
{
    m_hasUnsavedEdits = false;
    emit sessionStateChanged();
    return true;
}

QVariantMap SyntheticMediaModel::itemAt(int row) const
{
    if (row < 0 || row >= m_ids.size()) {
        return {};
    }

    const QModelIndex itemIndex = index(row);
    return {
        {QStringLiteral("mediaId"), data(itemIndex, MediaIdRole)},
        {QStringLiteral("absolutePath"), data(itemIndex, AbsolutePathRole)},
        {QStringLiteral("captureTimeString"), data(itemIndex, CaptureTimeStringRole)},
        {QStringLiteral("mediaKind"), data(itemIndex, MediaKindRole)},
        {QStringLiteral("thumbnailStatus"), data(itemIndex, ThumbnailStatusRole)},
    };
}

QQuickItem *findVisualItem(QQuickItem *root, const QString &objectName)
{
    if (root == nullptr) {
        return nullptr;
    }
    if (root->objectName() == objectName) {
        return root;
    }
    for (QQuickItem *child : root->childItems()) {
        if (QQuickItem *match = findVisualItem(child, objectName)) {
            return match;
        }
    }
    return nullptr;
}

} // namespace pimio::tests::app_support
