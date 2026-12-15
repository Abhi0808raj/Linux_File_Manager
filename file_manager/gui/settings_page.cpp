#include "gui/settings_page.hpp"

#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include "controllers/theme_settings.hpp"
#include "controllers/workspace_system.hpp"
#include "gui/item_painting.hpp"
#include "gui/settings/settings_ui.hpp"
#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {

// FM / Navigation item without an icon (Figma 23:663): Label text with
// 12 px side padding, height from density/navHeight, 8 px apart. Selected =
// primary-container fill plus the 3 px leading bar.
class CategoryDelegate : public QStyledItemDelegate {
public:
    explicit CategoryDelegate(QListWidget* list)
        : QStyledItemDelegate(list), list_(list) {}

    static int gap() { return Theme::instance().space(8); }

    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override
    {
        return QSize(0, Theme::instance().metrics().navHeight + gap());
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override
    {
        const Theme& theme = Theme::instance();
        const QRect rect = option.rect.adjusted(0, 0, 0, -gap());

        ItemPainting::RowState state;
        state.selected = option.state.testFlag(QStyle::State_Selected);
        state.active   = true;
        state.hovered  = option.state.testFlag(QStyle::State_MouseOver);
        state.focused  = list_->hasFocus() && list_->currentIndex() == index;
        ItemPainting::paintRow(painter, rect, state, rect.left(), theme.space(8));

        const QFont font = theme.font(QStringLiteral("Label"));
        const QRect textRect = rect.adjusted(theme.space(12), 0, -theme.space(12), 0);
        painter->save();
        painter->setFont(font);
        painter->setPen(theme.color(state.selected ? QStringLiteral("on-primary-container")
                                                   : QStringLiteral("on-surface")));
        painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter,
                          QFontMetrics(font).elidedText(index.data().toString(), Qt::ElideRight,
                                                        textRect.width()));
        painter->restore();
    }

private:
    QListWidget* list_;
};

// FM / Settings · Reset confirmation (Figma 23:1341): Title, Body and two
// outlined buttons. Cancel takes the initial focus. Accepted = reset.
QDialog* makeResetDialog(QWidget* parent)
{
    const Theme& theme = Theme::instance();
    auto* dialog = new QDialog(parent);
    dialog->setObjectName(QStringLiteral("resetDialog"));
    dialog->setWindowTitle(QObject::tr("Reset preferences"));
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setFixedWidth(WorkspaceLayout::kResetDialogWidth);

    auto* layout = new QVBoxLayout(dialog);
    layout->setContentsMargins(theme.space(24), theme.space(24), theme.space(24), theme.space(24));
    layout->setSpacing(theme.space(20));

    auto* title = new QLabel(QObject::tr("Reset these preferences?"), dialog);
    title->setProperty("textStyle", QStringLiteral("title"));
    layout->addWidget(title);
    auto* body = new QLabel(QObject::tr("This restores the selected category to its defaults. "
                                        "Your files, bookmarks and installed plugins are not removed."),
                            dialog);
    body->setProperty("textStyle", QStringLiteral("body"));
    body->setWordWrap(true);
    layout->addWidget(body);

    auto* actions = new QHBoxLayout;
    actions->setSpacing(theme.space(8));
    QPushButton* cancel = SettingsUi::makeButton(QObject::tr("Cancel"), QStringLiteral("outlined"), dialog);
    cancel->setObjectName(QStringLiteral("resetCancel"));
    QPushButton* reset = SettingsUi::makeButton(QObject::tr("Reset category"), QStringLiteral("outlined"), dialog);
    reset->setObjectName(QStringLiteral("resetConfirm"));
    reset->setAutoDefault(false);
    cancel->setDefault(true);
    QObject::connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);
    QObject::connect(reset, &QPushButton::clicked, dialog, &QDialog::accept);
    actions->addWidget(cancel);
    actions->addWidget(reset);
    actions->addStretch(1);
    layout->addLayout(actions);

    cancel->setFocus(Qt::OtherFocusReason);
    return dialog;
}

} // namespace

