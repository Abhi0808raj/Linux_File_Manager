#include "gui/navigation_sidebar.hpp"

#include <QDir>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include "gui/file_format.hpp"
#include "gui/item_painting.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {

enum Role {
    PathRole     = Qt::UserRole,
    IconRole     = Qt::UserRole + 1,
    TrailingRole = Qt::UserRole + 2,
};

// FM / Navigation item (Figma 7:507): 44 px comfortable / 36 px compact,
// 12 px side padding, 24 px icon, 12 px gap, Label text; items are 8 px
// apart. "Plain" rows (devices) are Body text without an icon.
class NavItemDelegate : public QStyledItemDelegate {
public:
    NavItemDelegate(QListWidget* list, bool plain)
        : QStyledItemDelegate(list), list_(list), plain_(plain) {}

    static int gap() { return Theme::instance().space(8); }

    int itemHeight() const {
        const Theme& theme = Theme::instance();
        return plain_ ? theme.resolveLength(QStringLiteral("type.Body.lineHeight")) + gap()
                      : theme.metrics().navHeight;
    }

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override {
        return QSize(0, itemHeight() + gap());
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override {
        const Theme& theme = Theme::instance();
        const QRect rect = option.rect.adjusted(0, 0, 0, -gap());

        ItemPainting::RowState state;
        state.selected = option.state.testFlag(QStyle::State_Selected);
        state.active   = true;  // the current place stays highlighted
        state.hovered  = option.state.testFlag(QStyle::State_MouseOver)
                         && option.state.testFlag(QStyle::State_Enabled);
        state.focused  = list_->hasFocus() && list_->currentIndex() == index;
        ItemPainting::paintRow(painter, rect, state, rect.left(), theme.space(8));

        const bool enabled = option.state.testFlag(QStyle::State_Enabled);
        int x = rect.left() + (plain_ ? theme.space(8) : theme.space(12));
        if (!plain_) {
            const int size = WorkspaceLayout::kNavIconSize;
            const QRect iconRect(x, rect.top() + (rect.height() - size) / 2, size, size);
            Theme::icon(index.data(IconRole).toString())
                .paint(painter, iconRect, Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);
            x = iconRect.right() + 1 + theme.space(12);
        }

        QColor color = theme.color(state.selected ? QStringLiteral("on-primary-container")
                                                  : QStringLiteral("on-surface"));
        if (!enabled) color = theme.resolveColor(QStringLiteral("color.on-surface|disabledContent"));
        const QFont font = theme.font(plain_ ? QStringLiteral("Body") : QStringLiteral("Label"));
        QString text = index.data(Qt::DisplayRole).toString();
        const QString trailing = index.data(TrailingRole).toString();
        if (!trailing.isEmpty()) text += QStringLiteral("   ") + trailing;

        const QRect textRect(x, rect.top(), rect.right() - x - theme.space(8), rect.height());
        painter->save();
        painter->setFont(font);
        painter->setPen(color);
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                          QFontMetrics(font).elidedText(text, Qt::ElideRight, textRect.width()));
        painter->restore();
    }

private:
    QListWidget* list_;
    bool plain_;
};

QLabel* sectionHeader(const QString& text, QWidget* parent)
{
    auto* label = new QLabel(text.toUpper(), parent);
    label->setProperty("textStyle", QStringLiteral("caption"));
    label->setFixedHeight(Theme::instance().resolveLength(QStringLiteral("type.Caption.lineHeight"))
                          + Theme::instance().space(4));
    return label;
}

QFrame* separator(QWidget* parent)
{
    auto* line = new QFrame(parent);
    line->setProperty("role", QStringLiteral("separator"));
    line->setFixedHeight(1);
    return line;
}

QString trashPath()
{
#if defined(Q_OS_MACOS)
    return QDir::homePath() + QStringLiteral("/.Trash");
#else
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
           + QStringLiteral("/Trash/files");
#endif
}

bool isExternalVolume(const QString& root)
{
    for (const char* prefix : {"/Volumes/", "/media/", "/run/media/", "/mnt/"})
        if (root.startsWith(QLatin1String(prefix))) return true;
    return false;
}

QString canonical(const QString& path)
{
    const QString c = QFileInfo(path).canonicalFilePath();
    return c.isEmpty() ? QDir::cleanPath(path) : c;
}

} // namespace

