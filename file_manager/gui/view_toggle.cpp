#include "gui/view_toggle.hpp"

#include <QButtonGroup>
#include <QHBoxLayout>
#include <QToolButton>

#include "gui/theme.hpp"
#include "gui/workspace_layout.hpp"

namespace {
QToolButton* makeSegment(const QString& objectName, const QString& icon, const QString& label,
                         const QString& position, QWidget* parent)
{
    auto* button = new QToolButton(parent);
    button->setObjectName(objectName);
    button->setProperty("variant", QStringLiteral("segment"));
    button->setProperty("position", position);
    button->setIcon(Theme::icon(icon));
    button->setToolTip(label);
    button->setAccessibleName(label);
    button->setCheckable(true);
    button->setToolButtonStyle(Qt::ToolButtonIconOnly);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}
} // namespace

ViewToggle::ViewToggle(QWidget* parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("viewToggle"));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    list_ = makeSegment(QStringLiteral("listViewButton"), QStringLiteral("list"), tr("List view"),
                        QStringLiteral("first"), this);
    grid_ = makeSegment(QStringLiteral("gridViewButton"), QStringLiteral("grid"), tr("Grid view"),
                        QStringLiteral("last"), this);

    group_ = new QButtonGroup(this);
    group_->setExclusive(true);
    group_->addButton(list_);
    group_->addButton(grid_);
    list_->setChecked(true);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(list_);
    layout->addWidget(grid_);

    connect(list_, &QToolButton::clicked, this, [this] {
        setView(view_);  // keep the current segment checked until the owner switches
        emit viewRequested(View::List);
    });
    connect(grid_, &QToolButton::clicked, this, [this] {
        setView(view_);
        emit viewRequested(View::Grid);
    });

    applyMetrics();
    connect(&Theme::instance(), &Theme::changed, this, &ViewToggle::applyMetrics);
}

QToolButton* ViewToggle::button(View view) const
{
    return view == View::List ? list_ : grid_;
}

void ViewToggle::setView(View view)
{
    view_ = view;
    button(view)->setChecked(true);
}

void ViewToggle::applyMetrics()
{
    const int size = Theme::instance().metrics().controlHeight;
    const int icon = WorkspaceLayout::kNavIconSize;
    for (QToolButton* b : {list_, grid_}) {
        b->setFixedSize(size, size);
        b->setIconSize(QSize(icon, icon));
    }
}