SettingsPage::SettingsPage(QWidget* parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("settingsPage"));
    const Theme& theme = Theme::instance();

    // --- Settings categories ----------------------------------------------------
    auto* nav = new QFrame(this);
    nav->setObjectName(QStringLiteral("settingsNav"));
    nav->setFixedWidth(WorkspaceLayout::kSettingsNavWidth);
    auto* navLayout = new QVBoxLayout(nav);
    navLayout->setContentsMargins(theme.space(12), theme.space(12), theme.space(12), theme.space(12));
    navLayout->setSpacing(theme.space(8));

    auto* header = new QLabel(tr("Settings").toUpper(), nav);
    header->setProperty("textStyle", QStringLiteral("caption"));
    header->setFixedHeight(theme.resolveLength(QStringLiteral("type.Caption.lineHeight")) + theme.space(4));
    navLayout->addWidget(header);

    categories_ = new QListWidget(nav);
    categories_->setObjectName(QStringLiteral("settingsCategories"));
    categories_->setProperty("role", QStringLiteral("places"));
    categories_->setItemDelegate(new CategoryDelegate(categories_));
    categories_->setMouseTracking(true);
    categories_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    categories_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    categories_->setAccessibleName(tr("Settings categories"));
    navLayout->addWidget(categories_);

    // --- Settings content -------------------------------------------------------
    panels_ = new QStackedWidget(this);
    panels_->setObjectName(QStringLiteral("settingsPanels"));

    // In Category order. To make a category's reset work, give it the
    // controller function that clears its saved preferences.
    const QString names[] = {
        tr("General"), tr("Appearance"), tr("Files & folders"), tr("Previews"),
        tr("File operations"), tr("Plugins"), tr("Keyboard & accessibility"), tr("About"),
    };
    entries_ = {
        {&SettingsPanels::general,                  &WorkspaceSystem::resetGeneral},
        {&SettingsPanels::appearance,               [] {
             resetThemeChoice();
             Theme::instance().restoreSettings();  // put the defaults on screen now
             WorkspaceSystem::resetIconSize();
             WorkspaceSystem::resetPreviewPane();
             WorkspaceSystem::resetStatusBar();
         }},
        {&SettingsPanels::filesAndFolders,          &WorkspaceSystem::resetFilesAndFolders},
        {&SettingsPanels::previews,                 nullptr},
        {&SettingsPanels::fileOperations,           nullptr},
        {&SettingsPanels::plugins,                  nullptr},
        {&SettingsPanels::keyboardAndAccessibility, nullptr},
        {&SettingsPanels::about,                    nullptr},
    };
    for (int i = 0; i < entries_.size(); ++i) {
        categories_->addItem(names[i]);

        // Each category scrolls on its own, so a short one is not padded to
        // the height of the longest.
        auto* scroll = new QScrollArea(panels_);
        scroll->setProperty("role", QStringLiteral("settingsScroll"));
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setWidget(makeContent(entries_[i].make));
        panels_->addWidget(scroll);
    }

    // The list hugs its items, like the Places panel.
    const auto fitList = [this] {
        int height = 0;
        for (int i = 0; i < categories_->count(); ++i)
            height += categories_->sizeHintForRow(i);
        categories_->setFixedHeight(height);
    };
    fitList();
    connect(&Theme::instance(), &Theme::changed, this, fitList);

    connect(categories_, &QListWidget::currentRowChanged, panels_, &QStackedWidget::setCurrentIndex);
    categories_->setCurrentRow(0);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(theme.space(32));
    layout->addWidget(nav, 0, Qt::AlignTop);
    layout->addWidget(panels_, 1);
}

void SettingsPage::showCategory(Category category)
{
    categories_->setCurrentRow(static_cast<int>(category));
}

SettingsPage::Category SettingsPage::currentCategory() const
{
    return static_cast<Category>(categories_->currentRow());
}

QWidget* SettingsPage::panel(Category category) const
{
    auto* scroll = qobject_cast<QScrollArea*>(panels_->widget(static_cast<int>(category)));
    return scroll ? scroll->widget() : nullptr;
}

QWidget* SettingsPage::makeContent(Factory make)
{
    auto* holder = new QWidget;
    // No alignment flags: an aligned panel gets its size hint, so it
    // would neither widen to its 920 px maximum nor grow for wrapped text.
    auto* holderLayout = new QVBoxLayout(holder);
    holderLayout->setContentsMargins(0, 0, 0, 0);
    auto* row = new QHBoxLayout;
    row->addWidget(make(this), 1);
    row->addStretch(0);
    holderLayout->addLayout(row);
    holderLayout->addStretch(1);
    return holder;
}

void SettingsPage::confirmReset()
{
    QDialog* dialog = makeResetDialog(this);
    // The category on screen now, in case the user switches before confirming.
    const Category category = currentCategory();
    connect(dialog, &QDialog::accepted, this, [this, category] { resetCategory(category); });
    dialog->open();
}

void SettingsPage::resetCategory(Category category)
{
    const Entry& entry = entries_[static_cast<int>(category)];
    if (!entry.reset) return;
    entry.reset();
    reloadCategory(category);
    // Keyboard focus was on the deleted panel's reset button; keep it there.
    if (auto* button = panel(category)->findChild<QPushButton*>(QStringLiteral("resetCategoryButton")))
        button->setFocus(Qt::OtherFocusReason);
}

void SettingsPage::reloadCategory(Category category)
{
    // Rebuilt rather than updated control by control, so every category
    // reloads the same way. setWidget deletes the old panel.
    auto* scroll = qobject_cast<QScrollArea*>(panels_->widget(static_cast<int>(category)));
    QWidget* content = makeContent(entries_[static_cast<int>(category)].make);
    scroll->setWidget(content);
    content->show();
}