NavigationSidebar::NavigationSidebar(QWidget* parent)
    : QFrame(parent)
{
    const Theme& theme = Theme::instance();
    setObjectName(QStringLiteral("placesPanel"));
    setFixedWidth(WorkspaceLayout::kSidebarWidth);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(theme.space(8), theme.space(8), theme.space(8), theme.space(8));
    layout->setSpacing(theme.space(8));

    favorites_ = makeList(QStringLiteral("favoritesList"), false);
    const auto location = [](QStandardPaths::StandardLocation l) {
        return QStandardPaths::writableLocation(l);
    };
    addPlace(favorites_, tr("Home"),      QDir::homePath(),                      QStringLiteral("home"));
    addPlace(favorites_, tr("Documents"), location(QStandardPaths::DocumentsLocation), QStringLiteral("folder"));
    addPlace(favorites_, tr("Downloads"), location(QStandardPaths::DownloadLocation),  QStringLiteral("downloads"));
    addPlace(favorites_, tr("Pictures"),  location(QStandardPaths::PicturesLocation),  QStringLiteral("pictures"));
    addPlace(favorites_, tr("Trash"),     trashPath(),                            QStringLiteral("trash"));

    devices_ = makeList(QStringLiteral("devicesList"), true);
    populateDevices();

    freeSpace_ = new QLabel(this);
    freeSpace_->setObjectName(QStringLiteral("freeSpaceLabel"));
    freeSpace_->setProperty("textStyle", QStringLiteral("caption"));

    settings_ = new QPushButton(tr("Settings"), this);
    settings_->setObjectName(QStringLiteral("settingsButton"));
    settings_->setProperty("variant", QStringLiteral("text"));
    settings_->setCursor(Qt::PointingHandCursor);
    connect(settings_, &QPushButton::clicked, this, &NavigationSidebar::settingsRequested);

    layout->addWidget(sectionHeader(tr("Favorites"), this));
    layout->addWidget(favorites_);
    layout->addWidget(separator(this));
    layout->addWidget(sectionHeader(tr("Devices"), this));
    layout->addWidget(devices_);
    layout->addWidget(freeSpace_);
    layout->addWidget(separator(this));
    layout->addWidget(settings_, 0, Qt::AlignLeft);

    fitListHeights();
    connect(&Theme::instance(), &Theme::changed, this, &NavigationSidebar::fitListHeights);
}

QListWidget* NavigationSidebar::makeList(const QString& objectName, bool plain)
{
    auto* list = new QListWidget(this);
    list->setObjectName(objectName);
    list->setProperty("role", QStringLiteral("places"));
    list->setItemDelegate(new NavItemDelegate(list, plain));
    list->setFrameShape(QFrame::NoFrame);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setMouseTracking(true);
    list->viewport()->setAttribute(Qt::WA_Hover);
    list->setSelectionMode(QAbstractItemView::SingleSelection);
    connect(list, &QListWidget::itemClicked, this, &NavigationSidebar::onItemClicked);
    connect(list, &QListWidget::itemActivated, this, &NavigationSidebar::onItemClicked);
    return list;
}

void NavigationSidebar::addPlace(QListWidget* list, const QString& label, const QString& path,
                                 const QString& iconName)
{
    auto* item = new QListWidgetItem(label, list);
    item->setData(PathRole, path);
    item->setData(IconRole, iconName);
    item->setToolTip(path);
    if (path.isEmpty() || !QFileInfo(path).isDir()) {
        item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
        item->setToolTip(tr("Not available on this computer"));
    }
}

void NavigationSidebar::populateDevices()
{
    devices_->clear();
    addPlace(devices_, tr("Computer"), QDir::rootPath(), QString());
    for (const QStorageInfo& volume : QStorageInfo::mountedVolumes()) {
        if (!volume.isValid() || !volume.isReady() || !isExternalVolume(volume.rootPath()))
            continue;
        addPlace(devices_, volume.displayName(), volume.rootPath(), QString());
        // Eject marker from the design; ejecting is not wired yet.
        devices_->item(devices_->count() - 1)->setData(TrailingRole, QStringLiteral("⏏"));
    }
}

void NavigationSidebar::fitListHeights()
{
    for (QListWidget* list : {favorites_, devices_}) {
        int height = 0;
        for (int row = 0; row < list->count(); ++row)
            height += list->sizeHintForRow(row);
        // The last item's trailing gap is replaced by the layout spacing.
        list->setFixedHeight(qMax(0, height - NavItemDelegate::gap()));
        list->doItemsLayout();
    }
}

QString NavigationSidebar::itemPath(const QListWidgetItem* item)
{
    return item ? item->data(PathRole).toString() : QString();
}

void NavigationSidebar::onItemClicked(QListWidgetItem* item)
{
    const QString path = itemPath(item);
    if (!path.isEmpty()) emit locationRequested(path);
}

void NavigationSidebar::setCurrentPath(const QString& path)
{
    const QString target = canonical(path);
    bool found = false;
    for (QListWidget* list : {favorites_, devices_}) {
        QListWidgetItem* match = nullptr;
        if (!found) {
            for (int row = 0; row < list->count(); ++row) {
                QListWidgetItem* item = list->item(row);
                if ((item->flags() & Qt::ItemIsEnabled) && canonical(itemPath(item)) == target) {
                    match = item;
                    break;
                }
            }
        }
        if (match) {
            found = true;
            list->setCurrentItem(match, QItemSelectionModel::ClearAndSelect);
        } else {
            list->clearSelection();
        }
    }

    const QStorageInfo volume(path);
    freeSpace_->setText(volume.isValid()
        ? FileFormat::freeOf(volume.bytesAvailable(), volume.bytesTotal())
        : QString());
}
